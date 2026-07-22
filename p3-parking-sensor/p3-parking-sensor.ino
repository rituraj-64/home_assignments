/*
 * Project 3 - Ultrasonic Parking Assistant
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * Arduino Uno + HC-SR04 + SSD1306 OLED + buzzer + 3 LEDs.
 * 4 proximity zones with increasing beep rate. All timing via millis().
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define TRIG_PIN    9
#define ECHO_PIN   10
#define BUZZER      6
#define GREEN_LED   3
#define YELLOW_LED  4
#define RED_LED     5

#define SAMPLES     5
#define MAX_RANGE 200.0        // cm; readings beyond this are treated as "clear"

Adafruit_SSD1306 display(128, 64, &Wire, -1);

float distance = MAX_RANGE;
unsigned long lastMeasure = 0, lastLog = 0, lastBeep = 0;

enum Zone { SAFE_ZONE, CAUTION, CLOSE, DANGER_ZONE };
Zone zone = SAFE_ZONE;

const char* zoneName(Zone z) {
  switch (z) { case DANGER_ZONE: return "DANGER"; case CLOSE: return "CLOSE";
               case CAUTION: return "CAUTION"; default: return "SAFE"; }
}

/* Beep interval per zone; 0 = silent, -1 = continuous. */
int beepInterval(Zone z) {
  switch (z) { case DANGER_ZONE: return -1; case CLOSE: return 300;
               case CAUTION: return 800; default: return 0; }
}

float singleMeasure() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);   // 30 ms timeout ~ 5 m
  if (duration == 0) return MAX_RANGE;                // no echo returned
  return duration * 0.034 / 2.0;                      // speed of sound 340 m/s
}

/* Average of SAMPLES readings to suppress ultrasonic noise. */
float measureAveraged() {
  float readings[SAMPLES];
  float sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    readings[i] = singleMeasure();
    sum += readings[i];
    delay(10);                    // HC-SR04 needs a gap between pings
  }
  return sum / SAMPLES;
}

void classify() {
  if      (distance < 15) zone = DANGER_ZONE;
  else if (distance < 30) zone = CLOSE;
  else if (distance < 60) zone = CAUTION;
  else                    zone = SAFE_ZONE;
}

void driveLeds() {
  digitalWrite(GREEN_LED,  zone == SAFE_ZONE);
  digitalWrite(YELLOW_LED, zone == CAUTION || zone == CLOSE);
  digitalWrite(RED_LED,    zone == CLOSE   || zone == DANGER_ZONE);
}

void driveBuzzer() {
  int interval = beepInterval(zone);
  if (interval == 0)  { noTone(BUZZER); return; }
  if (interval == -1) { tone(BUZZER, 1500); return; }

  if (millis() - lastBeep >= (unsigned long)interval) {
    lastBeep = millis();
    tone(BUZZER, 1000, 80);
  }
}

void drawScreen() {
  display.clearDisplay();

  display.setTextSize(3);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 4);
  if (distance >= MAX_RANGE) display.print("---");
  else                       display.print((int)distance);
  display.setTextSize(1);
  display.print(" cm");

  display.setTextSize(2);
  display.setCursor(0, 34);
  display.print(zoneName(zone));

  // Proximity bar: full bar = very close.
  int barWidth = map(constrain((int)distance, 0, 100), 0, 100, 128, 0);
  display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 56, barWidth, 8, SSD1306_WHITE);

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN,   OUTPUT);
  pinMode(ECHO_PIN,   INPUT);
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED,    OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("FATAL: SSD1306 not found - check SDA=A4 SCL=A5");
    while (true) delay(1000);
  }
  Serial.println("Parking assistant ready. distance_cm,zone");
}

void loop() {
  if (millis() - lastMeasure >= 100) {
    lastMeasure = millis();
    distance = measureAveraged();
    classify();
  }

  driveLeds();
  driveBuzzer();
  drawScreen();

  if (millis() - lastLog >= 500) {
    lastLog = millis();
    Serial.print(distance, 1); Serial.print(" cm, ");
    Serial.println(zoneName(zone));
  }
}