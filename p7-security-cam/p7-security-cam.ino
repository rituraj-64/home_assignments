/*
 * Project 7 - Motion-Activated Security Camera
 * IIT Jammu Summer School 2026 | IoT & Drones
 *
 * ESP32-CAM (AI-Thinker) + PIR HC-SR501 on GPIO13.
 * STANDBY: camera idle. ALERT: MJPEG stream live, buzzer + LED, event logged.
 * Returns to STANDBY after 60 s with no motion.
 *
 * UPLOAD PROCEDURE (ESP32-CAM has no USB):
 *   1. FTDI 5V->5V, GND->GND, FTDI TX->U0R, FTDI RX->U0T
 *   2. Jumper GPIO0 to GND, then press RESET
 *   3. Board: "AI Thinker ESP32-CAM", upload at 115200
 *   4. REMOVE the GPIO0 jumper and press RESET again - it will not boot otherwise
 *
 * Cannot be simulated in Wokwi (no camera peripheral).
 */

#include "esp_camera.h"
#include <WiFi.h>
#include "config.h"

// AI-Thinker ESP32-CAM pin map
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM   0
#define SIOD_GPIO_NUM  26
#define SIOC_GPIO_NUM  27
#define Y9_GPIO_NUM    35
#define Y8_GPIO_NUM    34
#define Y7_GPIO_NUM    39
#define Y6_GPIO_NUM    36
#define Y5_GPIO_NUM    21
#define Y4_GPIO_NUM    19
#define Y3_GPIO_NUM    18
#define Y2_GPIO_NUM     5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM  23
#define PCLK_GPIO_NUM  22

#define PIR_PIN    13
#define BUZZER_PIN 14
#define LED_PIN     2

#define MOTION_TIMEOUT 60000UL     // back to standby after 60 s of quiet
#define LOG_SIZE 5

WiFiServer server(80);

volatile bool motionFlag = false;
bool alertMode = false;
unsigned long lastMotion = 0;

unsigned long eventLog[LOG_SIZE] = {0};
int eventCount = 0;

void IRAM_ATTR pirISR() { motionFlag = true; }

void logEvent(unsigned long t) {
  eventLog[eventCount % LOG_SIZE] = t;
  eventCount++;
}

bool startCamera() {
  camera_config_t c;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer   = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM;  c.pin_d1 = Y3_GPIO_NUM;
  c.pin_d2 = Y4_GPIO_NUM;  c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM;  c.pin_d5 = Y7_GPIO_NUM;
  c.pin_d6 = Y8_GPIO_NUM;  c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM;   c.pin_pclk  = PCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href  = HREF_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM;   c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size   = psramFound() ? FRAMESIZE_VGA : FRAMESIZE_QVGA;
  c.jpeg_quality = psramFound() ? 12 : 15;
  c.fb_count     = psramFound() ? 2 : 1;

  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) { Serial.printf("Camera init failed: 0x%x\n", err); return false; }
  return true;
}

String buildPage() {
  String h = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>ESP32-CAM Security</title><style>"
               "body{font-family:system-ui,sans-serif;background:#111;color:#eee;padding:20px}"
               "img{width:100%;max-width:640px;border-radius:8px;border:2px solid #333}"
               ".alert{color:#e74c3c;font-weight:600}.ok{color:#2ecc71;font-weight:600}"
               "li{font-family:monospace;font-size:13px}</style></head><body>");
  h += F("<h2>Motion Security Camera</h2><p>Status: ");
  h += alertMode ? F("<span class='alert'>MOTION DETECTED</span>") : F("<span class='ok'>STANDBY</span>");
  h += F("</p><img src='/stream'><h3>Recent events</h3><ul>");
  if (eventCount == 0) h += F("<li>no events yet</li>");
  int shown = eventCount < LOG_SIZE ? eventCount : LOG_SIZE;
  for (int i = 0; i < shown; i++) {
    unsigned long t = eventLog[(eventCount - 1 - i) % LOG_SIZE];
    h += "<li>#" + String(eventCount - i) + " at " + String(t / 1000) + " s uptime</li>";
  }
  h += F("</ul></body></html>");
  return h;
}

/* Blocking MJPEG push - one client at a time, which is fine for this project. */
void streamTo(WiFiClient &client) {
  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: multipart/x-mixed-replace; boundary=frame"));
  client.println();
  while (client.connected()) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) break;
    client.println(F("--frame"));
    client.println(F("Content-Type: image/jpeg"));
    client.printf("Content-Length: %u\r\n\r\n", fb->len);
    client.write(fb->buf, fb->len);
    client.println();
    esp_camera_fb_return(fb);
    if (!alertMode) break;                 // stop streaming once back in standby
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  if (!startCamera()) { Serial.println("FATAL: camera unavailable"); while (true) delay(1000); }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print('.'); }
  Serial.println("\nStream at: http://" + WiFi.localIP().toString());

  attachInterrupt(digitalPinToInterrupt(PIR_PIN), pirISR, RISING);
  server.begin();
  Serial.println("STATE: STANDBY");
}

void loop() {
  if (motionFlag) {
    motionFlag = false;
    lastMotion = millis();
    if (!alertMode) {
      alertMode = true;
      logEvent(millis());
      digitalWrite(LED_PIN, HIGH);
      digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);
      Serial.printf("STATE: STANDBY -> ALERT  (event #%d at %lu ms)\n", eventCount, millis());
    }
  }

  if (alertMode && millis() - lastMotion > MOTION_TIMEOUT) {
    alertMode = false;
    digitalWrite(LED_PIN, LOW);
    Serial.println("STATE: ALERT -> STANDBY (60 s no motion)");
  }

  WiFiClient client = server.available();
  if (!client) return;

  String req = client.readStringUntil('\r');
  client.readStringUntil('\n');

  if (req.indexOf("/stream") >= 0) {
    streamTo(client);
  } else {
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html"));
    client.println(F("Connection: close"));
    client.println();
    client.print(buildPage());
  }
  client.stop();
}