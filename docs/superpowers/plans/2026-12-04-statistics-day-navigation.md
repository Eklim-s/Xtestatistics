# Statistics Day Navigation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let the owner move a selected day through the Statistics calendar with the buttons, across months, and see that day's reading minutes.

**Architecture:** `ReadingStats` gains two pure, host-tested functions: a month loader that streams the session log into a caller-owned `int[32]`, and a day-key shifter. `StatisticsActivity` keeps `analyze(CHART_DAYS)` for header and week bars, holds the selected day and the shown month's minutes, reloads only on month change, and fixes the Back hint.

**Tech Stack:** C++20 (gnu++2a), PlatformIO/ESP32-C3, GoogleTest host tests via CMake.

**Spec:** `docs/superpowers/specs/2026-12-04-statistics-day-navigation-design.md`

## Global Constraints

- No new heap allocations for month data; only the existing 512-byte line buffer.
- No new translated strings and no new settings; reuse `STR_BACK`, `STR_DIR_LEFT`, `STR_DIR_RIGHT`, `STR_STATS_MINUTES`, `STR_STATS_READ_ERROR`.
- Logical buttons only (`MappedInputManager::Button::*`); hints through `mapLabels`.
- Selection never goes past today.
- Day key format is the existing `ymdKey`: `year * 10000 + month * 100 + day`.
- Format with `./bin/clang-format-fix -g`; build once with `pio run -e default` after the last code edit.

## Review Focus

1. Session crossing midnight at a month boundary (Oct 31 23:50 → Nov 1 00:10): each month gets only its own part.
2. Shift across year and leap-day boundaries (2026-01-01 −1 day, 2028-02-28 +1 day, −7 from 2026-03-03).
3. Selection at today, Right/Down pressed: stays on today, no reload.
4. Month load read failure: grid shows the read error, navigation still works and a later month change retries.
5. Month with no sessions (compacted away): all zeros, `monthMinutes` returns true.

---

### Task 1: Month loader and day shifter in ReadingStats

**Files:**
- Modify: `src/reading_stats/ReadingStats.h` (declarations after `analyze`)
- Modify: `src/reading_stats/ReadingStats.cpp` (inside `namespace ReadingStats`, after `analyze`)
- Test: `test/reading_stats/ReadingStatsTest.cpp`

**Interfaces:**
- Produces: `bool ReadingStats::monthMinutes(int year, int month, int minutes[32]);` — zeroes `minutes`, fills `minutes[day]` (1..31) with whole minutes for that local month; false on recovery or read failure.
- Produces: `int ReadingStats::shiftDayKey(int key, int days);` — key ± days in calendar days (negative allowed).

- [ ] **Step 1: Write the failing tests**

```cpp
TEST_F(ReadingStatsTest, MonthMinutesSplitsSessionsAtMonthBoundary) {
  ASSERT_TRUE(append(epoch(2026, 10, 31, 23, 50), 1200));
  ASSERT_TRUE(append(epoch(2026, 11, 12), 600));
  int nov[32];
  ASSERT_TRUE(ReadingStats::monthMinutes(2026, 11, nov));
  EXPECT_EQ(nov[1], 10);
  EXPECT_EQ(nov[12], 10);
  int oct[32];
  ASSERT_TRUE(ReadingStats::monthMinutes(2026, 10, oct));
  EXPECT_EQ(oct[31], 10);
  EXPECT_EQ(oct[1], 0);
}

TEST_F(ReadingStatsTest, MonthMinutesEmptyMonthAndReadFailure) {
  ASSERT_TRUE(append(epoch(2026, 11, 12), 600));
  int minutes[32];
  ASSERT_TRUE(ReadingStats::monthMinutes(2025, 1, minutes));
  for (int day = 0; day < 32; ++day) EXPECT_EQ(minutes[day], 0);
  statsTest::failRead = SESSIONS;
  EXPECT_FALSE(ReadingStats::monthMinutes(2026, 11, minutes));
}

TEST_F(ReadingStatsTest, ShiftDayKeyCrossesMonthsYearsAndLeapDays) {
  EXPECT_EQ(ReadingStats::shiftDayKey(20260101, -1), 20251231);
  EXPECT_EQ(ReadingStats::shiftDayKey(20280228, 1), 20280229);
  EXPECT_EQ(ReadingStats::shiftDayKey(20260303, -7), 20260224);
  EXPECT_EQ(ReadingStats::shiftDayKey(20261130, 7), 20261207);
  EXPECT_EQ(ReadingStats::shiftDayKey(20261112, 0), 20261112);
}
```

