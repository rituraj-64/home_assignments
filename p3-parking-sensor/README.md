# Project 3 — Ultrasonic Parking Assistant

**Folder:** `p3-parking-sensor/` · **Marks:** 10 · **Board:** Arduino Uno R3

Car-style reversing sensor. Beep rate rises and LED colour changes as an object approaches; exact distance and a proximity bar render on the OLED.

## 1. Components Used
| Component | Qty |
|---|---|
| Arduino Uno R3 | 1 |
| HC-SR04 ultrasonic sensor | 1 |
| OLED 0.96" I2C SSD1306 | 1 |
| Active buzzer | 1 |
| LED — red, yellow, green | 3 |
| Resistor 220 Ω | 3 |

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| HC-SR04 VCC | 5 V | Uno is 5 V-tolerant, no divider needed |
| HC-SR04 TRIG | D9 | |
| HC-SR04 ECHO | D10 | |
| OLED SDA / SCL | A4 / A5 | Uno hardware I2C pins, address 0x3C |
| Buzzer + | D6 | PWM pin, `tone()` |
| Green / Yellow / Red LED | D3 / D4 / D5 → 220 Ω → GND | |

## 3. How to Run
1. Open `p3-parking-sensor.ino`, install Adafruit SSD1306 + GFX.
2. Board: **Arduino Uno** · upload · Serial Monitor at **115200 baud**.
3. Move your hand toward the sensor to walk through all four zones.

### Library versions
| Library | Version installed |
|---|---|
| Adafruit SSD1306 | _fill in_ |
| Adafruit GFX Library | _fill in_ |

## 4. Zones
| Zone | Distance | LEDs | Buzzer |
|---|---|---|---|
| SAFE | > 60 cm | green | silent |
| CAUTION | 30–60 cm | yellow | beep every 800 ms |
| CLOSE | 15–30 cm | yellow + red | beep every 300 ms |
| DANGER | < 15 cm | red | continuous 1500 Hz |

## 5. Noise Handling
Each measurement is the mean of 5 pings taken 10 ms apart. Single HC-SR04 readings scatter badly off soft or angled surfaces; averaging removes most of the jitter without a visible lag.

## Link from Wokwi: https://wokwi.com/projects/470261814936523777