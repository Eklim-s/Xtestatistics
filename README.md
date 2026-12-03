# Xtestatistics — Reading Statistics for CrossPoint Reader

A fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) that adds persistent reading statistics with streak tracking and a calendar heatmap. Works on **XTEINK X3 / X4** and other CrossPoint-compatible devices.

## What it does

- **On-device Statistics screen** — a new "Statistics" item in the home menu shows current streak, today's minutes, total, average, last 7 days bars, and a monthly calendar.
- **Automatic session tracking** — every reading session is saved to the SD card (`/ReadingStats/sessions.jsonl`) with start/end time, duration, book path, and progress. No manual input needed.
- **Web plugin** — an SD-card plugin provides a detailed web dashboard (open in a browser while the device is in File Transfer mode). Full calendar heatmap, streak/record, per-book breakdown, and 7-day bar chart.

## Project layout

Most of the tree is CrossPoint Reader as-is. The fork's own code lives in a few
clear places, so upstream updates stay easy to apply:

| Path | What it is | Owner |
| --- | --- | --- |
| `src/reading_stats/` | Session log, summary, crash recovery (storage logic) | fork |
| `src/activities/statistics/` | On-device Statistics screen | fork |
| `sd-plugins/reading-stats-viewer/` | Web dashboard, copied to the SD card | fork |
| `test/reading_stats/`, `test/test_hal_clock.py` | Host tests for statistics and the RTC clock | fork |
| `docs/fork/` | Fork documentation: upstream sync, change map | fork |
| `.github/` | CI, upstream status check, upstream base revisions | fork |
| `scripts/patch_pioarduino_core_version.py` | Toolchain fix used by CI and the setup guide | fork |
| `src/`, `lib/`, `test/`, `docs/`, `scripts/` | Reader firmware, libraries, tests, docs, tools | upstream |
| `freeink-sdk/` | FreeInk SDK, vendored copy (not a submodule) | upstream SDK |

The fork also hooks into a few upstream files (reader session, home menu, web
server, clock). [docs/fork/README.md](docs/fork/README.md) lists them.

## Installation

### 1. Build the firmware

Follow the [toolchain setup guide](docs/contributing/getting-started.md#first-time-toolchain-setup)
for Python, the pinned pioarduino Core, and its compatibility helper before building.

```bash
git clone https://github.com/Eklim-s/Xtestatistics
cd Xtestatistics
pio run -e default
```

The compiled firmware is at `.pio/build/default/firmware.bin`.

### 2. Flash to your device

```bash
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 .pio/build/default/firmware.bin
```

For X4 Pro (ESP32-S3), build `pio run -e x4pro` and flash `.pio/build/x4pro/firmware.bin`
with `--chip esp32s3` at the same offset.

Or use the web flasher at [crosspointreader.com](https://crosspointreader.com/#flash-tools) — select "Custom .bin" and upload `firmware.bin`.

### 3. Install the web plugin (optional)

Copy the plugin folder to your SD card:

```
sd-plugins/reading-stats-viewer/  →  SD:/plugins/reading-stats-viewer/
```

The dashboard is available at `http://crosspoint.local/plugin?name=reading-stats-viewer&file=index.html` while in File Transfer mode.
For each book it shows reading time, current progress, reading speed in percent per hour,
and an estimate of the time left. Speed needs at least 10 minutes of forward reading; jumps ahead faster than 50% per hour are ignored.

## Clock and reading days

On RTC-equipped devices, startup restores system UTC from a valid hardware
clock before applying the saved TrustedTime floor. Clock settings show the
local date as `YYYY-MM-DD`; changing timezone also changes this date near
midnight. Use clock synchronization over Wi-Fi if the date is wrong or unset.
The RTC calendar range accepted by the firmware is 2025–2099.

If the system clock steps backwards during reading, elapsed reading seconds
are retained using the monotonic timer and the session endpoint advances from
its last anchor. Dates cannot be reconstructed exactly while the clock is wrong.
EPUB page-load error screens do not contribute reading dwell. If statistics
cannot be read, the device shows a read error instead of zero or partial totals;
reopen Statistics after storage becomes available to retry.

## Data format

Sessions are stored at `/ReadingStats/sessions.jsonl` on the SD card, one JSON object per line:

```json
{"s":1734212345,"e":1734212895,"d":550,"b":"/Books/MyBook.epub","doc":"abc123...","sb":1200,"eb":2400}
```

| Field | Description |
|---|---|
| `s` | Session start (Unix epoch seconds) |
| `e` | Session end (Unix epoch seconds) |
| `d` | Duration in seconds |
| `b` | Book path on SD card |
| `doc` | KOReader-compatible document ID |
| `sb` | Start progress in basis points (0–10000) |
| `eb` | End progress in basis points (0–10000) |

Lifetime totals, reading-day counts, and streak records survive compaction of
the detailed session log. Calendar and per-book details may cover a shorter period.

## Development

Host tests, formatting and the firmware build run in CI on every push and pull request
(`.github/workflows/build.yml`). To run the host checks locally, see
[test/reading_stats/README.md](test/reading_stats/README.md).

## Upstream updates

The fork started from a snapshot of upstream `develop`, so it shares no Git history
with upstream and `git merge upstream/develop` does not work. Follow
[docs/fork/upstream-sync.md](docs/fork/upstream-sync.md). A weekly workflow reports
how many upstream commits are missing.

## License

MIT — same as CrossPoint Reader. See [LICENSE](LICENSE).

## Credits

Built on [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) — open-source e-reader firmware by the CrossPoint community.
