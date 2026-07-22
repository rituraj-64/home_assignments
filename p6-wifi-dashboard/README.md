# Project 6 — Wi-Fi Weather Dashboard

**Folder:** `p6-wifi-dashboard/` · **Marks:** 15 · **Board:** ESP32 Dev Board

ESP32 hosts a self-contained HTML dashboard on port 80 — no cloud, no subscription. Five live values, colour-coded cards, 10-second auto-refresh, plus a `/data` JSON endpoint.

## 1. Components Used
ESP32 Dev Board · DHT11 · BMP280 · LDR + 10 kΩ resistor · OLED SSD1306 · breadboard

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| DHT11 DATA | GPIO4 | 10 kΩ pull-up to 3.3 V |
| BMP280 VCC | **3.3 V** | 5 V destroys it |
| BMP280 SDA / SCL | GPIO21 / GPIO22 | address 0x76 **or** 0x77 |
| OLED SDA / SCL | GPIO21 / GPIO22 | same bus, address 0x3C |
| LDR divider | 3.3 V → LDR → GPIO34 → 10 kΩ → GND | |

The BMP280 and OLED share one I2C bus — that is the point of I2C addressing. Run an I2C scanner sketch first and record which addresses appear.

## 3. Setup — Credentials
Copy `config.h.example` from the repo root into **this folder** as `config.h` and fill in your Wi-Fi name and password. `config.h` is gitignored, so credentials never reach GitHub.

```cpp
#define WIFI_SSID     "YourNetwork"
#define WIFI_PASSWORD "YourPassword"
```

## 4. How to Run
1. Install: **ESPAsyncWebServer** + **AsyncTCP** (both from GitHub — not in Library Manager), DHTesp, Adafruit BMP280, Adafruit SSD1306, Adafruit GFX.
2. Board **ESP32 Dev Module**, upload, Serial Monitor at **115200 baud**.
3. The serial log and the OLED both print the assigned IP, typically `192.168.1.x` or `192.168.0.x` on a home router.
4. Open that IP in any browser on the **same network**. Phone and laptop can both connect simultaneously.

### Library versions
| Library | Version installed |
|---|---|
| ESPAsyncWebServer / AsyncTCP | _fill in_ |
| Adafruit BMP280 | _fill in_ |
| DHTesp · Adafruit SSD1306 / GFX | _fill in_ |

## 5. Endpoints
| Route | Returns |
|---|---|
| `/` | HTML dashboard, self-refreshing every 10 s via `<meta http-equiv="refresh">` |
| `/data` | `{"temp":28.5,"humidity":65,"pressure":1013.2,"altitude":450,"light":72,"uptime_s":183}` |
| anything else | 404 plain text |

The dashboard HTML is built in `buildHtmlPage()` — CSS is inlined so the page has zero external dependencies and loads even with no internet, only LAN.

## 6. Reconnection Handling
`loop()` checks Wi-Fi status every 30 s and re-issues `WiFi.begin()` if the link dropped. Initial connection has a 20 s timeout so a wrong password doesn't hang the boot forever — the sketch continues with sensors and OLED working.

## Link from Wokwi: https://wokwi.com/projects/470261941591934977