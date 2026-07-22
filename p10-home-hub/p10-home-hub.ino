/*
 * Project 10 - Full IoT Home Automation Hub (Capstone)
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32 + DHT11 + MQ-2 + PIR + LDR + 2-ch relay + OLED + buzzer + LEDs.
 *
 * Automation rules
 *   R1 Fan   : ON if temp > 32 C, OFF if temp < 28 C (hysteresis).
 *              Manual button overrides auto for 10 minutes.
 *   R2 Light : ON if LDR < 20 % AND motion. OFF if LDR > 60 % OR no motion 3 min.
 *   R3 Gas   : MQ-2 > 60 % -> buzzer + red LED + BOTH relays forced OFF (safety),
 *              publishes an alert to MQTT. Overrides everything else.
 *
 * Web dashboard on port 80. MQTT JSON to broker.hivemq.com every 30 s.
 * Copy config.h.example -> config.h in this folder before uploading.
 */

#include <WiFi.h>
#include <Wire.h>
#include <DHTesp.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESPAsyncWebServer.h>
#include "config.h"

#define DHT_PIN     4
#define MQ2_PIN    35
#define PIR_PIN    13
#define LDR_PIN    34
#define RELAY_FAN  26
#define RELAY_LIGHT 27
#define BUZZER     14
#define RED_LED    25
#define GREEN_LED   2
#define BTN_FAN     0
#define BTN_LIGHT  32

#define RELAY_ON  LOW
#define RELAY_OFF HIGH

#define FAN_ON_TEMP  32.0
#define FAN_OFF_TEMP 28.0
#define GAS_ALERT    60
#define DARK_LEVEL   20
#define BRIGHT_LEVEL 60
#define MOTION_HOLD  180000UL     // 3 min
#define OVERRIDE_MS  600000UL     // 10 min
#define SENSOR_MS      5000UL
#define MQTT_MS       30000UL

Adafruit_SSD1306 display(128, 64, &Wire, -1);
DHTesp dht;
AsyncWebServer server(80);
WiFiClient   net;
PubSubClient mqtt(net);

float temperature = 0, humidity = 0;
int   gasPercent = 0, lightPercent = 0;
bool  motion = false;
bool  fanOn = false, lightOn = false, gasAlert = false;
bool  fanManual = false, lightManual = false;
unsigned long fanOverrideUntil = 0, lightOverrideUntil = 0;
unsigned long lastMotion = 0, lastSensor = 0, lastMqtt = 0, lastPage = 0;
uint8_t page = 0;

String uptimeString() {
  unsigned long s = millis() / 1000;
  char buf[24];
  snprintf(buf, sizeof(buf), "%lud %02lu:%02lu", s / 86400, (s % 86400) / 3600, (s % 3600) / 60);
  return String(buf);
}

void setFan(bool on)   { fanOn   = on; digitalWrite(RELAY_FAN,   on ? RELAY_ON : RELAY_OFF); }
void setLight(bool on) { lightOn = on; digitalWrite(RELAY_LIGHT, on ? RELAY_ON : RELAY_OFF); }

void readSensors() {
  TempAndHumidity d = dht.getTempAndHumidity();
  if (!isnan(d.temperature)) { temperature = d.temperature; humidity = d.humidity; }

  gasPercent   = constrain(map(analogRead(MQ2_PIN), 0, 4095, 0, 100), 0, 100);
  lightPercent = constrain(map(analogRead(LDR_PIN), 0, 4095, 0, 100), 0, 100);

  motion = digitalRead(PIR_PIN) == HIGH;
  if (motion) lastMotion = millis();
}

void applyAutomationRules() {
  // Rule 3 first: safety outranks comfort.
  gasAlert = (gasPercent > GAS_ALERT);
  if (gasAlert) {
    setFan(false);
    setLight(false);
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER, HIGH);
    digitalWrite(GREEN_LED, LOW);
    return;
  }
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);
  digitalWrite(GREEN_LED, HIGH);

  // Expire manual overrides
  if (fanManual   && millis() > fanOverrideUntil)   { fanManual = false;   Serial.println("EVENT: fan override expired"); }
  if (lightManual && millis() > lightOverrideUntil) { lightManual = false; Serial.println("EVENT: light override expired"); }

  // Rule 1 - fan hysteresis
  if (!fanManual) {
    if (!fanOn && temperature > FAN_ON_TEMP)  { setFan(true);  Serial.println("EVENT: fan ON (temp high)"); }
    if ( fanOn && temperature < FAN_OFF_TEMP) { setFan(false); Serial.println("EVENT: fan OFF (temp normal)"); }
  }

  // Rule 2 - light on darkness + presence
  if (!lightManual) {
    bool recentMotion = (millis() - lastMotion) < MOTION_HOLD;
    if (!lightOn && lightPercent < DARK_LEVEL && recentMotion) { setLight(true);  Serial.println("EVENT: light ON (dark + motion)"); }
    if ( lightOn && (lightPercent > BRIGHT_LEVEL || !recentMotion)) { setLight(false); Serial.println("EVENT: light OFF (daylight or no motion)"); }
  }
}

