# Project 10 — Full IoT Home Automation Hub (Capstone)

**Folder:** `p10-home-hub/` · **Marks:** 20 · **Board:** ESP32 Dev Board · **Compulsory**

Everything from projects 1–6 combined: four sensors, two automated relays, a safety interlock, a web dashboard with manual toggles, and MQTT telemetry.

## 1. System Architecture

```
   DHT11 ─┐
   MQ-2  ─┤                  ┌─► Relay 1 (fan)
   PIR   ─┼──►  ESP32  ──────┼─► Relay 2 (light)
   LDR   ─┘   (rules engine) ├─► OLED  (3 pages, 5 s cycle)
                │            └─► Buzzer + LEDs
                │
                ├──► HTTP :80  ──► browser dashboard (auto-refresh 10 s)
                └──► MQTT      ──► broker.hivemq.com  iitjammu/<name>/home
```

Sensors are polled every 5 s into globals; the rules engine runs immediately after each poll; MQTT publishes every 30 s. Nothing in the loop blocks — the whole thing is `millis()`-driven.

## 2. Components Used
ESP32 Dev Board · DHT11 · MQ-2 · PIR HC-SR501 · LDR + 10 kΩ · 2-channel relay · OLED SSD1306 · buzzer · red/green LED · 2 push buttons

## 3. Wiring Summary
| From | To | Note |
|---|---|---|
| DHT11 DATA | GPIO4 | 10 kΩ pull-up to 3.3 V |
| MQ-2 AOUT | GPIO35 | sensor VCC on **5 V** |
| PIR OUT | GPIO13 | VCC 5 V |
| LDR divider | GPIO34 | 3.3 V → LDR → GPIO34 → 10 kΩ → GND |
| Relay IN1 (fan) | GPIO26 | **active-LOW** |
| Relay IN2 (light) | GPIO27 | active-LOW |
| OLED SDA / SCL | GPIO21 / GPIO22 | 3.3 V, 0x3C |
| Buzzer | GPIO14 | |
| Red LED (gas alert) | GPIO25 | |
| Green LED (system OK) | GPIO2 | on-board LED |
| Fan / light override buttons | GPIO0 / GPIO32 | `INPUT_PULLUP` |

**ADC note:** GPIO34 and GPIO35 are both ADC1 channels. This is deliberate — ADC2 is unusable while Wi-Fi is active on the ESP32, so any analog input in a Wi-Fi project must sit on ADC1 (GPIO32–39).

## 4. Automation Rules

**Rule 1 — Fan (Relay 1), hysteresis**
ON above 32 °C, OFF below 28 °C. The 4-degree gap prevents the relay chattering when the room sits at the threshold.

**Rule 2 — Light (Relay 2), presence + darkness**
ON when LDR < 20 % **and** motion detected. OFF when LDR > 60 % (daylight arrived) **or** no motion for 3 minutes. The AND on turn-on and OR on turn-off means it will not switch on for an empty dark room, and will not stay on after you leave.

**Rule 3 — Gas safety, overrides everything**
MQ-2 above 60 % → buzzer, red LED, **both relays forced OFF**, `GAS_DANGER` published to MQTT, and the dashboard toggle endpoint returns HTTP 423 Locked. This rule is evaluated first in `applyAutomationRules()` and returns early, so no comfort rule can re-energise a relay during a gas event. Cutting power to loads during a suspected gas leak removes ignition sources — a relay arc is exactly what you do not want near LPG.

## 5. Manual Override Logic
Pressing a physical button, or clicking a dashboard toggle, sets that relay's `*Manual` flag and an expiry 10 minutes out. While the flag is set, the corresponding auto rule is skipped entirely — the relay holds whatever state you chose. On expiry the flag clears, an `EVENT:` line is logged, and automatic control resumes at the next sensor poll. The gas rule ignores override flags completely.

## 6. Setup
1. Copy `config.h.example` → `config.h` in this folder; set Wi-Fi and your MQTT topic prefix (`iitjammu/<yourname>`).
2. Install: ESPAsyncWebServer + AsyncTCP, PubSubClient, DHTesp, Adafruit SSD1306, Adafruit GFX.
3. Board **ESP32 Dev Module**, upload, Serial Monitor at **115200 baud**.
4. **Let the MQ-2 warm up 2 minutes** before trusting gas readings.
5. Open the printed IP in a browser. Subscribe in MQTT Explorer to `iitjammu/<yourname>/#` to see telemetry.

### Library versions
| Library | Version installed |
|---|---|
| ESPAsyncWebServer / AsyncTCP | _fill in_ |
| PubSubClient | _fill in_ |
| DHTesp · Adafruit SSD1306 / GFX | _fill in_ |

## 7. Endpoints
| Route | Purpose |
|---|---|
| `/` | dashboard with sensor cards, relay states, toggle buttons |
| `/data` | JSON payload, same shape as the MQTT message |
| `/toggle?r=fan` / `?r=light` | manual toggle, 423 during gas alert |

## 8. MQTT Payload
Published to `iitjammu/<yourname>/home` every 30 s:

```json
{"temp":29.4,"humidity":61,"gas":18,"pir":1,"light":34,
 "fan":"OFF","light_relay":"ON","alert":false,"uptime":"0d 01:23"}
```

Gas alerts additionally publish `GAS_DANGER` to `iitjammu/<yourname>/alert`.

> broker.hivemq.com is a **public** broker with no authentication. Anyone can read your topic. Fine for coursework, never for anything real.

## 9. OLED Pages
Cycles every 5 s: (1) temperature + humidity, (2) gas + PIR + LDR, (3) relay states + uptime. During a gas alert all three are replaced by a full-screen `GAS ALERT!`.

## Link from Wokwi: https://wokwi.com/projects/470274480657325057