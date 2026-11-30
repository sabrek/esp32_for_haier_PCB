# ESP_for_hOn_PCB — esp for haier replacement

Open-hardware **ESP32-C3 board that replaces the Wi-Fi module of Haier air conditioners using the hOn app**, running
[ESPHome](https://esphome.io). Local control without the Haier cloud: web UI / REST, **Modbus TCP** over Wi-Fi and —
on board v2.0 — **Modbus RTU over RS485**. Ready-made templates for Loxone.

The air-conditioner protocol is handled by ESPHome's `haier` component and the
[HaierProtocol](https://github.com/paveldn/HaierProtocol) library, both written by **Pavlo Dudnytskyi
([@paveldn](https://github.com/paveldn))** — thank you! ESP_for_hOn_PCB adds the hardware and the Modbus interface.

| Top (v2.0) | Bottom (v2.0) |
|---|---|
| ![top](hardware/ESP_for_hOn_PCB-v2.0/ESP_for_hOn_PCB-v2.0-top.png) | ![bottom](hardware/ESP_for_hOn_PCB-v2.0/ESP_for_hOn_PCB-v2.0-bottom.png) |

> **Status (November 2026):** v1.0 boards are manufactured but **not yet tested on a real air conditioner**;
> v2.0 is designed (ERC/DRC clean, JLCPCB assembly preview checked) but not manufactured yet. The firmware compiles
> for both; the Modbus TCP server was tested on a Linux build of ESPHome. Use at your own risk and report results.

## Boards

| | **ESP_for_hOn_PCB v1.0** | **ESP_for_hOn_PCB v2.0** |
|---|---|---|
| Size | 30 × 48 mm, 2 layers, all parts on top | 30 × 60 mm, 2 layers, all parts on top |
| Interfaces | Wi-Fi: web UI/REST, Modbus TCP, ESPHome API | v1.0 + **RS485 / Modbus RTU** (SP3485, SM712 TVS, screw terminal J3) |
| 3.3 V regulator | AP2112K (SOT-23-5) | AP7361C (SOT-223, cooler) |
| Files | [`hardware/ESP_for_hOn_PCB-v1.0/`](hardware/ESP_for_hOn_PCB-v1.0/) | [`hardware/ESP_for_hOn_PCB-v2.0/`](hardware/ESP_for_hOn_PCB-v2.0/) |
| Firmware | [`firmware/esp_for_hon_pcb.yaml`](firmware/esp_for_hon_pcb.yaml) | [`firmware/esp_for_hon_pcb-v2.yaml`](firmware/esp_for_hon_pcb-v2.yaml) |

Common to both:
- **ESP32-C3-WROOM-02-N4** module, antenna at the board edge with no copper underneath.
- **J1: JST GH 1.25 mm, 4 pins** (SM04B-GHS-TB) — the same lead as the original Haier Wi-Fi module:

  | Pin | Wire | Signal |
  |---|---|---|
  | 1 | red | 5 V from the air conditioner |
  | 2 | black | GND |
  | 3 | green | module RX (data from the air conditioner) |
  | 4 | white | module TX (data to the air conditioner) |

- The air conditioner's UART is **5 V, 9600 baud** → two BSS138 bidirectional level shifters to GPIO6 (TX) / GPIO7 (RX).
- Power from the air conditioner (500 mA PTC fuse) **or** USB-C; Schottky diodes allow both at once.
- **USB-C** (native USB of the ESP32-C3) for the first flash and logs; later updates over Wi-Fi. BOOT button, status LED (GPIO3).

Each board folder contains KiCad 9 sources, schematic PDF, previews and **`production/`** files for JLCPCB
(Gerber zip, BOM and CPL with LCSC part numbers; rotations already corrected for JLC's models).

### Board v2.0 — RS485

| Part | Purpose |
|---|---|
| U4 SP3485 (3.3 V) | RS485 transceiver on UART0: GPIO21 TX, GPIO20 RX, GPIO10 = DE/~RE |
| D4 SM712 | surge protection of A/B |
| JP1 (solder jumper) | 120 Ω termination — close only if the board is at an end of the bus |
| JP2 + JP3 (solder jumpers) | fail-safe bias 390 Ω — close **both**, at exactly one place on the bus, only if nothing else biases it |
| **J3 — order separately** | screw terminal 3.5 mm, 3 pins (A, B, GND), e.g. KF350-3.5-3P — **not assembled by JLCPCB** (DNP), solder it yourself |

All jumpers are open by default (a node in the middle of the bus). Modbus TCP works without J3 and without jumpers.

## Firmware

```
firmware/
  esp_for_hon_pcb.yaml              v1.0 (also the base of v2.0)
  esp_for_hon_pcb-v2.yaml           v2.0 = esp_for_hon_pcb.yaml + Modbus RTU
  esp_for_hon_pcb-registers.yaml    register map shared by Modbus TCP and RTU
  esp_for_hon_pcb_modbus.h          conversions (presets, louvre positions, no-value codes)
  components/modbus_tcp/  Modbus TCP server component for ESPHome (+ tests)
  secrets.yaml.example
```

1. Copy `secrets.yaml.example` to `secrets.yaml` and fill it in.
2. In `esp_for_hon_pcb.yaml` set `modbus_client_1/2` to the IP addresses allowed to use Modbus TCP.
3. First flash over USB-C: `esphome -s name ac-living-room -s friendly "AC living room" run esp_for_hon_pcb-v2.yaml`
   (or `esp_for_hon_pcb.yaml` for v1.0). Later updates over Wi-Fi.
4. Open `http://<board address>/` (user `admin`, `web_password`). If "Communication OK" stays 0, swap `tx_pin`/`rx_pin`.

Exposed hOn functions: on/off, mode, target temperature, fan speed, swing, preset (Turbo / Sleep / Away), quiet mode,
display, beeper, Health, vertical and horizontal louvre position, self cleaning and 56 °C sterilization, outdoor-unit
diagnostics (temperatures, expansion valve, fans, four-way valve, heater), alarms. Not every model supports everything.

### Modbus

- **TCP:** port 502, unit ID 1, functions 03/04/06/16, `allowed_ips`, one client at a time.
- **RTU (v2.0):** default address **69**, 9600 8N1; address/baud rate in registers 30/31 or in the web UI fields
  "RTU address" / "RTU baud rate" (baud rate after restart).
- Register map and behaviour: **[`docs/registers.md`](docs/registers.md)**.

The `modbus_tcp` component is generic (registers defined by YAML lambdas) and can be reused in other ESPHome
projects. Its tests run ESPHome as a Linux program: see `firmware/components/modbus_tcp/test/`.

## Integration

- **Loxone:** templates and guide in [`integration/loxone/`](integration/loxone/) — Modbus TCP (recommended) or HTTP.
- Anything else that speaks Modbus TCP/RTU or HTTP; the ESPHome API also works with Home Assistant.

## Testing without an air conditioner

[`tools/hon_simulator/`](tools/hon_simulator/) — Pavlo Dudnytskyi's hOn simulator built for Windows, with wiring for
a 5 V USB-UART adapter.

## Licenses

Hardware **CERN-OHL-S-2.0**, firmware **GPL-3.0-or-later**, documentation **CC BY-SA 4.0** — see
[`LICENSE.md`](LICENSE.md). Copyright (c) 2026 Jacek 'Sabr' Karolak. Third-party work (ESPHome, HaierProtocol by Pavlo Dudnytskyi)
under their own licenses. Haier and hOn are trademarks of their owners; this project is not affiliated with Haier.