- [ ] **Step 2: Run to verify they fail**

Run: `cmake --build .cache/host-tests --target ReadingStatsTest`
Expected: compile error, `monthMinutes` / `shiftDayKey` not declared.

- [ ] **Step 3: Implement both functions**

`monthMinutes`: `recoverPending()`, zero the array, then `readSessionContributions` with a context `{int monthKey; int64_t seconds[32];}` that accepts keys where `key / 100 == year * 100 + month`; convert seconds to minutes at the end (sum seconds first, divide once, as `analyze` does). Keep the seconds array on the stack (256 bytes). `shiftDayKey`: loop `nextDayKey` / `previousDayKey` `|days|` times (|days| ≤ 7 in practice).

- [ ] **Step 4: Run to verify they pass**

Run: `cmake --build .cache/host-tests --target ReadingStatsTest && ctest --test-dir .cache/host-tests -R ReadingStats`
Expected: all ReadingStats tests pass (34 = 31 existing + 3 new).

### Task 2: Day navigation on the Statistics screen

**Files:**
- Modify: `src/activities/statistics/StatisticsActivity.h`
- Modify: `src/activities/statistics/StatisticsActivity.cpp` (`onEnter`, `loop`, `render`, `drawMonthGrid`)

**Interfaces:**
- Consumes: `ReadingStats::monthMinutes`, `ReadingStats::shiftDayKey` from Task 1.

- [ ] **Step 1: State in the header**

Add `int todayKey = 0; int selectedKey = 0; int shownMonthKey = 0; bool monthLoaded = false; int monthMinutes_[32]{};` and `void moveSelection(int days);`, `void loadShownMonth();`. `shownMonthKey` is `year * 100 + month`.

- [ ] **Step 2: Load and select today in `onEnter`**

Compute `todayKey` from `displayEpoch` with `localtime_r`; `selectedKey = todayKey`; call `loadShownMonth()`.

- [ ] **Step 3: Input in `loop`**

`wasReleased`: Left → `moveSelection(-1)`, Right → `+1`, Up → `-7`, Down → `+7`. `moveSelection` clamps the result to `todayKey` (`std::min`), returns early if unchanged, reloads via `loadShownMonth()` only when `selectedKey / 100 != shownMonthKey`, then `requestUpdate()`. Back stays `activityManager.goHome()`.

- [ ] **Step 4: Render the month from `monthMinutes_`**

`drawMonthGrid` uses `shownMonthKey` and `monthMinutes_` instead of `summary.daily` and the current month. Under the Calendar title draw `YYYY-MM-DD: N min` for `selectedKey` (`STR_STATS_MINUTES`), or `STR_STATS_READ_ERROR` when `!monthLoaded`. Draw a 2-px frame around the selected cell, inverted colour when the cell is filled. Hints: `mapLabels(tr(STR_BACK), "", tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT))`.

- [ ] **Step 5: Verify**

Run: `PATH=$PWD/.venv/bin:$PATH ./bin/clang-format-fix -g`, then host tests (all 549 pass), then `pio run -e default`.
Expected: format makes no further changes; tests pass; build `[SUCCESS]`.

- [ ] **Step 6: Firmware handoff**

Four read-only reviews per `.agents/skills/firmware-handoff/SKILL.md`, fix findings, hardware test plan to the owner. Commit and push only on the owner's explicit instruction.
