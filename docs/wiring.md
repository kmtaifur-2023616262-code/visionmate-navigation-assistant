# Wiring Guide

Prototype power path in the blueprint uses lithium batteries regulated through a 7805 5V stage; verify 3.3V/5V rail limits on your actual ESP32 board before powering HC-SR04 modules[cite: 13].

## Ultrasonic Pinout

| Zone / Sensor | TRIG Pin | ECHO Pin | Notes |
| :--- | :--- | :--- | :--- |
| `L2` (Left outer) | `GPIO 2` | `GPIO 4` | `leftDist = distance[0]` |
| `L1` (Front-left) | `GPIO 16` | `GPIO 17` | Paired into `frontDist = min(d[1], d[2])` |
| `R1` (Front-right) | `GPIO 14` | `GPIO 25` | Paired into `frontDist = min(d[1], d[2])` |
| `R2` (Right outer) | `GPIO 26` | `GPIO 27` | `rightDist = distance[3]` |

## Audio Output
- **Bluetooth A2DP Source:** Streams `44100 Hz` stereo tones to target device `"M90 pro"`[cite: 14].
