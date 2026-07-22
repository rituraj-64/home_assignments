# Project 7 — Motion-Activated Security Camera

**Folder:** `p7-security-cam/` · **Marks:** 15 · **Board:** ESP32-CAM (AI-Thinker, OV2640)

PIR-triggered camera. Idle in STANDBY, and on motion it switches to ALERT: buzzer chirp, red LED, live MJPEG stream in the browser, and a timestamped entry in a rolling 5-event log. Returns to STANDBY after 60 s of quiet.

## 1. Components Used
ESP32-CAM with OV2640 · PIR HC-SR501 · active buzzer · red LED + 220 Ω · USB-to-TTL (FTDI) adapter · breadboard

## 2. Programming the ESP32-CAM — Read Before You Try
The board has **no USB port**. You must upload through an FTDI adapter, and the procedure is unforgiving:

| FTDI | ESP32-CAM |
|---|---|
| 5V | 5V |
| GND | GND |
| TX | U0R |
| RX | U0T |

1. Wire as above. **TX goes to U0R and RX goes to U0T** — crossed over, not straight through.
2. Jumper **GPIO0 to GND**. This is what puts the chip in flash mode.
3. Press the RESET button on the board.
4. Arduino IDE → Board: **AI Thinker ESP32-CAM** → select port → Upload at 115200.
5. When upload finishes, **remove the GPIO0–GND jumper** and press RESET again.

> The board will not boot with GPIO0 still tied to GND. If it appears dead after a successful upload, this is why — it is sitting in the bootloader, not running your sketch. This is far and away the most common failure on this project.

If upload fails with `Failed to connect: Timed out waiting for packet header`, the usual causes are: GPIO0 jumper not seated, FTDI set to 3.3 V instead of 5 V, or the FTDI supplying too little current — power the board from a separate 5 V supply with grounds tied together.

## 3. Sensor Wiring
| From | To | Note |
|---|---|---|
| PIR VCC | 5 V | |
| PIR OUT | GPIO13 | one of the few free pins on this board |
| PIR GND | GND | |
| Red LED | GPIO2 → 220 Ω → GND | GPIO2 is also used by SD in 4-bit mode |
| Buzzer + | GPIO14 | |

The HC-SR501 has two trimpots — sensitivity and hold time — and a jumper for repeat vs single trigger. Set it to **repeat trigger (H)** so the hold timer restarts on continued motion.

## 4. How to Run
1. Copy `config.h.example` → `config.h` in this folder, fill in your Wi-Fi.
2. Upload per section 2.
3. Serial Monitor at **115200 baud** prints the IP once connected.
4. Open that IP in a browser. The page shows the live stream, current state, and the event log.

## 5. State Machine
| State | Camera | LED | Buzzer | Trigger to leave |
|---|---|---|---|---|
| STANDBY | idle | off | silent | PIR rising edge |
| ALERT | streaming | on | 200 ms chirp on entry | 60 s with no motion |

Motion is caught by an interrupt (`attachInterrupt` on GPIO13, RISING) so no event is missed while the loop is busy pushing frames. State transitions are printed to serial.

## 6. Frame Size and PSRAM
The sketch checks `psramFound()` at init: with PSRAM it runs VGA at quality 12 with two frame buffers, without it it drops to QVGA quality 15 with one. Most AI-Thinker boards have PSRAM; if yours streams at a crawl, this is the first thing to check.