void handleButtons() {
  static unsigned long lastPress = 0;
  if (millis() - lastPress < 300) return;

  if (digitalRead(BTN_FAN) == LOW) {
    lastPress = millis();
    fanManual = true; fanOverrideUntil = millis() + OVERRIDE_MS;
    setFan(!fanOn);
    Serial.println("EVENT: manual fan override 10 min");
  }
  if (digitalRead(BTN_LIGHT) == LOW) {
    lastPress = millis();
    lightManual = true; lightOverrideUntil = millis() + OVERRIDE_MS;
    setLight(!lightOn);
    Serial.println("EVENT: manual light override 10 min");
  }
}

String buildJson() {
  String j = "{";
  j += "\"temp\":"        + String(temperature, 1) + ",";
  j += "\"humidity\":"    + String(humidity, 0)    + ",";
  j += "\"gas\":"         + String(gasPercent)     + ",";
  j += "\"pir\":"         + String(motion ? 1 : 0) + ",";
  j += "\"light\":"       + String(lightPercent)   + ",";
  j += "\"fan\":\""       + String(fanOn   ? "ON" : "OFF") + "\",";
  j += "\"light_relay\":\"" + String(lightOn ? "ON" : "OFF") + "\",";
  j += "\"alert\":"       + String(gasAlert ? "true" : "false") + ",";
  j += "\"uptime\":\""    + uptimeString() + "\"";
  j += "}";
  return j;
}

String card(const char* label, String value, const char* bg) {
  return "<div class='card' style='background:" + String(bg) + "'>"
         "<div class='l'>" + String(label) + "</div>"
         "<div class='v'>" + value + "</div></div>";
}

String buildHtml() {
  String h = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<meta http-equiv='refresh' content='10'><title>Home Automation Hub</title><style>"
               "body{font-family:system-ui,sans-serif;background:#0f0f12;color:#eee;margin:0;padding:22px}"
               "h1{font-size:20px;margin:0 0 2px}p.s{color:#888;font-size:13px;margin:0 0 18px}"
               ".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px}"
               ".card{border-radius:10px;padding:14px}.l{font-size:11px;letter-spacing:.06em;text-transform:uppercase;opacity:.85}"
               ".v{font-size:26px;font-weight:600;margin-top:4px}"
               "a.btn{display:inline-block;margin:16px 8px 0 0;padding:10px 16px;border-radius:8px;"
               "background:#2c3e50;color:#fff;text-decoration:none;font-size:14px}"
               ".alert{background:#c0392b;padding:12px;border-radius:8px;font-weight:600;margin-bottom:14px}"
               "</style></head><body>");
  h += F("<h1>Hostel Room Automation Hub</h1>");
  h += "<p class='s'>" + WiFi.localIP().toString() + " &middot; uptime " + uptimeString() +
       " &middot; MQTT " + String(MQTT_TOPIC) + "/home</p>";
  if (gasAlert) h += F("<div class='alert'>GAS ALERT - safety shutdown active, all relays forced OFF</div>");
  h += "<div class='grid'>";
  h += card("Temperature", String(temperature, 1) + " &deg;C", temperature > 32 ? "#c0392b" : "#27ae60");
  h += card("Humidity",    String(humidity, 0) + " %",         "#34495e");
  h += card("Gas (MQ-2)",  String(gasPercent) + " %",          gasPercent > 60 ? "#c0392b" : "#16a085");
  h += card("Motion",      motion ? "YES" : "NO",              motion ? "#e67e22" : "#34495e");
  h += card("Light",       String(lightPercent) + " %",        "#8e44ad");
  h += card("Fan relay",   String(fanOn ? "ON" : "OFF") + String(fanManual ? " (man)" : ""),   fanOn ? "#2980b9" : "#34495e");
  h += card("Light relay", String(lightOn ? "ON" : "OFF") + String(lightManual ? " (man)" : ""), lightOn ? "#f39c12" : "#34495e");
  h += "</div>";
  h += F("<a class='btn' href='/toggle?r=fan'>Toggle fan</a>"
         "<a class='btn' href='/toggle?r=light'>Toggle light</a>"
         "<a class='btn' href='/data'>JSON</a>");
  h += F("</body></html>");
  return h;
}

