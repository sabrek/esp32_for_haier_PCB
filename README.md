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

## Safety: mains isolation is NOT verified

**Nobody has verified that the air conditioner's 5 V supply is isolated from mains, and these boards provide no
isolation.** The air conditioner (J1), USB-C and RS485 (J3, v2.0) share **one common ground**. Diodes D1/D2 only
separate the +5 V supplies; they do **not** isolate anything. Until a qualified person confirms mains isolation for
your exact model, treat a board connected to the air conditioner as **live**:

- **Never connect USB or RS485 to a board that is connected to the air conditioner**, and never touch it while powered.
  Otherwise there is a risk of electric shock, fire and damage to your computer or to everything on the bus.
- Disconnect mains power (circuit breaker, not the remote) before plugging or unplugging J1. Use an insulating enclosure.
- Flash over USB-C **on the bench, disconnected from the air conditioner**. After installation use Wi-Fi for updates and logs.
- If isolation cannot be confirmed, RS485 needs an external isolator rated for mains isolation. Modbus TCP needs no extra wires.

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
- Power from the air conditioner (500 mA PTC fuse) **or** USB-C; Schottky diodes separate only +5 V.
  **The ground is common: never connect USB-C while the board is connected to the air conditioner** (see Safety).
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
**RS485 is not isolated** — read the Safety section before connecting J3.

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
3. First flash over USB-C, **with the board disconnected from the air conditioner**: `esphome -s name ac-living-room -s friendly "AC living room" run esp_for_hon_pcb-v2.yaml`
   (or `esp_for_hon_pcb.yaml` for v1.0). Later updates over Wi-Fi.
4. Open `http://<board address>/` (user `admin`, `web_password`).
   Without the air conditioner "Communication OK" is 0 (use the simulator to test).
5. Unplug USB, disconnect mains power, connect J1, close the enclosure and restore power. If "Communication OK" stays 0,
   disconnect mains and check the cable and pinout; if they are correct, swap `tx_pin`/`rx_pin` and update over Wi-Fi.

Exposed hOn functions: on/off, mode, target temperature, fan speed, swing, preset (Turbo / Sleep / Away), quiet mode,
display, beeper, Health, vertical and horizontal louvre position, self cleaning and 56 °C sterilization, outdoor-unit
diagnostics (temperatures, expansion valve, fans, four-way valve, heater), alarms. Not every model supports everything.

> **Some readings are wrong or misleading on some units** (for example room temperature while heating, compressor current
> and action). Read [Known unreliable readings](docs/registers.md#known-unreliable-readings) before using them in automation.

### Versions

| Tag | Firmware | Changes |
|---|---|---|
| `v1.0.2` / `v2.0.2` | 1.0.2 / 2.0.2 | **Register 35: ESP32 temperature** (×0.1 °C), Loxone Modbus template 1.3 (adds register 35) |
| `v1.0.1` / `v2.0.1` (board v1.0 / v2.0) | `project.version` 1.0.1 / 2.0.1 | **No value instead of wrong readings** (registers 12–17, 22–29, 32, 33; register 26 now in %; new "Diagnostic data OK" in the web UI, see [registers](docs/registers.md)), **ESP32 temperature sensor**, Loxone Modbus template 1.2 (temperatures 22–25 divided by 10, without registers 13, 15–17, 28) |
| — | 1.0 / 2.0 | first release |

**Please update to 1.0.2 / 2.0.2.** Control and the register encoding did not change, so existing Loxone templates keep
working; with template 1.3 you get the correct scaling of registers 22–25 and register 35. Update over Wi-Fi (OTA) with the same
`secrets.yaml` as before. Tested on five U-AC / U-ACG units (board v1.0): all came back after about 8 s with the same settings.

### Board temperature (ESP32 sensor)

The board reports **"ESP32 temperature"** (web UI, REST `/sensor/ESP32 temperature` and, from 1.0.2, Modbus register 35), the die temperature of the
ESP32-C3 read every 60 s. Keep it enabled and check it after installation: the indoor unit's control box can get hot
(heat exchanger at 40–50 °C while heating) and the LDO's safe margin depends on that. The die runs a few °C above the
air around the board (self-heating, Wi-Fi), so treat it as an upper estimate of the box temperature. Measured on five
installed boards with the units off: 40–44 °C.

### Unsolicited commands

From the ESPHome 2026.11.0 `haier` source code, **not tested on a real unit**. The board can send commands without
being asked to:

- **Settings packet:** when it sees the unit go from off to on (including after a board restart or protocol reset) and
  the display state differs from the remembered one, it sends a settings packet. The packet is based on the last status,
  with display, Health and quiet mode taken from the board's memory, so it can overwrite a change made another way.
- **Power off after cleaning:** when self cleaning or sterilization ends, it turns the air conditioner **off**, no matter
  who started the cleaning.

For a first read-only test add `control_method: MONITOR_ONLY` under `climate:` (below `protocol: hOn`). It blocks settings
packets and starting a cleaning cycle, but **not the power-off after cleaning**, so do not start cleaning by any means.
Modbus writes may still be acknowledged without being executed: do not send writes in this mode. With a second controller
on the same unit, not sending writes does not guarantee that the board stays silent.

### Loss of communication

- Register 21 ("Communication OK", `ok` over HTTP) becomes 0 about **60 s** after the last valid status. Until then
  readings may be stale.
- **After that, registers 0 and 1 read 0 ("off") even if the air conditioner is running.** When register 21 = 0, ignore
  all air-conditioner data and do not act on it.
- If the board itself does not respond (power, Wi-Fi), register 21 cannot change: detect missing responses separately.
- `api: reboot_timeout: 0s` disables the default reboot after 15 minutes without an API client (Modbus and HTTP clients
  do not count). **Earlier versions of this firmware lack this setting: please update.** The separate Wi-Fi timeout
  remains: the board reboots after 15 minutes without a Wi-Fi connection.

### Modbus

- **TCP:** port 502, unit ID 1, functions 03/04/06/16, `allowed_ips`, one client at a time.
  **Loxone:** set the Modbus server [timeout to 1000 ms](integration/loxone/README.md#required-settings-modbus-tcp).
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
