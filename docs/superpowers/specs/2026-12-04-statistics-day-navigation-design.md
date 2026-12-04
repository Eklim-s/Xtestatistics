# Statistics screen: day navigation

## Intent

The Statistics screen is static. The owner wants to move through days with the
buttons and see how many minutes were read on each day, including days in
earlier months.

## Goals

- Left / Right front buttons: previous / next day.
- Side Up / Down buttons: previous / next week (one calendar row).
- Moving past the first or last day of the shown month opens that month.
- A line under the calendar header shows the selected day: `2026-11-12: 112 min`.
- The selected day has a frame in the calendar. Today is selected on entry.
- The Back hint is drawn above the button that really acts as Back.

## Non-goals

- No per-day book list, no new settings, no new translated strings.
- No navigation after today.

## Anti-goals

- Hard-wiring Back to physical button 2. Buttons are remappable; use logical
  `Button::Back` and `mapLabels`, so the hint follows the user's mapping.
- Extra heap per month.

## Bug fixed on the way

`render()` calls `mapLabels("", "", "", tr(STR_BACK))`, which puts the Back
label above the Right button while Back acts on the Back button.

## Approaches

- **A. Load the shown month on demand (chosen by the owner).** New
  `ReadingStats::monthMinutes(year, month, int minutes[32])` streams the
  session log once and adds contributions only for that month into a caller
  array. No heap except the existing 512-byte line buffer.
- B. Stay inside the current month and the 7-day chart. Simpler, but the
  selection stops at the 1st. Rejected by the owner.

## Design

- `ReadingStats.h/.cpp`: add `bool monthMinutes(int year, int month, int minutes[32])`.
  It runs `recoverPending()`, then `readSessionContributions()` with a filter on
  the month key. Returns false on read error.
- `StatisticsActivity`: keep `analyze(CHART_DAYS)` for header and week bars.
  Add `selYear`, `selMonth`, `selDay` and `int monthMinutes_[32]`. The grid
  and the selected-day line read `monthMinutes_`. Reload only when the month
  changes. Clamp the selection to today.
- `loop()`: `wasReleased` for Left/Right (±1 day) and Up/Down (±7 days), then
  `requestUpdate()`. Back keeps going home.
- Hints: `mapLabels(tr(STR_BACK), "", tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT))`.

## Risks

- A month change scans the whole log (up to 1 MB) on the SD card. Expected
  about 1-2 s on the C3. Day moves within a month do not read the SD card.
- Months dropped by log compaction show as empty.

## Left to the builder

Exact frame drawing, and the read-error text for a failed month load (reuse
`STR_STATS_READ_ERROR`).
