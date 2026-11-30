# hOn air-conditioner simulator (Windows)

`hon_simulator.exe` — the hOn simulator from [paveldn/HaierProtocol](https://github.com/paveldn/HaierProtocol)
by **Pavlo Dudnytskyi** (MIT license, see `LICENSE-HaierProtocol.txt`), built **unmodified** for Windows
(MinGW-w64, static, commit `d3334a1`). It plays the air conditioner, so ESP_for_hOn_PCB can be tested on a desk.

- SHA-256: `998f15ef1523fad3c67384bdcb592191de43498f1759c5b69752cd5ddc11bd64`
- Run: `hon_simulator.exe COM5` (the USB-UART adapter's port), 9600 8N1. The file is unsigned — Windows
  SmartScreen may warn ("More info" → "Run anyway"). You can also build it yourself from `tools/hon_simulator`
  in the HaierProtocol repository (CMake).

## Wiring (crossed — the simulator is the "air conditioner")

You need a USB-UART adapter **with 5 V logic** (e.g. FT232RL or CH340G set to 5 V) and a JST GH 1.25 mm 4-pin lead.

| ESP_for_hOn_PCB J1 | Wire | USB-UART adapter | Notes |
|---|---|---|---|
| 1 (5 V) | red | **5V / VCC** | powers the 5 V side of the level shifters — **required** |
| 2 (GND) | black | **GND** | |
| 3 (module RX) | green | **TX** | data "from the air conditioner" to the ESP32 |
| 4 (module TX) | white | **RX** | data from the ESP32 "to the air conditioner" |

**Bench use only, with the board disconnected from the air conditioner.** Only then may USB-C be connected at the same
time (logs); diodes D1/D2 separate only +5 V, the ground is common. Unplug USB-C and the adapter before installation.
Before starting: J1 pins 3
and 4 should idle at ~5 V, ESP32 GPIO6/GPIO7 at ~3.3 V.

Then flash ESP_for_hOn_PCB (`esphome run esp_for_hon_pcb.yaml` over USB-C), start the simulator and watch the ESPHome log:
"Communication OK" (register 21) should become 1 and the climate entity should follow the simulator.

`test-smoke-client.cpp` — the minimal client used to check the Linux build of the simulator.
