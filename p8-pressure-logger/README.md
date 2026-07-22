# Project 8 — IoT Pressure & Altitude Logger

**Folder:** `p8-pressure-logger/` · **Marks:** 15 · **Board:** ESP32 Dev Board

Barometric logger with a 24-sample circular buffer and a rising/falling/stable trend indicator — the same principle weather stations use to forecast a few hours ahead.

## 1. Components Used
ESP32 Dev Board · BMP280 · OLED SSD1306 · 10 kΩ potentiometer · red + green LED · resistors

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| BMP280 VCC | **3.3 V** | critical — 5 V destroys the sensor |
| BMP280 SDA / SCL | GPIO21 / GPIO22 | 0x76 or 0x77 |
| OLED SDA / SCL | GPIO21 / GPIO22 | same bus, 0x3C |
| Potentiometer | outer pins → 3.3 V and GND, wiper → GPIO34 | sets local altitude 0–2000 m |
| Green LED | GPIO25 → 220 Ω → GND | lit when stable or rising |
| Red LED | GPIO26 → 220 Ω → GND | lit when falling |

Run an I2C scanner sketch first and record which address your BMP280 answers on — the sketch tries both.

## 3. How to Run
Install Adafruit BMP280, Adafruit SSD1306, Adafruit GFX. Board **ESP32 Dev Module**, Serial Monitor at **115200 baud**. Samples every 30 s; the OLED alternates between the readings page and the trend page every 5 s.

### Library versions
| Library | Version installed |
|---|---|
| Adafruit BMP280 | _fill in_ |
| Adafruit SSD1306 / GFX | _fill in_ |

## 4. The Sea-Level Pressure Formula
A barometer reads the pressure *where it sits*. Since pressure falls with altitude, two stations at different heights report different values for identical weather — so readings are useless for comparison until they're **reduced to sea level**.

```
P0 = P / (1 − h/44330)^5.255
```

Where `P` is measured station pressure, `h` is your altitude in metres, and `P0` is the equivalent sea-level pressure. The constants come from the International Standard Atmosphere: 44330 m is the notional height at which the linear temperature lapse rate would reach absolute zero, and the exponent 5.255 is `g·M/(R·L)` for standard air.

**Why this matters in practice:** at roughly 250 m elevation, station pressure runs about 30 hPa below sea-level pressure. Without the correction you would read ~983 hPa on a perfectly clear day and conclude a storm was coming. The potentiometer lets you dial in your actual local altitude so the compensation is right for where you are.

The reverse direction is what `bmp.readAltitude(1013.25)` does — it assumes standard sea-level pressure and solves for height, which is why the altitude figure drifts as real weather moves through.

## 5. Trend Calculation
24 pressure samples live in a circular buffer indexed with `logIndex % 24`. The trend compares the newest sample against the oldest one still in the buffer, converted to pascals:

| Difference | Trend | Forecast shown |
|---|---|---|
| > +50 Pa | RISING | Fair weather |
| < −50 Pa | FALLING | Rain likely |
| within ±50 Pa | STABLE | No change |

A falling barometer means an approaching low-pressure system; rising means high pressure settling in. The 50 Pa (0.5 hPa) threshold is wide enough to ignore sensor noise, which is around ±12 Pa on the BMP280 at the filter settings used here.

## 6. Sampling Configuration
`setSampling()` uses the datasheet's weather-monitoring preset: 2× temperature oversampling, 16× pressure oversampling, IIR filter 16, 500 ms standby. Heavy filtering matters because door slams and HVAC produce pressure spikes far larger than the weather signal being tracked.

## Link from Wokwi: https://wokwi.com/projects/470261986633525249