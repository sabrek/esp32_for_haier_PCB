# ESP_for_hOn_PCB — Modbus registers

The same register map is served over **Modbus TCP** (Wi-Fi, v1.0 and v2.0) and **Modbus RTU** (RS485, v2.0 only).
Source of truth: [`firmware/esp_for_hon_pcb-registers.yaml`](../firmware/esp_for_hon_pcb-registers.yaml) (read/write lambdas).

## Common rules

| | |
|---|---|
| Modbus TCP | port **502**, unit ID **1** (also answers 0 and 255); only clients listed in `allowed_ips` (substitutions `modbus_client_1/2` in `esp_for_hon_pcb.yaml`); one client at a time, disconnected after 60 s idle. Use a client timeout of about 1000 ms, not 60 ms (Wi-Fi replies often take over 100 ms); for Loxone see the [required settings](../integration/loxone/README.md#required-settings-modbus-tcp) |
| Modbus RTU (v2.0) | connector J3 (A, B, GND), **not isolated — see Safety in the [README](../README.md)**, default address **69**, **9600 8N1**; address and baud rate in registers 30/31 or in the web UI |
| Registers | holding, 16 bit; read with **03** (or 04), write with **06** (or 16) |
| Addressing | address = register number counted from 0 (no −40001 offset) |
| Types | **U16** 0…65535, **S16** −32768…32767 |
| No value | **0x8000** for S16, **0xFFFF** for U16 — the model does not report it, or no communication with the air conditioner |
| Errors | value out of range → exception **03**; write to a read-only or missing register → exception **02** |
| Free addresses | 35–39 and 43+ — reading a block across them gives exception 02, so read registers one by one |
| Model support | not every Haier model supports everything (Away, Health, some outdoor sensors) — then a write changes nothing and a read returns "no value" or a constant |

## Known unreliable readings

Some values decoded by ESPHome's `haier` component (2026.11.0) are **wrong or misleading** for air conditioners that
identify as `U-AC` or `U-ACG` (protocol `E++2.18`). The notes below come from **heating at about −5 °C outdoors**; other
models and modes may behave differently. Check each value on your unit before using it in automation.

| Register | `U-AC` | `U-ACG` | Recommendation |
|---|---|---|---|
| **10** room temperature | drops by about 4–4.5 °C when heating starts and does not recover immediately after turning off | same | **do not control heating with it**; use a separate room sensor |
| **11** outdoor temperature | plausible | plausible, but fluctuates right after start | approximate only |
| **12** indoor coil | multi-split: also about 44 °C in units that are off | always −20 °C (raw zero) | does not show which indoor unit is heating |
| **13** action | always 0 | always 0 | **do not use**: the component never sets it |
| **14**, **18** compressor | multi-split: shared, also shown by units that are off | 14 always 0, 18 toggles | not a per-room value; do not use 14 on `U-ACG` |
| **15** compressor current | always 51.1 A | about 1709.5 A | **do not use**: wrong even when the unit is off |
| **16**, **17** humidity, power | always 0 | always 0 | do not use if always 0 |
| **22–24** outdoor unit temperatures | multi-split: shared | always −64 °C (raw zero) | do not use on `U-ACG`; meaning on `U-AC` not confirmed |
| **25** "air out" | up to 74 °C when heating | always −64 °C | **probably not air temperature** (perhaps hot refrigerant); do not calculate heat from it |
| **26** expansion valve | always 0 | always 0 | do not use if always 0 |
| **28** outdoor fan | no value (65535) | always 0 | do not use |
| **29** four-way valve | no value (65535) | 0 → 1 after a few minutes of heating | not confirmed |
| **33** active alarms | 65535 before the first connection to the unit | not checked | 65535 means no data, **not alarms** |

**Raw zeros** can look like real temperatures: −64 °C (registers 22–25) and −20 °C (register 12).

**Multi-split systems:** indoor units can report data of the **shared outdoor unit** even when they are off. Do not run one
indoor unit in heating and another in cooling at the same time unless your system supports it.

## Map

| Address | Name | Access | Type | Values |
|---|---|---|---|---|
| 0 | On/off | R/W | U16 | 0 off, 1 on (on = last used mode) |
| 1 | Mode | R/W | U16 | 0 off, 1 auto, 2 cool, 3 heat, 4 fan only, 5 dry |
| 2 | Target temperature | R/W | U16 | ×0.1 °C, 160–300 |
| 3 | Fan speed | R/W | U16 | 2 auto, 3 low, 4 medium, 5 high |
| 4 | Swing | R/W | U16 | 0 off, 1 vertical, 2 horizontal, 3 both |
| 5 | Preset | R/W | U16 | 0 none, 1 Turbo, 2 Sleep, 3 Away (~10 °C when heating; not all models) |
| 6 | Quiet mode | R/W | U16 | 0/1 |
| 7 | Display | R/W | U16 | 0 off, 1 on |
| 8 | Beeper | R/W | U16 | 0 silent, 1 beeps |
| 9 | Health mode | R/W | U16 | 0/1 (ionizer, if the model has it) |
| 10 | Room temperature | R | S16 | ×0.1 °C; do not use to control heating (see docs/registers.md) |
| 11 | Outdoor temperature | R | S16 | ×0.1 °C |
| 12 | Indoor coil temperature | R | S16 | ×0.1 °C; may be shared or a raw zero (-20 °C) |
| 13 | Action | R | U16 | always 0, do not use (not set by the haier component) |
| 14 | Compressor frequency | R | U16 | Hz; shared on multi-split, always 0 on U-ACG |
| 15 | Compressor current | R | U16 | ×0.1 A; wrong on U-AC and U-ACG, do not use |
| 16 | Humidity | R | U16 | % (if the model reports it; may always be 0) |
| 17 | Power | R | U16 | W (if the model reports it; may always be 0) |
| 18 | Compressor running | R | U16 | 0/1 |
| 19 | Defrost | R | U16 | 0/1 |
| 20 | Wi-Fi signal | R | S16 | dBm |
| 21 | Communication OK | R | U16 | 1 = air conditioner answers |
| 22 | Outdoor coil temperature | R | S16 | ×0.1 °C |
| 23 | Defrost temperature | R | S16 | ×0.1 °C (outdoor unit defrost sensor) |
| 24 | Outdoor unit air in | R | S16 | ×0.1 °C |
| 25 | Outdoor unit air out | R | S16 | ×0.1 °C; probably not air temperature |
| 26 | Expansion valve opening | R | U16 | valve steps |
| 27 | Indoor fan running | R | U16 | 0/1 |
| 28 | Outdoor fan running | R | U16 | 0/1 |
| 29 | Four-way valve | R | U16 | 0/1 (cooling ↔ heating) |
| 30 | RTU address | R/W | U16 | 1–247, default 69 (v2.0 only) |
| 31 | RTU baud rate | R/W | U16 | 0 = 9600, 1 = 19200, 2 = 38400 (v2.0 only, after restart) |
| 32 | Electric heater | R | U16 | 0/1 |
| 33 | Active alarms | R | U16 | number of active alarms; 65535 = no data |
| 34 | Alarm code | R | S16 | last active alarm code, -1 = none |
| 40 | Vertical airflow | R/W | U16 | 0 auto (swing), 1 health up, 2 max up, 3 up, 4 center, 5 down, 6 max down, 7 health down |
| 41 | Horizontal airflow | R/W | U16 | 0 auto (swing), 1 max left, 2 left, 3 center, 4 right, 5 max right |
| 42 | Cleaning | R/W | U16 | read: 0 none, 1 self cleaning, 2 sterilization; write: 1 = start self cleaning, 2 = start sterilization 56 °C |

## Details

**0 On/off** — writing 1 turns the unit on in the **last used mode** (remembered across restarts, default cool);
writing 0 turns it off. Use register 1 to choose the mode. Registers 0 and 1 are valid **only while register 21 = 1**.

**1 Mode** — writing a mode other than 0 also turns the unit on. "Auto" is the air conditioner's own heat/cool mode.

**2 Target temperature** — ×0.1 °C, 16.0–30.0 °C, step 1 °C (intermediate values are rounded by the unit).

**3 Fan speed** — values 0 and 1 are not used by hOn. Quiet mode is separate (register 6).

**4 Swing** — switches louvre **movement** on/off. A fixed louvre position is set with registers 40/41.

**5 Preset** — Turbo (maximum power for a while), Sleep (night mode), Away (keeps ~10 °C when heating; only some
models). Works only when the unit is on; some presets are accepted only in some modes.

**6–9 Quiet mode, Display, Beeper, Health** — 0/1. Display = digits/LEDs on the indoor unit. Beeper = beep on each
command (worth turning off for automation at night; remembered by ESP_for_hOn_PCB). Health = ionizer, only on some models.

**10–12 Temperatures** — room, outdoor and indoor coil, as reported by the unit. **Do not control heating with register 10,
and do not use register 12 to tell which indoor unit is heating** (see "Known unreliable readings").

**13 Action** — **always 0, do not use**: the `haier` component (ESPHome 2026.11.0) never sets the climate action.

**14–19 Compressor, humidity, power, defrost** — as reported by the unit (not a meter). **Current is wrong on `U-AC` and
`U-ACG`**; humidity and power may always be 0. On multi-split systems the compressor is shared. Defrost = 1 while the outdoor unit defrosts
(winter, heating; the indoor unit stops blowing for a few minutes).

**20 Wi-Fi signal** — dBm; above −67 good, below −80 poor.

**21 Communication OK** — **check this first.** 0 = no data from the air conditioner (cable, swapped RX/TX,
unit without power). It becomes 0 about 60 s after the last valid status; until then readings may be stale.
**When it is 0, ignore all air-conditioner data:** registers 0 and 1 then read 0 ("off") **even if the unit is running**,
temperatures 2 and 10 read "no value", and some states may be stale. If the board itself does not respond, this register
cannot change: detect missing responses separately.

**22–29 Outdoor unit diagnostics** — names come from the `haier` component and **may not match what the unit sends** (see
"Known unreliable readings"): outdoor coil, defrost sensor, air in/out of the outdoor unit (×0.1 °C),
electronic expansion valve opening (steps, relative), indoor/outdoor fan running, four-way valve (which value means
which direction depends on the model).

**30 RTU address** (v2.0) — 1–247, default 69. Applied within 1 s; the response to the write itself still comes
from the old address. Every ESP_for_hOn_PCB on one bus needs a different address. On v1.0: read 0xFFFF, write → exception 03.

**31 RTU baud rate** (v2.0) — 0 = 9600, 1 = 19200, 2 = 38400, always 8N1. **Applied after restart** (Restart
button in the web UI or power cycle). Registers 30/31 are also editable in the web UI ("RTU address", "RTU baud rate").

**32 Electric heater** — 0/1, only models with an auxiliary heater.

**33 Active alarms** — number of errors reported by the unit right now. **65535 = no data.** Treat it as an alarm only when
register 21 = 1 **and** the value is greater than 0 **and** not 65535.

**34 Alarm code** — code of the last reported active alarm (hOn numbering from 0), **−1 = none**. The text
description is shown in the web UI ("Alarm") and in the ESPHome log. With several alarms it shows the last one;
when that one clears it returns to −1 even if others are still active (see register 33). After a restart −1 until
the next report.

**40 Vertical airflow** — writing 1–7 sets a fixed position (and stops vertical swing); writing 0 starts vertical
swing without touching horizontal swing. 0xFFFF = position not reported yet.

**41 Horizontal airflow** — as register 40, positions 1–5; only models with movable horizontal louvres.

**42 Cleaning** — a command, not a setting: send it **once** (pulse). Self cleaning freezes and thaws the indoor
coil; sterilization heats it to ~56 °C. Reads back 0 when the cycle ends. Writing 0 is rejected (exception 03) —
to stop a cycle turn the unit off (register 0 = 0). **When cleaning ends, the board turns the air conditioner off**, no
matter who started it, even with `MONITOR_ONLY` (from the ESPHome 2026.11.0 source).

## Loxone (template `integration/loxone/MB_ESP_for_hOn_PCB_AirConditioner.xml`)

Read with command 3; data type "16-bit signed" for S16 registers (10–12, 20, 22–25, 34), unsigned for the rest;
registers marked ×0.1 are divided by 10 in the template. Write with command 6 (registers 0–9 and 40–42; target
temperature is sent ×10). Polling: ~10–20 s for mode/temperatures/communication, 60 s or more for diagnostics.
