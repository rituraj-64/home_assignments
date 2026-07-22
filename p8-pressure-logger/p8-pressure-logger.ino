/*
 * Project 8 - IoT Pressure & Altitude Logger
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32 + BMP280 + OLED + potentiometer (local altitude baseline).
 * Keeps 24 pressure samples in a circular buffer, derives a RISING /
 * FALLING / STABLE trend, and shows two OLED pages alternating every 5 s.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>

#define POT_PIN    34
#define GREEN_LED  25
#define RED_LED    26

#define LOG_SIZE 24
#define SAMPLE_INTERVAL 30000UL   // 30 s per the brief
#define TREND_THRESHOLD_PA 50.0   // +/- 50 Pa decides rising vs falling

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BMP280  bmp;

float pressureLog[LOG_SIZE];
int   logIndex = 0;
bool  bufferFull = false;

float pressureHpa = 0, temperature = 0, altitude = 0, seaLevelHpa = 1013.25;
int   localAltitude = 0;
unsigned long lastSample = 0, lastPage = 0;
uint8_t page = 0;

enum Trend { RISING, FALLING, STABLE };
Trend trend = STABLE;

const char* trendName(Trend t) {
  switch (t) { case RISING: return "RISING"; case FALLING: return "FALLING"; default: return "STABLE"; }
}
const char* trendForecast(Trend t) {
  switch (t) { case RISING: return "Fair weather"; case FALLING: return "Rain likely"; default: return "No change"; }
}

/*
 * Trend = newest sample vs oldest sample still in the buffer.
 * Converted to Pa because the brief specifies a 50 Pa threshold.
 */
void computeTrend() {
  int count = bufferFull ? LOG_SIZE : logIndex;
  if (count < 2) { trend = STABLE; return; }

  int newestIdx = (logIndex - 1 + LOG_SIZE) % LOG_SIZE;
  int oldestIdx = bufferFull ? logIndex % LOG_SIZE : 0;

  float diffPa = (pressureLog[newestIdx] - pressureLog[oldestIdx]) * 100.0;  // hPa -> Pa

  if      (diffPa >  TREND_THRESHOLD_PA) trend = RISING;
  else if (diffPa < -TREND_THRESHOLD_PA) trend = FALLING;
  else                                   trend = STABLE;
}

void sample() {
  pressureHpa = bmp.readPressure() / 100.0F;
  temperature = bmp.readTemperature();
  altitude    = bmp.readAltitude(1013.25);

  // Potentiometer sets the known local altitude, 0-2000 m.
  localAltitude = map(analogRead(POT_PIN), 0, 4095, 0, 2000);

  // Reduce station pressure to sea level using the barometric formula.
  seaLevelHpa = pressureHpa / pow(1.0 - (localAltitude / 44330.0), 5.255);

  pressureLog[logIndex % LOG_SIZE] = pressureHpa;
  logIndex++;
  if (logIndex >= LOG_SIZE) bufferFull = true;

  computeTrend();

  Serial.print("| P: ");     Serial.print(pressureHpa, 2); Serial.print(" hPa ");
  Serial.print("| T: ");     Serial.print(temperature, 1); Serial.print(" C ");
  Serial.print("| Alt: ");   Serial.print(altitude, 1);    Serial.print(" m ");
  Serial.print("| SetAlt: ");Serial.print(localAltitude);  Serial.print(" m ");
  Serial.print("| SeaLvl: ");Serial.print(seaLevelHpa, 2); Serial.print(" hPa ");
  Serial.print("| Trend: "); Serial.print(trendName(trend));
  Serial.print(" | n=");     Serial.println(bufferFull ? LOG_SIZE : logIndex);
}

void drawPage1() {
  display.setTextSize(1);
  display.setCursor(0, 0);  display.println("PRESSURE / ALTITUDE");
  display.setCursor(0, 16); display.print("P:   "); display.print(pressureHpa, 1); display.println(" hPa");
  display.setCursor(0, 30); display.print("T:   "); display.print(temperature, 1); display.println(" C");
  display.setCursor(0, 44); display.print("Alt: "); display.print(altitude, 0);    display.println(" m");
}

/* Arrow drawn with primitives - the SSD1306 font has no glyph for it. */
void drawArrow(int cx, int cy, Trend t) {
  if (t == RISING) {
    display.fillTriangle(cx, cy - 10, cx - 8, cy + 2, cx + 8, cy + 2, SSD1306_WHITE);
    display.fillRect(cx - 2, cy + 2, 4, 10, SSD1306_WHITE);
  } else if (t == FALLING) {
    display.fillTriangle(cx, cy + 12, cx - 8, cy, cx + 8, cy, SSD1306_WHITE);
    display.fillRect(cx - 2, cy - 10, 4, 10, SSD1306_WHITE);
  } else {
    display.fillTriangle(cx + 12, cy, cx, cy - 8, cx, cy + 8, SSD1306_WHITE);
    display.fillRect(cx - 12, cy - 2, 12, 4, SSD1306_WHITE);
  }
}

void drawPage2() {
  display.setTextSize(1);
  display.setCursor(0, 0); display.println("TREND");
  drawArrow(24, 34, trend);
  display.setTextSize(1);
  display.setCursor(50, 24); display.println(trendName(trend));
  display.setCursor(50, 38); display.println(trendForecast(trend));
  display.setCursor(0, 56);
  display.print("Samples: "); display.print(bufferFull ? LOG_SIZE : logIndex);
  display.print("/"); display.print(LOG_SIZE);
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED,   OUTPUT);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("FATAL: OLED not found at 0x3C");
    while (true) delay(1000);
  }
  if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
    Serial.println("FATAL: BMP280 not found at 0x76 or 0x77 - run an I2C scanner first");
    while (true) delay(1000);
  }

  // Datasheet "weather monitoring" preset: low power, heavy filtering.
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  Serial.println("Pressure logger started. Sampling every 30 s.");
  sample();
  lastSample = millis();
}

void loop() {
  if (millis() - lastSample >= SAMPLE_INTERVAL) { lastSample = millis(); sample(); }
  if (millis() - lastPage   >= 5000)            { lastPage   = millis(); page ^= 1; }

  digitalWrite(GREEN_LED, trend != FALLING);
  digitalWrite(RED_LED,   trend == FALLING);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  page == 0 ? drawPage1() : drawPage2();
  display.display();
}