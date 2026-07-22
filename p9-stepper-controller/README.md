# Project 9 — Stepper Motor Precision Positioner

**Folder:** `p9-stepper-controller/` · **Marks:** 15 · **Board:** Arduino Uno R3 · **Compulsory**

Potentiometer sets a target angle, two buttons jog 45° each way, a third zeroes the position. The OLED shows current angle, target, direction, absolute step count, and a dial indicator.

## 1. Components Used
Arduino Uno R3 · 28BYJ-48 stepper + ULN2003 driver board · 10 kΩ potentiometer · 3 push buttons · OLED SSD1306 · LED · resistors

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| ULN2003 VCC / GND | 5 V / GND | |
| ULN2003 IN1–IN4 | D8, D9, D10, D11 | |
| Motor | ULN2003 5-pin connector | keyed, only fits one way |
| Potentiometer | outer → 5 V and GND, wiper → A0 | |
| Buttons CW / CCW / HOME | D2 / D3 / D4 | 10 kΩ pull-downs, pressed = HIGH |
| OLED SDA / SCL | A4 / A5 | |
| Status LED | D13 | lit while stepping |

> **Coil order:** the sketch declares `Stepper myStepper(STEPS_PER_REV, 8, 10, 9, 11)` — note **8, 10, 9, 11**, not 8, 9, 10, 11. The Arduino `Stepper` library expects the coils in IN1-IN3-IN2-IN4 order. Wire them sequentially and pass them swapped, or the motor buzzes and vibrates without turning. This trips up nearly everyone the first time.

## 3. Steps Per Revolution — 2048 or 4096?
The assignment brief says 4096 in the task list but uses `STEPS_PER_REV = 2048` in its own code snippet. Both numbers are real; they describe different drive modes.

The 28BYJ-48 has a 32-step internal rotor and a reduction gearbox specified as 1/64 (the true ratio is 63.68395, which is why long runs accumulate a small error):

| Drive mode | Steps per motor revolution | Steps per output revolution |
|---|---|---|
| Full-step, 4-phase — what the Arduino `Stepper` library does | 32 | **32 × 64 = 2048** |
| Half-step, 8-phase — manual sequencing | 64 | **64 × 64 = 4096** |

**This sketch uses the `Stepper` library, so 2048 is correct.** Half-stepping would double the resolution to 0.088° per step instead of 0.176°, at the cost of writing the 8-phase sequence by hand and roughly halving the top speed.

### How gearing affects resolution
The gearbox is what makes this motor useful. The bare rotor moves 11.25° per step — useless for positioning. Divided by 64, each step becomes 0.176° at the output shaft, and torque is multiplied by roughly the same factor. That trade — resolution and torque bought with speed — is exactly why 3D printers and CNC machines use geared or micro-stepped drives rather than trying to position a motor directly.

## 4. Speed Limit
`setSpeed(12)` RPM. The 28BYJ-48 loses synchronisation above roughly 15 RPM under any load: the rotor cannot keep up with the commutation, steps are dropped, and because the driver has no feedback the tracked position silently diverges from reality. Once that happens only a HOME reset restores agreement.

## 5. Position Tracking
`currentSteps` is a signed `long` holding absolute position and may go negative. Angle is `fmod(currentSteps × 360.0 / 2048, 360)`, normalised into 0–360°. HOME sets `currentSteps = 0` without moving the motor — a logical origin, not a physical one, since there is no limit switch in the kit.

The pot-seek uses shortest-path logic: a target 350° away from 10° moves −20°, not +340°. There is a 3° deadband because potentiometer noise otherwise makes the motor hunt continuously.

## 6. How to Run
Install Adafruit SSD1306 + GFX (`Stepper` ships with the IDE). Board **Arduino Uno**, Serial Monitor at **115200 baud**.

## Link from Wokwi: https://wokwi.com/projects/470262021674840065