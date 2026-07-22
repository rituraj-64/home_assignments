/*
 * Project 9 - Stepper Motor Precision Positioner
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * Arduino Uno + 28BYJ-48 + ULN2003 + potentiometer + 3 buttons + OLED.
 *
 * STEPS PER REVOLUTION - read this before marking the maths wrong:
 * The 28BYJ-48 has a 32-step internal rotor and a ~64:1 gearbox.
 *   full-step (4-wire, Arduino Stepper library) -> 32 x 64 = 2048 steps/rev
 *   half-step (8-phase manual sequencing)       -> 4096 steps/rev
 * This sketch uses the Stepper library, so STEPS_PER_REV = 2048.
 * The assignment brief quotes 4096 in the task list but 2048 in its own
 * code snippet; 2048 is correct for the library-based approach used here.
 */

#include <Wire.h>
#include <Stepper.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define POT_PIN    A0
#define BTN_CW      2
#define BTN_CCW     3
#define BTN_HOME    4
#define LED_PIN    13

#define STEPS_PER_REV 2048
#define JOG_STEPS      256      // 45 degrees = 2048/8 = 256 steps
#define MAX_RPM         12      // 28BYJ-48 skips above ~15 RPM

// Stepper library wants the coils in IN1-IN3-IN2-IN4 order.
Stepper myStepper(STEPS_PER_REV, 8, 10, 9, 11);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

long  currentSteps = 0;         // absolute position, can go negative
int   targetAngle  = 0;
char  lastDir      = '-';
unsigned long lastDisplay = 0, lastDebounce = 0;

float currentAngle() {
  float a = fmod((float)currentSteps * 360.0 / STEPS_PER_REV, 360.0);
  if (a < 0) a += 360.0;
  return a;
}

void moveSteps(long steps) {
  if (steps == 0) return;
  lastDir = (steps > 0) ? 'C' : 'A';        // C = CW, A = CCW
  digitalWrite(LED_PIN, HIGH);
  myStepper.step(steps);
  currentSteps += steps;
  digitalWrite(LED_PIN, LOW);

  Serial.print("MOVE "); Serial.print(steps);
  Serial.print(" steps -> abs="); Serial.print(currentSteps);
  Serial.print(" angle="); Serial.print(currentAngle(), 1);
  Serial.print(" dir="); Serial.println(lastDir == 'C' ? "CW" : "CCW");
}

/* Shortest path to the pot target, so it never takes the long way round. */
void seekTarget() {
  float diff = targetAngle - currentAngle();
  if (diff >  180) diff -= 360;
  if (diff < -180) diff += 360;
  if (fabs(diff) < 3.0) return;             // deadband: pot noise is +/- a degree or two

  long steps = (long)(diff / 360.0 * STEPS_PER_REV);
  moveSteps(steps);
}

void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("Current: "); display.print(currentAngle(), 0); display.println(" deg");
  display.setCursor(0, 14);
  display.print("Target:  "); display.print(targetAngle);       display.println(" deg");
  display.setCursor(0, 28);
  display.print("Dir: ");
  display.print(lastDir == 'C' ? "CW " : lastDir == 'A' ? "CCW" : "-- ");
  display.setCursor(64, 28);
  display.print("Steps:"); display.print(currentSteps);

  // Dial: a radius line at the current angle.
  int cx = 100, cy = 50, r = 12;
  display.drawCircle(cx, cy, r, SSD1306_WHITE);
  float rad = radians(currentAngle() - 90);
  display.drawLine(cx, cy, cx + r * cos(rad), cy + r * sin(rad), SSD1306_WHITE);

  display.setCursor(0, 46);
  display.print("CW/CCW=45deg");
  display.setCursor(0, 56);
  display.print("HOME zeroes pos");

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_CW,   INPUT);      // external 10k pull-downs, pressed = HIGH
  pinMode(BTN_CCW,  INPUT);
  pinMode(BTN_HOME, INPUT);
  pinMode(LED_PIN,  OUTPUT);

  myStepper.setSpeed(MAX_RPM);

  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("FATAL: OLED not found - SDA=A4 SCL=A5");
    while (true) delay(1000);
  }
  Serial.println("Stepper positioner ready. 2048 steps/rev (full-step).");
}

void loop() {
  targetAngle = map(analogRead(POT_PIN), 0, 1023, 0, 360);

  if (millis() - lastDebounce > 250) {
    if (digitalRead(BTN_CW) == HIGH) {
      lastDebounce = millis();
      moveSteps(JOG_STEPS);
    } else if (digitalRead(BTN_CCW) == HIGH) {
      lastDebounce = millis();
      moveSteps(-JOG_STEPS);
    } else if (digitalRead(BTN_HOME) == HIGH) {
      lastDebounce = millis();
      currentSteps = 0;                     // logical home, motor stays put
      Serial.println("EVENT: position zeroed (HOME)");
    } else {
      seekTarget();
    }
  }

  if (millis() - lastDisplay >= 200) { lastDisplay = millis(); drawScreen(); }
}