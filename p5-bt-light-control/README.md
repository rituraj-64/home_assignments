# Project 5 — Bluetooth Home Light Controller

**Folder:** `p5-bt-light-control/` · **Marks:** 10 · **Board:** ESP32 Dev Board

Two relay channels controlled over ESP32 Classic Bluetooth SPP from any Android Bluetooth terminal, with physical override buttons and a 30-minute idle auto-off.

## 1. Components Used
ESP32 Dev Board (built-in Classic BT) · 2-channel relay module · 2 LEDs (simulated bulbs) · 2 push buttons · active buzzer · resistors · breadboard

## 2. Wiring Summary
| From | To | Note |
|---|---|---|
| Relay VCC | 5 V (Vin from USB) | active-LOW module |
| Relay IN1 / IN2 | GPIO26 / GPIO27 | |
| Button 1 | GPIO0 | on-board BOOT button, `INPUT_PULLUP` — pressed = LOW |
| Button 2 | GPIO35 | **input-only pin, no internal pull-up** — needs external 10 kΩ pull-down, pressed = HIGH |
| Buzzer + | GPIO14 | |
| Status LED | GPIO2 | on-board LED = BT client connected |

LEDs simulating bulbs go on the relay COM–NO terminals.

## 3. Pairing Instructions
1. Upload the sketch (Board: **ESP32 Dev Module**). Classic BT needs a partition scheme with room for the stack — use "Huge APP" if you hit a size error.
2. On Android, open **Settings → Bluetooth**, scan, and pair with **`IIT_IoT_HomeCtrl`**. No PIN.
3. Install **Serial Bluetooth Terminal** from the Play Store.
4. In the app: menu → Devices → tap `IIT_IoT_HomeCtrl` → connect. The ESP32's on-board LED lights when a client attaches.
5. Send single characters from the app's input box.

> iOS cannot connect: Apple does not expose Classic Bluetooth SPP to third-party apps. Use an Android phone or a laptop.

## 4. Command Reference
| Command | Action | Reply |
|---|---|---|
| `1` | Light 1 ON | `L1:ON L2:OFF` |
| `2` | Light 1 OFF | current state |
| `3` | Light 2 ON | current state |
| `4` | Light 2 OFF | current state |
| `5` | Both ON | `L1:ON L2:ON` |
| `6` | Both OFF | `L1:OFF L2:OFF` |
| `?` | Status query, no change | current state |
| anything else | — | `ERR: unknown command. Use 1-6 or ?` |

Every state-changing command also fires a 50 ms confirmation beep.

## 5. Auto-Off
If no Bluetooth command and no button press arrives for 30 minutes, both relays switch off and `AUTO-OFF: 30 min idle timeout` is sent to the connected client. The timer resets on any command or manual press.

## Link from Wokwi: https://wokwi.com/projects/470261894086196225