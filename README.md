# powerone-wifi

ESP32-S3 firmware + local web dashboard for an ABB / Power-One Aurora solar inverter. Board polls the inverter over RS485 (Aurora protocol, 19200 8N1). Dashboard served on your LAN. No cloud. No accounts. The inverter is read-only: firmware never writes registers to it.

## Dashboard

Light theme, dark theme (follows OS `prefers-color-scheme`):

![Dashboard, light](docs/screenshots/sunny-light.png)
![Dashboard, dark](docs/screenshots/sunny-dark.png)

Problem strip appears only when something needs attention: no inverter reply for 30 s (`STALE_AFTER_S`, counted after the first reply; before any reply it says so directly), active alarm or fault state, temperature over `TEMP_MAX_C` (default 65 °C), grid voltage or frequency out of range while producing, or the dashboard cannot reach the device at all. Each problem names the check to make:

![Fault state](docs/screenshots/fault.png)

Run `make mock` to see these yourself, no hardware needed (see [Development](#development)).

## Wiring

- Board: Waveshare **ESP32-S3-RS485-CAN**, 16 MB flash. RS485 TX = GPIO17, RX = GPIO18, direction = GPIO21. Defaults in `powerone/config.h`.
- Board RS485 `A`/`B` terminals to inverter RS485 `A`/`B`. Enable the 120 Ω termination jumper if the board sits at the end of the bus.
- Power from the 7–36 V terminal or USB-C.
- Inverter RS485 settings: address `2` by default (change `INVERTER_ADDRESS` if yours differs), 19200 baud, 8N1.

## Setup

### Arduino IDE 2

1. Install the **esp32 by Espressif Systems** board package (Boards Manager; version 3.3.5 tested).
2. Select board **ESP32S3 Dev Module**. Set under **Tools**:
   - USB CDC On Boot: **Enabled**
   - Flash Size: **16MB (128Mb)**
   - Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)**
   - Flash Mode: **DIO 80MHz**
3. Open `powerone/powerone.ino`. Folder name must stay `powerone`.
4. Copy `powerone/config.h.example` to `powerone/config.h`. Edit Wi-Fi, hostname, inverter address and baud, RS485 pins, energy goal, alert limits. Comments in the example file explain every option. `config.h` is gitignored — it holds your Wi-Fi password.
5. Upload. Open Serial Monitor at **115200** baud. It prints the IP and `http://powerone.local/`.

### PlatformIO

`platformio.ini` builds the same sketch folder (`src_dir = powerone`):

```sh
pio run -t upload
pio device monitor
```

`powerone/config.h` is gitignored. Open `http://powerone.local/` (mDNS) or the IP printed on serial.

## What it reads

| Every 2 s | Every 5 min (and at boot) |
|---|---|
| state (cmd 50), grid power / voltage / frequency, inverter temperature, DC string 1 & 2 voltage/current (cmd 59), today's energy (cmd 78/0) | week / month / year / lifetime energy (cmd 78), serial (63), P/N (52), firmware (72), model version (58) |

Command 86 ("last four alarms") is deliberately not polled. Reading it empties the inverter alarm queue. Variables the inverter reports as nonexistent (e.g. string 2 on single-string models) show as `—` or are hidden.

## Dashboard details

- **Header**: site name, device model + serial, freshness pill (`updated …`, `inverter offline`, `device unreachable`).
- **Problem strip**: see above.
- **KPIs**: power now (with today's peak), energy today vs goal (value, progress bar, what is left; bar hidden when `ENERGY_GOAL_WH` is 0), grid V + Hz + range state, inverter temperature + state.
- **Power chart**: Today (00–24 h) or rolling 24 h. Gaps over 2.5 min stay gaps. Hover/touch shows time + power. Blue line is production; now-marker is dashed (Today view only).
- **Status**: global/inverter/DC-DC states, alarm, RS485 frame counters. Calm `All clear` row when healthy.
- **Details**: DC strings (V/A), longer-period energy, device info + gateway uptime.
- No external fonts, scripts or CDN. One embedded HTML page (~40 KB).

### API

- `GET /api/state` — all current readings, JSON.
- `GET /api/history` — power samples: `{"interval":60,"points":[[epoch, watts], …]}`, one averaged sample per minute.
- `GET /status` — alias of `/api/state`, for scripts and home automation.

Power history exists only at `/api/history`.

## Development

```sh
make test     # host tests: Aurora CRC/frames/decoding, state names, history ring
make build    # pio run
make upload   # pio run -t upload
make mock     # http://127.0.0.1:8080 with a fixed sunny fixture
python3 tools/mock_server.py --scenario fault|offline|empty|never --time 14:20
```

The dashboard is `powerone/web_page.h`: plain HTML inside a raw string, edited directly. Mock server reads the HTML from that header and serves the same JSON schema as the firmware.

## Known limits

- History lives in RAM: 24 h at one averaged sample per minute, lost on reboot. Needs NTP (internet access to `pool.ntp.org` / `time.cloudflare.com`) to timestamp samples. Without time sync the live KPIs still work; the chart has no history.
- One inverter per ESP32. Responses carry no address; the configured address is used for requests.
- If the inverter starts dropping replies, raise `POLL_INTERVAL_MS` (default 2000 ms, 10 fast registers per cycle).
- No authentication, no TLS. Keep it on your LAN. There are no write endpoints.
- `SITE_NAME`, `ENERGY_GOAL_WH`, grid/frequency limits and `STALE_AFTER_S` are compile-time settings in `powerone/config.h`.
- Flash mode must be `DIO 80MHz`, not the ESP32-S3 default `QIO`. Avoids boot loops reported on this Waveshare board.

## License

MIT — see [LICENSE](LICENSE).
