/*
 * Project 6 - Wi-Fi Weather Dashboard
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32 serves a live HTML dashboard on port 80 plus a /data JSON endpoint.
 * Sensors: DHT11 (GPIO4), BMP280 (I2C), LDR divider (GPIO34). OLED shows IP.
 *
 * Copy config.h.example -> config.h in THIS folder and fill in your Wi-Fi.
 * Libraries: ESPAsyncWebServer + AsyncTCP, Adafruit_BMP280, DHTesp, Adafruit_SSD1306.
 */

#include <WiFi.h>
#include <Wire.h>
#include <DHTesp.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>
#include <ESPAsyncWebServer.h>
#include "config.h"

#define DHT_PIN  4
#define LDR_PIN 34

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BMP280  bmp;
DHTesp           dht;
AsyncWebServer   server(80);

float temperature = 0, humidity = 0, pressure = 0, altitude = 0;
int   lightPercent = 0;
bool  bmpOk = false;
unsigned long lastRead = 0, lastWifiCheck = 0;

void readSensors() {
  TempAndHumidity d = dht.getTempAndHumidity();
  if (!isnan(d.temperature)) { temperature = d.temperature; humidity = d.humidity; }

  if (bmpOk) {
    pressure = bmp.readPressure() / 100.0F;      // Pa -> hPa
    altitude = bmp.readAltitude(1013.25);        // standard sea-level reference
  }

  int raw = analogRead(LDR_PIN);
  lightPercent = constrain(map(raw, 0, 4095, 0, 100), 0, 100);
}

String buildJson() {
  String j = "{";
  j += "\"temp\":"      + String(temperature, 1) + ",";
  j += "\"humidity\":"  + String(humidity, 0)    + ",";
  j += "\"pressure\":"  + String(pressure, 1)    + ",";
  j += "\"altitude\":"  + String(altitude, 1)    + ",";
  j += "\"light\":"     + String(lightPercent)   + ",";
  j += "\"uptime_s\":"  + String(millis() / 1000);
  j += "}";
  return j;
}

/* Card colour shifts with temperature so the page reads at a glance. */
String tempColour() {
  if (temperature > 35) return "#c0392b";
  if (temperature > 28) return "#e67e22";
  if (temperature < 20) return "#2980b9";
  return "#27ae60";
}

String buildHtmlPage() {
  String h = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<meta http-equiv='refresh' content='10'>"
               "<title>ESP32 Weather Dashboard</title><style>"
               "body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:24px}"
               "h1{font-size:20px;font-weight:600;margin:0 0 4px}"
               "p.sub{color:#888;font-size:13px;margin:0 0 20px}"
               ".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:14px}"
               ".card{border-radius:10px;padding:16px}"
               ".label{font-size:12px;text-transform:uppercase;letter-spacing:.06em;opacity:.8}"
               ".value{font-size:30px;font-weight:600;margin-top:6px}"
               ".unit{font-size:14px;opacity:.75;margin-left:3px}"
               "</style></head><body>");

  h += F("<h1>IIT Jammu IoT - Weather Dashboard</h1>");
  h += "<p class='sub'>ESP32 @ " + WiFi.localIP().toString() +
       " &middot; SSID " + String(WIFI_SSID) +
       " &middot; auto-refresh 10 s &middot; uptime " + String(millis() / 1000) + " s</p>";

  h += "<div class='grid'>";
  h += "<div class='card' style='background:" + tempColour() + "'><div class='label'>Temperature</div>"
       "<div class='value'>" + String(temperature, 1) + "<span class='unit'>&deg;C</span></div></div>";
  h += "<div class='card' style='background:#34495e'><div class='label'>Humidity</div>"
       "<div class='value'>" + String(humidity, 0) + "<span class='unit'>%</span></div></div>";
  h += "<div class='card' style='background:#16a085'><div class='label'>Pressure</div>"
       "<div class='value'>" + String(pressure, 1) + "<span class='unit'>hPa</span></div></div>";
  h += "<div class='card' style='background:#8e44ad'><div class='label'>Altitude</div>"
       "<div class='value'>" + String(altitude, 0) + "<span class='unit'>m</span></div></div>";
  h += "<div class='card' style='background:#d35400'><div class='label'>Light</div>"
       "<div class='value'>" + String(lightPercent) + "<span class='unit'>%</span></div></div>";
  h += "</div>";

  h += F("<p class='sub' style='margin-top:20px'>JSON endpoint: <code>/data</code></p>");
  h += F("</body></html>");
  return h;
}

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500); Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) Serial.println("IP address: " + WiFi.localIP().toString());
  else                               Serial.println("Wi-Fi connect failed - will retry every 30 s");
}

void showStartupScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Weather Dashboard");
  display.setCursor(0, 20);
  display.print("SSID: "); display.println(WIFI_SSID);
  display.setCursor(0, 34);
  display.print("IP:   ");
  display.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("not connected"));
  display.setCursor(0, 52);
  display.print("Open that IP in a browser");
  display.display();
}

void setup() {
  Serial.begin(115200);
  dht.setup(DHT_PIN, DHTesp::DHT11);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("WARN: OLED not found");

  bmpOk = bmp.begin(0x76) || bmp.begin(0x77);    // module ships as either address
  if (!bmpOk) Serial.println("WARN: BMP280 not found at 0x76 or 0x77 - run an I2C scanner");

  connectWifi();
  showStartupScreen();

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "text/html", buildHtmlPage());
  });
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "application/json", buildJson());
  });
  server.onNotFound([](AsyncWebServerRequest *req) { req->send(404, "text/plain", "Not found"); });
  server.begin();
  Serial.println("HTTP server started on port 80");
}

void loop() {
  if (millis() - lastRead >= 5000) {
    lastRead = millis();
    readSensors();
    Serial.println(buildJson());
  }

  // Auto-reconnect every 30 s if the link drops.
  if (millis() - lastWifiCheck >= 30000) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Wi-Fi lost - reconnecting");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }
}