void publishMqtt() {
  if (!mqtt.connected()) {
    String cid = "iitjammu-hub-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (!mqtt.connect(cid.c_str())) { Serial.println("WARN: MQTT connect failed"); return; }
    Serial.println("MQTT connected to " + String(MQTT_BROKER));
  }
  String topic = String(MQTT_TOPIC) + "/home";
  String payload = buildJson();
  mqtt.publish(topic.c_str(), payload.c_str());
  Serial.println("MQTT -> " + topic + " " + payload);

  if (gasAlert) mqtt.publish((String(MQTT_TOPIC) + "/alert").c_str(), "GAS_DANGER");
}

void drawOled() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  if (gasAlert) {
    display.setTextSize(2);
    display.setCursor(0, 12); display.println("GAS");
    display.setCursor(0, 34); display.println("ALERT!");
  } else if (page == 0) {
    display.setCursor(0, 0);  display.println("ENVIRONMENT");
    display.setCursor(0, 20); display.print("Temp: "); display.print(temperature, 1); display.println(" C");
    display.setCursor(0, 36); display.print("Hum:  "); display.print(humidity, 0);    display.println(" %");
  } else if (page == 1) {
    display.setCursor(0, 0);  display.println("SENSORS");
    display.setCursor(0, 18); display.print("Gas:  "); display.print(gasPercent);   display.println(" %");
    display.setCursor(0, 32); display.print("PIR:  "); display.println(motion ? "MOTION" : "clear");
    display.setCursor(0, 46); display.print("LDR:  "); display.print(lightPercent); display.println(" %");
  } else {
    display.setCursor(0, 0);  display.println("SYSTEM");
    display.setCursor(0, 18); display.print("Fan:   "); display.println(fanOn   ? "ON" : "OFF");
    display.setCursor(0, 32); display.print("Light: "); display.println(lightOn ? "ON" : "OFF");
    display.setCursor(0, 46); display.print("Up: "); display.println(uptimeString());
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_FAN,   OUTPUT);
  pinMode(RELAY_LIGHT, OUTPUT);
  pinMode(BUZZER,      OUTPUT);
  pinMode(RED_LED,     OUTPUT);
  pinMode(GREEN_LED,   OUTPUT);
  pinMode(PIR_PIN,     INPUT);
  pinMode(BTN_FAN,     INPUT_PULLUP);
  pinMode(BTN_LIGHT,   INPUT_PULLUP);

  setFan(false);
  setLight(false);

  dht.setup(DHT_PIN, DHTesp::DHT11);
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("WARN: OLED not found");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { delay(400); Serial.print('.'); }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "text/html", buildHtml()); });
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "application/json", buildJson()); });
  server.on("/toggle", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (gasAlert) { r->send(423, "text/plain", "Locked: gas alert active"); return; }
    if (r->hasParam("r")) {
      String which = r->getParam("r")->value();
      if (which == "fan")   { fanManual = true;   fanOverrideUntil = millis() + OVERRIDE_MS;   setFan(!fanOn); }
      if (which == "light") { lightManual = true; lightOverrideUntil = millis() + OVERRIDE_MS; setLight(!lightOn); }
    }
    r->redirect("/");
  });
  server.begin();
  Serial.println("Dashboard ready. MQ-2 needs ~2 min warm-up for valid gas readings.");
}

void loop() {
  if (mqtt.connected()) mqtt.loop();

  if (millis() - lastSensor >= SENSOR_MS) {
    lastSensor = millis();
    readSensors();
    applyAutomationRules();
    Serial.println(buildJson());
  }

  handleButtons();

  if (millis() - lastMqtt >= MQTT_MS) { lastMqtt = millis(); publishMqtt(); }
  if (millis() - lastPage >= 5000)    { lastPage = millis(); page = (page + 1) % 3; }

  drawOled();
}