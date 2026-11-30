# Licenses

Copyright (c) 2026 Jacek 'Sabr' Karolak

This project has three parts under three licenses (full texts in [`LICENSES/`](LICENSES/)):
The [`LICENSE`](LICENSE) file in the repository root contains the GPLv3 text (the firmware license).

| Part | Files | License |
|---|---|---|
| Hardware | `hardware/` (KiCad schematics and boards, Gerber, BOM, CPL, schematic PDF, previews) | **CERN-OHL-S-2.0** — CERN Open Hardware Licence Version 2, Strongly Reciprocal ([text](LICENSES/CERN-OHL-S-2.0.txt)) |
| Firmware | `firmware/` (ESPHome configuration, `modbus_tcp` component, `esp_for_hon_pcb_modbus.h`, tests) | **GPL-3.0-or-later** ([text](LICENSES/GPL-3.0-or-later.txt)) — the C++ code builds on the ESPHome runtime, which is GPLv3 |
| Documentation | `README.md`, `docs/`, `integration/` (incl. Loxone templates) | **CC BY-SA 4.0** ([text](LICENSES/CC-BY-SA-4.0.txt)) |

## Third-party work

| Work | Author | License | Used as |
|---|---|---|---|
| [ESPHome](https://esphome.io) — incl. the `haier` climate component | ESPHome contributors; `haier` component by **Pavlo Dudnytskyi** ([@paveldn](https://github.com/paveldn)) | MIT (Python) / GPLv3 (C++) | build dependency (not included) |
| [HaierProtocol](https://github.com/paveldn/HaierProtocol) — Haier hOn / smartAir2 protocol library and hOn simulator | **Pavlo Dudnytskyi** | MIT ([text](LICENSES/MIT-HaierProtocol.txt)) | library pulled by ESPHome; `tools/hon_simulator/hon_simulator.exe` is an unmodified build of its simulator |
| KiCad libraries (symbols, footprints) | KiCad library team | CC BY-SA 4.0 with an exception for designs | footprints/symbols embedded in the KiCad files |

The hOn protocol support — the hardest part of talking to a Haier air conditioner — is entirely the work of
Pavlo Dudnytskyi. ESP_for_hOn_PCB adds the hardware and the Modbus TCP/RTU interface on top of it.

"Haier" and "hOn" are trademarks of their owners. This project is not affiliated with or endorsed by Haier.
