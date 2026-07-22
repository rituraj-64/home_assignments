/*
 * Project 1 - Smart Room Climate Monitor
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32 + DHT11 + SSD1306 OLED + buzzer + status LEDs.
 * Reads temp/humidity every 2 s, shows them on the OLED, alerts when
 * temp > 38 C or humidity > 80 %, and logs CSV to serial every 5 s.
 * Bonus: cycles a max/min page every 5 s.
 */

#include <Wire.h>
#include <DHTesp.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DHT_PIN     4
#define RED_LED    25
#define GREEN_LED  26
#define BUZZER     27

#define SCREEN_W 128
#define SCREEN_H  64
#define OLED_ADDR 0x3C

#define TEMP_LIMIT 38.0
#define HUM_LIMIT  80.0

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
DHTesp dht;

float temperature = 0, humidity = 0;
float tMax = -100, tMin = 200;          // bonus: session extremes
bool  sensorOk = false;
bool  alarmActive = false;

unsigned long lastRead = 0, lastLog = 0, lastPage = 0, buzzerStart = 0;
bool buzzerOn = false;
uint8_t page = 0;                        // 0 = live readings, 1 = max/min

/* Comfort label from the combined reading. */
const char* comfortLabel(float t, float h) {
  if (t > TEMP_LIMIT || h > HUM_LIMIT) return "DANGER";
  if (t > 32.0)                        return "HOT";
  if (t < 20.0)                        return "COOL";
  return "COMFORT";
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(RED_LED,   OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER,    OUTPUT);

  dht.setup(DHT_PIN, DHTesp::DHT11);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("FATAL: SSD1306 not found at 0x3C - check SDA/SCL and 3.3V");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 24);
  display.println("Climate Monitor");
  display.println("warming up...");
  display.display();

  Serial.println("millis,temp_c,humidity_pct,status");
  delay(2000);                            // DHT11 needs a moment after power-up
}

void readSensor() {
  TempAndHumidity d = dht.getTempAndHumidity();
  if (isnan(d.temperature) || isnan(d.humidity)) {
    sensorOk = false;
    Serial.println("WARN: DHT11 read failed");
    return;
  }
  sensorOk    = true;
  temperature = d.temperature;
  humidity    = d.humidity;
  if (temperature > tMax) tMax = temperature;
  if (temperature < tMin) tMin = temperature;
}

/* Red LED + 1 s buzzer on breach, green otherwise. Non-blocking. */
void applyAlert() {
  bool breach = sensorOk && (temperature > TEMP_LIMIT || humidity > HUM_LIMIT);

  digitalWrite(RED_LED,   breach ? HIGH : LOW);
  digitalWrite(GREEN_LED, breach ? LOW  : HIGH);

  if (breach && !alarmActive) {           // rising edge -> start a 1 s beep
    digitalWrite(BUZZER, HIGH);
    buzzerOn    = true;
    buzzerStart = millis();
  }
  alarmActive = breach;

  if (buzzerOn && millis() - buzzerStart >= 1000) {
    digitalWrite(BUZZER, LOW);
    buzzerOn = false;
  }
}

void drawLive() {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Temp: ");
  display.print(temperature, 1);
  display.println(" C");
  display.setCursor(0, 16);
  display.print("Hum:  ");
  display.print(humidity, 0);
  display.println(" %");

  display.setTextSize(2);
  display.setCursor(0, 40);
  display.println(comfortLabel(temperature, humidity));
}

void drawExtremes() {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("SINCE POWER-ON");
  display.setCursor(0, 20);
  display.print("Max: "); display.print(tMax, 1); display.println(" C");
  display.setCursor(0, 36);
  display.print("Min: "); display.print(tMin, 1); display.println(" C");
  display.setCursor(0, 54);
  display.print("Uptime "); display.print(millis() / 1000); display.print("s");
}

void loop() {
  unsigned long now = millis();

  if (now - lastRead >= 2000) { lastRead = now; readSensor(); }

  applyAlert();

  if (now - lastPage >= 5000) { lastPage = now; page ^= 1; }

  display.clearDisplay();
  if (!sensorOk) {
    display.setTextSize(1);
    display.setCursor(0, 28);
    display.println("DHT11 read error");
  } else if (page == 0) {
    drawLive();
  } else {
    drawExtremes();
  }
  display.display();

  if (now - lastLog >= 5000 && sensorOk) {
    lastLog = now;
    Serial.print(now);            Serial.print(',');
    Serial.print(temperature, 1); Serial.print(',');
    Serial.print(humidity, 0);    Serial.print(',');
    Serial.println(comfortLabel(temperature, humidity));
  }
}