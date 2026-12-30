# Aurora Power One monitor

ESP32-S3-RS485-CAN firmware + local web dashboard for an ABB / Power-One Aurora solar inverter.
The board polls the inverter over RS485 (Aurora protocol, 19200 8N1) and serves a read-only dashboard on your LAN.

## Wiring

- Board: Waveshare **ESP32-S3-RS485-CAN** (16 MB flash, RS485 TX = GPIO17, RX = GPIO18, direction = GPIO21; fixed in firmware).
- Connect the board's RS485 `A` / `B` terminals to the inverter's RS485 `A` / `B`. Enable the 120 Ω termination jumper if the board is the end of the bus.
- Power the board from the 7–36 V terminal or USB-C.
- Inverter RS485 settings: address `2` by default (set `INVERTER_ADDRESS` if yours differs), 19200 baud, 8N1.

## Setup

### Arduino IDE 2

1. Install the **esp32 by Espressif Systems** board package (Boards Manager; version 3.3.5 is tested).
2. Select the board **ESP32S3 Dev Module**, then set under **Tools**:
   - USB CDC On Boot: **Enabled**
   - Flash Size: **16MB (128Mb)**
   - Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)**
   - Flash Mode: **DIO 80MHz**
3. Open `powerone/powerone.ino`. The folder name must stay `powerone`.
4. Copy `powerone/config.h.example` to `powerone/config.h` and edit Wi-Fi, inverter address, energy goal and limits. `config.h` is gitignored.
5. Upload, then open the Serial Monitor at **115200** baud. It prints the IP and `http://powerone.local/`.

The inverter is read-only: the firmware never writes registers to it.

### PlatformIO (command line)

`platformio.ini` builds the same sketch folder (`src_dir = powerone`):

```sh
pio run -t upload
pio device monitor
```

`powerone/config.h` is gitignored. Open `http://powerone.local/` (mDNS) or the IP shown on serial.

## What it reads

| Every 2 s | Every 5 min (and at boot) |
|---|---|
| state (cmd 50), grid power / voltage / frequency, inverter temperature, DC string 1 & 2 voltage/current (cmd 59), today's energy (cmd 78/0) | week / month / year / lifetime energy (cmd 78), serial (63), P/N (52), firmware (72), model version (58) |

Command 86 ("last four alarms") is intentionally not polled: reading it empties the inverter's alarm queue.
Anything the inverter reports as "variable does not exist" (e.g. string 2 on single-string models) is shown as `—` / hidden.

## Dashboard

- **Header**: site name, device model + serial, freshness pill (`updated …`, `inverter offline`, `device unreachable`).
- **Problem strip**: only appears when something needs attention — no reply for 30 s, active alarm / fault state, temperature above 65 °C, grid voltage/frequency out of range while producing. Each problem names the check to make.
- **KPIs**: power now (with today's peak), energy today vs goal (value, progress bar, what is left), grid V + Hz + range state, inverter temperature + state.
- **Power chart**: Today (00–24 h) or rolling 24 h; gaps are left as gaps, hover/touch shows time + power. Blue line is production; the now-marker is dashed.
- **Status**: global/inverter/DC-DC states, alarm, RS485 frame counters. Calm `All clear` row when healthy.
- **Details**: DC strings (V/A), longer-period energy, device info + gateway uptime.
- Light/dark follows the OS (`prefers-color-scheme`). No external fonts, scripts or CDN: one embedded HTML page (~40 KB).

Two API endpoints back the page: `GET /api/state` and `GET /api/history` (`[[epoch, watts], …]`, one averaged sample per minute).

`GET /status` returns the same JSON as `/api/state`: all current readings, for scripts and home automation. Power history is only at `/api/history`.

## Development

```sh
make test     # host tests: Aurora CRC/frames/decoding, state names, history ring
make build    # pio run
make mock     # http://127.0.0.1:8080 with a fixed sunny fixture
python3 tools/mock_server.py --scenario fault|offline|empty|never --time 14:20
```

The dashboard is `powerone/web_page.h`: plain HTML inside a raw string, edited directly.
The mock server reads the HTML from that header and serves the same JSON schema as the firmware.

## Known limits

- History is kept in RAM: 24 h at one averaged sample per minute, lost on reboot. Needs NTP (Wi-Fi internet access to `pool.ntp.org` / `time.cloudflare.com`) to timestamp samples; without time sync the live KPIs still work but the chart has no history.
- One inverter per ESP32 (responses carry no address; the configured address is used for requests).
- If the inverter starts dropping replies, raise `POLL_INTERVAL_MS` (default 2000 ms, 10 fast registers per cycle).
- No authentication and no TLS — keep it on your LAN. There are no write endpoints.
- `SITE_NAME`, `ENERGY_GOAL_WH`, grid/frequency limits and `STALE_AFTER_S` are compile-time settings in `powerone/config.h`.
- The board's flash mode must be `DIO 80MHz` (instead of the ESP32-S3 default `QIO`), which avoids boot loops reported on this Waveshare board.

## License

MIT — see [LICENSE](LICENSE).
