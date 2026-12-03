# Fork guide

Xtestatistics is CrossPoint Reader plus reading statistics. This page says where
the fork's code is and which upstream files it changes. Use it to find your way
in the project and to resolve conflicts during an
[upstream sync](upstream-sync.md).

## Base revisions

[`.github/upstream-base`](../../.github/upstream-base) records the upstream
commit and the FreeInk SDK commit this tree is built from. `freeink-sdk/` is a
plain copy of that SDK commit, not a Git submodule. Its nested `lucide` icon
submodule is included as files.

## Code owned by the fork

| Path | Purpose |
| --- | --- |
| `src/reading_stats/` | Writes sessions to `/ReadingStats/`, keeps `summary.json`, recovers after SD failures |
| `src/activities/statistics/` | Statistics screen: streak, totals, last 7 days, month calendar |
| `sd-plugins/reading-stats-viewer/` | Browser dashboard and Settings card; reads the two web endpoints |
| `test/reading_stats/` | C++ storage tests with an in-memory SD stub, and Node tests for the dashboard |
| `test/test_hal_clock.py` | RTC date validation and boot restore checks |
| `scripts/patch_pioarduino_core_version.py` | Toolchain fix used by CI and the setup guide |
| `.github/workflows/build.yml` | Host tests, format check, firmware build |
| `.github/workflows/upstream-status.yml` | Weekly report of missing upstream commits |

## Upstream files changed by the fork

These are where upstream syncs conflict. Keep fork changes in them small and
put new logic in the fork-owned paths above.

| File | Fork change |
| --- | --- |
| `src/activities/reader/ReaderSession.*`, `ReaderActivity.*`, `EpubReaderActivity.cpp` | Measure reading time and save a session on exit |
| `src/activities/home/HomeActivity.*`, `src/activities/ActivityManager.*` | Statistics item in the home menu |
| `src/network/CrossPointWebServer.*` | `/api/reading-stats` and `/api/reading-stats-summary` |
| `lib/hal/HalClock.*`, `lib/TrustedTime/TrustedTime.h` | Restore system time from the RTC at boot; date formatting |
| `src/activities/settings/ClockSettingsActivity.*` | Date row in Clock settings |
| `lib/I18n/translations/{english,russian}.yaml` | Statistics strings |
| `platformio.ini` | Newer pioarduino platform and SCons package |
| `test/CMakeLists.txt`, `test/reader_session/ReaderSessionTest.cpp` | Register and extend tests |
| `README.md`, `USER_GUIDE.md`, `docs/plugin-events.md`, `docs/webserver-endpoints.md`, `docs/contributing/getting-started.md` | Fork documentation |

Removed from the upstream snapshot: all upstream `.github/` files (templates,
FUNDING, CI and release workflows), `.gitmodules`, and `nix/flake.*`.

`docs/contributing/getting-started.md` still shows upstream's clone command with
`--recursive`. Here a plain `git clone` is enough because the SDK is vendored.

Upstream agent guides (`CLAUDE.md`, `AGENTS.md`) ask to check `git submodule status`
for the SDK revision. In this fork that prints nothing; read `SDK_BASE` in
`.github/upstream-base` instead.
