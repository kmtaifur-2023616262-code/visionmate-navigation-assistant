# VisionMate V2 — Wearable Navigation Assistant

An ESP32-based spatial awareness belt/assistant for visually impaired users, combining four ultrasonic sensors with a sample-accurate Bluetooth A2DP stereo tone generator (`M90 pro`).

## Visuals

| Schematic & Wiring Diagram | Prototype Demonstration |
| :---: | :---: |
| ![Schematic & Wiring Diagram](<Schematic & Wiring Diagram.png>) | ![Prototype Demonstration](<Prototype%20Demonstration.png>) |

*(If any preview fails to render, rename the files to `schematic.png` and `prototype.png` without spaces/`&`.)*

## Alert Mapping (<= 80 cm)
- **Front obstacle:** `1200 Hz` on both channels; beep period mapped `60–250 ms` by distance.
- **Left + Right obstacles:** `800 Hz` on both channels; beep period mapped `80–300 ms`.
- **Left only:** `500 Hz` left, right muted; beep period mapped `100–400 ms`.
- **Right only:** `500 Hz` right, left muted; beep period mapped `100–400 ms`.
- **Clear path:** Silent (`0 Hz`), `300 ms` default period.

## Hardware & Software
- ESP32 (Classic Bluetooth A2DP Source support)
- 4x HC-SR04 ultrasonic sensors (`TRIG`: `2, 16, 14, 26`, `ECHO`: `4, 17, 25, 27`)
- Wiring notes: [docs/wiring.md](docs/wiring.md)

## How Another Person Can Reproduce This
1. Install **ESP32 Arduino core** in Arduino IDE (Classic Bluetooth / A2DP supported).
2. Download **ESP32-A2DP** from GitHub (`pschatzmann/ESP32-A2DP`), then in Arduino IDE go to **Sketch → Include Library → Add .ZIP Library...** and select the downloaded `.zip` (the exact archive used originally was not pinned, so use a current compatible release).
3. Open `firmware/visionmate_v2/visionmate_v2.ino`, verify target device name (`"M90 pro"`), select your ESP32 board & port, and upload.

## Known Notes & Discrepancies
- The PDF flowchart mentions `1500-500Hz` for front alerts, whereas the firmware uses fixed `1200.0 Hz`.
- `pulseIn()` (`10 ms` timeout) and per-sensor `10 ms` / loop `30 ms` delays are blocking on the main loop.
- `esp_bt_gap_set_pin()` is called before `a2dp_source.start()`; verify compatibility with your target ESP32 core version.
