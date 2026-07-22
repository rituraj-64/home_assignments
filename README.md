# IIT Jammu Summer School 2026 — IoT & Drones Home Assignments

Submissions for the 9 home-assignment projects. Each project lives in its own folder with an Arduino sketch, a README, and media.

**Author:** Ritu Raj (25BEC079), SMVDU Katra

## Projects

| # | Project | Folder | Board | Marks | Status | Demo |
|---|---------|--------|-------|-------|--------|------|
| 1 | Smart Room Climate Monitor | [p1](p1-climate-monitor) | ESP32 | 10 | 🚧 | – |
| 2 | Gas & Fire Safety Alert | [p2](p2-gas-fire-alert) | Uno | 10 | 🚧 | – |
| 3 | Ultrasonic Parking Assistant | [p3](p3-parking-sensor) | Uno | 10 | 🚧 | – |
| 5 | Bluetooth Home Light Controller | [p5](p5-bt-light-control) | ESP32 | 10 | 🚧 | – |
| 6 | Wi-Fi Weather Dashboard | [p6](p6-wifi-dashboard) | ESP32 | 15 | 🚧 | – |
| 7 | Motion Security Camera | [p7](p7-security-cam) | ESP32-CAM | 15 | 🚧 | – |
| 8 | Pressure & Altitude Logger | [p8](p8-pressure-logger) | ESP32 | 15 | 🚧 | – |
| 9 | Stepper Motor Positioner | [p9](p9-stepper-controller) | Uno | 15 | 🚧 | – |
| 10 | Full Home Automation Hub | [p10](p10-home-hub) | ESP32 | 20 | 🚧 | – |


## Hardware
Arduino Uno R3 · ESP32 Dev Board (38-pin) · ESP32-CAM (OV2640) · DHT11 · BMP280 · MQ-2 ·
capacitive soil moisture · LDR ×2 · PIR HC-SR501 · HC-SR04 ×2 · IR ×2 · flame sensor ·
SG90 servo · DC motor + L298N · 28BYJ-48 + ULN2003 · 2-ch relay · buzzer ×2 ·
OLED 0.96" SSD1306 · HC-05 · TP4056 + 18650

## Libraries
| Library | Used by |
|---|---|
| DHTesp | p1, p6, p10 |
| Adafruit SSD1306 + Adafruit GFX | p1, p3, p6, p8, p9, p10 |
| Adafruit BMP280 | p6, p8 |
| ESPAsyncWebServer + AsyncTCP | p6, p10 |
| PubSubClient | p10 |
| Stepper (bundled with IDE) | p9 |
| BluetoothSerial (bundled with ESP32 core) | p5 |