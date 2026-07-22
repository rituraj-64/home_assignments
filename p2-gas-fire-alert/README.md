# Project 2 — Gas & Fire Safety Alert System

**Folder:** `p2-gas-fire-alert/` · **Marks:** 10 · **Board:** Arduino Uno R3

Dual-sensor safety device. MQ-2 gas level and a flame sensor drive a three-level alert (SAFE / WARNING / DANGER) with distinct buzzer patterns for gas, flame, and both together.

## 1. Components Used
| Component | Qty |
|---|---|
| Arduino Uno R3 | 1 |
| MQ-2 gas sensor (LPG / smoke) | 1 |
| Flame sensor module | 1 |
| Active buzzer | 1 |
| LED — red, yellow, green | 3 |
| Resistor 220 Ω | 3 |
| Push button (silence) | 1 |

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| MQ-2 VCC | **5 V** | 3.3 V is not enough to drive the heater |
| MQ-2 AOUT | A0 | |
| Flame DO | D7 | **active-LOW**: LOW = flame present |
| Flame AO | A1 | optional analog reading |
| Green LED | D10 → 220 Ω → GND | |
| Yellow LED | D11 → 220 Ω → GND | |
| Red LED | D12 → 220 Ω → GND | |
| Buzzer + | D9 | PWM pin, driven with `tone()` |
| Silence button | D2 → button → GND | `INPUT_PULLUP` |

## 3. How to Run
1. Open `p2-gas-fire-alert.ino` in Arduino IDE 2.x. No external libraries needed.
2. Board: **Arduino Uno** · select port · upload.
3. Serial Monitor at **115200 baud**.
4. **Let the MQ-2 heat for 1–2 minutes** before trusting any reading — the sketch prints a `[warming up]` marker during this window.
5. Test flame detection with a lighter or a torch beam; test gas with a butane lighter held *unlit* near the sensor.

### Library versions
No external libraries. Arduino IDE version: _fill in_ · AVR board package: _fill in_

## 4. Why the Flame Sensor is Active-LOW
The module's comparator output sits HIGH at rest and is pulled LOW when IR in the flame band exceeds the trimpot threshold. This is the standard open-collector convention — it means a broken wire reads as "no flame" rather than a false alarm, and it lets several sensors share one input line. The sketch therefore tests `digitalRead(7) == LOW` for detection.

## 5. Independent Alarm Patterns
| Condition | Buzzer |
|---|---|
| WARNING (gas 30–60 %) | 1 beep per second, 800 Hz |
| DANGER — gas only | continuous 1000 Hz |
| DANGER — flame only | fast 100 ms chirp at 3000 Hz |
| DANGER — gas **and** flame | alternating 1200/2500 Hz warble |

All patterns are `millis()`-driven, so sensing never pauses while the buzzer is sounding.

## 6. Bonus Challenge — Implemented
Silence button on D2. Pressing during an alert mutes the buzzer for 30 s while the LEDs stay live; the alarm re-arms automatically and re-sounds if the condition persists.

## Link from Wokwi: https://wokwi.com/projects/470261761314439169