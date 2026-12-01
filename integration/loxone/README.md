# ESP_for_hOn_PCB — Loxone integration

Two ways, both work at the same time; **Modbus TCP is recommended** (one object per air conditioner, every write is
acknowledged, each value has its own polling cycle).

| | **Modbus TCP (recommended)** | HTTP |
|---|---|---|
| Loxone object | Modbus server (TCP) | Virtual HTTP input + virtual output |
| Template | `MB_ESP_for_hOn_PCB_AirConditioner.xml` (38 reads, 13 writes) | `VIH_ESP_for_hOn_PCB_AirConditioner.xml` (35 fields) |
| Security | `allowed_ips` list in the firmware | web password (HTTP basic) |
| Map | [`../../docs/registers.md`](../../docs/registers.md) | fields below |

The direction is always Loxone → ESP_for_hOn_PCB, so only Loxone needs to reach the ESP_for_hOn_PCB's network (TCP 502 and/or 80).

## Modbus TCP

1. In `firmware/esp_for_hon_pcb.yaml` set `modbus_client_1` to the Miniserver's IP (e.g. `192.168.1.10/32`).
2. Loxone Config → Network periphery → Modbus server → import `MB_ESP_for_hOn_PCB_AirConditioner.xml`; set the ESP_for_hOn_PCB's IP,
   port 502, one server per air conditioner.
   **Then apply the [required settings](#required-settings-modbus-tcp) below: the template does not set the server timeout
   or select a reading for use in the app.**
3. Check "Communication OK" (register 21) first. **When it is 0, ignore all other values:** registers 0 and 1 then read
   "off" even if the unit is running. Also monitor missing Modbus responses: if the board is offline, values may be stale.
4. **Several readings are unreliable on some units** (registers 10, 12–17, 22–26, 28, 29 and others): read
   [Known unreliable readings](../../docs/registers.md#known-unreliable-readings) first. Do not control heating with register 10.
   For alarms (register 33) require register 21 = 1, a value greater than 0 and not 65535.
5. Start with reads only and see "Unsolicited commands" in the [README](../../README.md) before enabling writes.

### Required settings (Modbus TCP)

With a 60 ms timeout and no readings in use, **"off" commands from Loxone had no effect on two air conditioners**: the
Loxone block showed "off" while the units kept heating. Set this for every air conditioner in Loxone Config:

1. **Modbus server → Timeout = 1000 ms.** Over Wi-Fi, two boards usually answered after about 114 ms (117 of 120 replies
   took longer than 60 ms). Wi-Fi power saving is the likely reason, but this is not confirmed. While a board does not
   answer, other Modbus operations may wait for up to 1 s.
2. **"AC - Communication OK" (register 21) → enable "Use in app"** (the label may differ by language) and keep the 20 s
   polling cycle. Loxone only polls readings that are in use, and the board closes the connection after 60 s without
   traffic. Loxone may then hold the board's only Modbus connection, so other Modbus clients can time out. Keep the
   remote control or the web UI as a backup.
3. **Every write command → repeat interval = 0.** Check it after import: in our project it was 3600 s even though the
   template has `RepeatRate="0"`. Repeated commands can overwrite changes made with the remote control. With 0, a lost
   command may not be sent again.
4. **Test it:** turn heating on, change nothing for 5 minutes, turn it off in Loxone and **check the air conditioner
   itself**. The state of the Loxone block does not prove that the unit is off. Register 21 = 1 does not prove it either:
   it only means that the board can communicate with the air conditioner.

**Test status:** after changes 1 and 2, one unit turned off both times: once after 5 min 13 s without changes and once
after 54 s. Other units have not been tested from Loxone with these settings. Both changes were made together, so we do
not know which one helped. The effect of polling on the connection is based on the Loxone documentation and indirect
observations. Modbus RTU was not tested.

## HTTP

**Read** — virtual HTTP input from `VIH_ESP_for_hOn_PCB_AirConditioner.xml`, URL
`http://admin:<web_password>@<board-ip>/text_sensor/Status`, polling 20 s. Example of the text:

```
esp_for_hon_pcb;onoff=1;mode=2;t_set=24.0;t_room=26.5;fan=2;action=2;t_outdoor=31.0;...;alarms=0;alarm=-1;ok=1
```

**The same readings are unreliable over HTTP** (`t_room`, `t_coil_in`, `action`, `comp_a` and others; see above).
**With `ok=0` ignore all other fields** (`onoff=0` and `mode=0` do not mean that the unit is off).
Fields without a value are skipped (Loxone keeps the last value). No field name with `=` is contained in another
one, so Loxone's substring matching (`field=\v`) is safe.

**Control** — virtual output, address `http://admin:<web_password>@<board-ip>`, commands with **HTTP method POST**:

| Command | Path |
|---|---|
| Mode off / cool / heat / auto / dry / fan | `/climate/AC/set?mode=off` (`cool`, `heat`, `heat_cool`, `dry`, `fan_only`) |
| Target temperature (analog) | `/climate/AC/set?target_temperature=<v>` |
| Fan speed | `/climate/AC/set?fan_mode=auto` (`low`, `medium`, `high`) |
| Swing | `/climate/AC/set?swing_mode=off` (`vertical`, `horizontal`, `both`) |
| Preset | `/climate/AC/set?preset=boost` (`sleep`, `away`, `none`) |
| Quiet mode / Display / Beeper / Health | `/switch/Quiet%20mode/turn_on` (`turn_off`), `/switch/Display/…`, `/switch/Beeper/…`, `/switch/Health%20mode/…` |
| Airflow position | `/select/Vertical%20airflow/set?option=Center` (`Health Up`, `Max Up`, `Up`, `Down`, `Max Down`, `Health Down`), `/select/Horizontal%20airflow/set?option=Center` (`Max Left`, `Left`, `Right`, `Max Right`) |
| Cleaning | `/button/Self%20cleaning/press`, `/button/Sterilization%2056%20C/press` |

Test from a computer:
```
curl -u admin:… http://<board-ip>/text_sensor/Status
curl -u admin:… -X POST 'http://<board-ip>/climate/AC/set?mode=cool&target_temperature=24'
```

## Modbus RTU (board v2.0)

**RS485 is not isolated and mains isolation is not verified: read the Safety section of the [README](../../README.md)
first.** Only when it is safe, connect J3 (A, B, GND) to the bus; Loxone reads it through a Modbus Extension or an RS485 ↔ TCP gateway with the
same template (RTU address default 69, 9600 8N1). Solder jumpers: **JP1** = 120 Ω termination (only if the board is
at an end of the bus), **JP2 + JP3** = fail-safe bias (both together, at exactly one place on the bus, only if
nothing else biases it). All open by default.
