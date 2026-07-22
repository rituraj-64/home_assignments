/*
 * Project 2 - Gas & Fire Safety Alert System
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * Arduino Uno + MQ-2 (A0) + flame sensor (D7 digital, A1 analog).
 * Three levels: SAFE / WARNING / DANGER, with independent gas and
 * flame alarm patterns. Bonus: silence button mutes buzzer for 30 s.
 *
 * NOTE: MQ-2 needs 1-2 minutes of heater warm-up before readings settle.
 */

#define MQ2_PIN       A0
#define FLAME_ANALOG  A1
#define FLAME_DIGITAL  7
#define BUZZER         9
#define GREEN_LED     10
#define YELLOW_LED    11
#define RED_LED       12
#define SILENCE_BTN    2

#define WARN_LEVEL 30
#define DANGER_LEVEL 60
#define WARMUP_MS 120000UL      // 2 min

enum Level { SAFE, WARNING, DANGER };

int   gasPercent   = 0;
bool  flameDetected = false;
Level level = SAFE;

unsigned long lastLog = 0, lastBeepToggle = 0, silenceUntil = 0;
bool buzzerState = false;

const char* levelName(Level l) {
  switch (l) { case DANGER: return "DANGER"; case WARNING: return "WARNING"; default: return "SAFE"; }
}

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_DIGITAL, INPUT);
  pinMode(BUZZER,     OUTPUT);
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED,    OUTPUT);
  pinMode(SILENCE_BTN, INPUT_PULLUP);

  Serial.println("MQ-2 warming up - readings unreliable for the first 2 minutes.");
}

void readSensors() {
  int raw = analogRead(MQ2_PIN);                 // Uno ADC is 10-bit: 0-1023
  gasPercent = map(raw, 0, 1023, 0, 100);
  gasPercent = constrain(gasPercent, 0, 100);

  flameDetected = (digitalRead(FLAME_DIGITAL) == LOW);   // sensor is active-LOW
}

void classify() {
  if (gasPercent > DANGER_LEVEL || flameDetected) level = DANGER;
  else if (gasPercent > WARN_LEVEL)               level = WARNING;
  else                                            level = SAFE;
}

/*
 * Buzzer patterns, all millis()-driven so sensing never stalls:
 *   gas DANGER  -> continuous tone
 *   flame       -> fast 100 ms chirp (distinct from gas)
 *   both        -> alternating fast warble
 *   WARNING     -> 1 beep per second
 */
void driveBuzzer() {
  if (millis() < silenceUntil) { noTone(BUZZER); return; }

  bool gasDanger = (gasPercent > DANGER_LEVEL);

  if (gasDanger && flameDetected) {
    if (millis() - lastBeepToggle >= 120) {
      lastBeepToggle = millis();
      buzzerState = !buzzerState;
      buzzerState ? tone(BUZZER, 2500) : tone(BUZZER, 1200);
    }
  } else if (flameDetected) {
    if (millis() - lastBeepToggle >= 100) {
      lastBeepToggle = millis();
      buzzerState = !buzzerState;
      buzzerState ? tone(BUZZER, 3000) : noTone(BUZZER);
    }
  } else if (gasDanger) {
    tone(BUZZER, 1000);
  } else if (level == WARNING) {
    if (millis() - lastBeepToggle >= 500) {
      lastBeepToggle = millis();
      buzzerState = !buzzerState;
      buzzerState ? tone(BUZZER, 800) : noTone(BUZZER);
    }
  } else {
    noTone(BUZZER);
  }
}

void driveLeds() {
  digitalWrite(GREEN_LED,  level == SAFE);
  digitalWrite(YELLOW_LED, level == WARNING);
  digitalWrite(RED_LED,    level == DANGER);
}

void loop() {
  readSensors();
  classify();

  // Silence button: mute buzzer 30 s, LEDs stay live.
  if (digitalRead(SILENCE_BTN) == LOW && level != SAFE) {
    silenceUntil = millis() + 30000UL;
    Serial.println("EVENT: buzzer silenced for 30 s (LEDs remain active)");
    delay(250);                                  // crude debounce on a button press
  }

  driveLeds();
  driveBuzzer();

  if (millis() - lastLog >= 1000) {
    lastLog = millis();
    Serial.print("GAS: ");    Serial.print(gasPercent); Serial.print("% | ");
    Serial.print("FLAME: ");  Serial.print(flameDetected ? "YES " : "NONE");
    Serial.print(" | STATUS: "); Serial.print(levelName(level));
    if (millis() < WARMUP_MS) Serial.print("  [warming up]");
    if (millis() < silenceUntil) Serial.print("  [muted]");
    Serial.println();
  }
}