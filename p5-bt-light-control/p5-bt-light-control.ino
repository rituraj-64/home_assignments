/*
 * Project 5 - Bluetooth Home Light Controller
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32 Classic Bluetooth SPP. Pair as "IIT_IoT_HomeCtrl" and send
 * single characters from any Bluetooth terminal app.
 *
 * Commands: 1 = L1 ON   2 = L1 OFF   3 = L2 ON   4 = L2 OFF
 *           5 = ALL ON  6 = ALL OFF  ? = status query
 *
 * NOTE: requires Classic BT, so this needs a real ESP32 - Wokwi cannot
 * simulate the Bluetooth stack.
 */

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled. Run `make menuconfig` / select an ESP32 board with BT.
#endif

#define RELAY1     26
#define RELAY2     27
#define BTN1        0          // on-board BOOT button
#define BTN2       35          // input-only pin, needs external pull-down
#define BUZZER     14
#define STATUS_LED  2          // on-board LED = BT connected

#define RELAY_ON  LOW          // active-LOW relay module
#define RELAY_OFF HIGH

#define IDLE_TIMEOUT 1800000UL // 30 min -> all off

BluetoothSerial SerialBT;

bool light1 = false, light2 = false;
bool lastBtn1 = HIGH, lastBtn2 = LOW;
unsigned long lastCommand = 0, lastDebounce = 0;

void applyRelays() {
  digitalWrite(RELAY1, light1 ? RELAY_ON : RELAY_OFF);
  digitalWrite(RELAY2, light2 ? RELAY_ON : RELAY_OFF);
}

String statusString() {
  String s = "L1:";
  s += light1 ? "ON" : "OFF";
  s += " L2:";
  s += light2 ? "ON" : "OFF";
  return s;
}

void confirmBeep() {
  digitalWrite(BUZZER, HIGH);
  delay(50);
  digitalWrite(BUZZER, LOW);
}

void reportStatus() {
  String s = statusString();
  SerialBT.println(s);
  Serial.println("-> " + s);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT);          // GPIO35 has no internal pull-up

  applyRelays();

  SerialBT.begin("IIT_IoT_HomeCtrl");
  Serial.println("Bluetooth started. Pair with 'IIT_IoT_HomeCtrl'.");
  lastCommand = millis();
}

void handleCommand(char cmd) {
  switch (cmd) {
    case '1': light1 = true;  break;
    case '2': light1 = false; break;
    case '3': light2 = true;  break;
    case '4': light2 = false; break;
    case '5': light1 = light2 = true;  break;
    case '6': light1 = light2 = false; break;
    case '?': reportStatus(); return;          // query only, no relay change
    default:
      SerialBT.println("ERR: unknown command. Use 1-6 or ?");
      return;
  }
  applyRelays();
  confirmBeep();
  lastCommand = millis();
  reportStatus();
}

void handleButtons() {
  if (millis() - lastDebounce < 200) return;

  bool b1 = digitalRead(BTN1);
  bool b2 = digitalRead(BTN2);

  if (b1 == LOW && lastBtn1 == HIGH) {         // BTN1 is pull-up: pressed = LOW
    light1 = !light1;
    applyRelays(); confirmBeep(); reportStatus();
    lastCommand = millis(); lastDebounce = millis();
    Serial.println("EVENT: manual toggle L1");
  }
  if (b2 == HIGH && lastBtn2 == LOW) {         // BTN2 is pull-down: pressed = HIGH
    light2 = !light2;
    applyRelays(); confirmBeep(); reportStatus();
    lastCommand = millis(); lastDebounce = millis();
    Serial.println("EVENT: manual toggle L2");
  }
  lastBtn1 = b1;
  lastBtn2 = b2;
}

void loop() {
  digitalWrite(STATUS_LED, SerialBT.hasClient() ? HIGH : LOW);

  if (SerialBT.available()) {
    char cmd = SerialBT.read();
    if (cmd != '\n' && cmd != '\r') handleCommand(cmd);
  }

  handleButtons();

  // Energy saving: no activity for 30 min -> everything off.
  if ((light1 || light2) && millis() - lastCommand > IDLE_TIMEOUT) {
    light1 = light2 = false;
    applyRelays();
    SerialBT.println("AUTO-OFF: 30 min idle timeout");
    Serial.println("EVENT: idle timeout, all lights off");
    lastCommand = millis();
  }
}