# Project 1 — Smart Room Climate Monitor

**Folder:** `p1-climate-monitor/` · **Marks:** 10 · **Board:** ESP32 Dev Board (38-pin)

Live temperature + humidity display with a threshold alarm. Reads the DHT11 every 2 s, renders to an SSD1306 OLED, raises a buzzer + red LED when temperature exceeds 38 °C or humidity exceeds 80 %, and streams CSV to the serial monitor every 5 s.

## 1. Components Used
| Component | Qty |
|---|---|
| ESP32 Dev Board (38-pin) | 1 |
| DHT11 temperature & humidity sensor | 1 |
| OLED 0.96" I2C SSD1306 | 1 |
| Active buzzer | 1 |
| LED — red, green | 2 |
| Resistor 220 Ω (LEDs), 10 kΩ (DHT pull-up) | 3 |
| Breadboard + jumper wires | — |

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| DHT11 VCC | 3.3 V | |
| DHT11 DATA | GPIO4 | 10 kΩ pull-up to 3.3 V |
| DHT11 GND | GND | |
| OLED VCC | **3.3 V** | 5 V will damage the display |
| OLED SDA / SCL | GPIO21 / GPIO22 | I2C address 0x3C |
| Red LED | GPIO25 → 220 Ω → LED → GND | |
| Green LED | GPIO26 → 220 Ω → LED → GND | |
| Buzzer + / − | GPIO27 / GND | |

## 3. How to Run
1. Open `p1-climate-monitor.ino` in Arduino IDE 2.x.
2. Install the libraries listed below via Library Manager.
3. Board: **ESP32 Dev Module** · Port: your COM/ttyUSB port · Upload speed 921600.
4. Upload, then open Serial Monitor at **115200 baud**.
5. Breathe on the DHT11 to push humidity past 80 % and trigger the alarm.

### Library versions
| Library | Version installed |
|---|---|
| DHTesp (beegee-tokyo) | _fill in_ |
| Adafruit SSD1306 | _fill in_ |
| Adafruit GFX Library | _fill in_ |
| esp32 board package (Espressif) | _fill in_ |

## 4. Design Notes
- **No `delay()` in the loop.** Sensor reads (2 s), CSV logging (5 s), OLED page cycling (5 s) and the 1 s buzzer pulse each run off their own `millis()` timer, so nothing blocks anything else.
- **Buzzer fires on the rising edge only** — it beeps once for 1 s when the threshold is first crossed rather than sounding continuously, which is what the brief asks for.
- The DHT11 returns `NaN` on a failed read; the sketch detects this and shows an error page instead of drawing garbage.

## 5. Bonus Challenge — Implemented
Session max/min temperature tracking. Page 2 of the OLED cycles in every 5 s showing the highest and lowest temperature seen since power-on, plus uptime.

## Link from Wokwi: https://wokwi.com/projects/470261699773508609