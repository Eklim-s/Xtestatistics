#pragma once

#include <ctime>
#include <vector>

#include "activities/Activity.h"
#include "reading_stats/ReadingStats.h"

class StatisticsActivity final : public Activity {
 public:
  StatisticsActivity(GfxRenderer& r, MappedInputManager& in) : Activity("Statistics", r, in) {}

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isHomeActivity() const override { return false; }

 private:
  ReadingStatsSummary summary;
  bool dataLoaded = false;

  // Layout helpers.
  static constexpr int MARGIN = 8;
  // Charts need the current month and last 7 days; 42 keeps slack for future-dated sessions.
  static constexpr int CHART_DAYS = 42;
  static constexpr int ROW_H = 16;
  int screenW = 0;
  int screenH = 0;
  int contentW = 0;
  int contentLeft = 0;
  int contentTop = 0;
  int contentBottom = 0;
  time_t displayEpoch = 0;

  // Day selection; keys are year * 10000 + month * 100 + day.
  int todayKey = 0;
  int selectedKey = 0;
  int shownMonthKey = 0;  // year * 100 + month
  bool monthLoaded = false;
  int monthMinutes_[32]{};

  void moveSelection(int days);
  void loadShownMonth();

  int drawHeader(int y);
  int drawStreak(int y);
  int drawKeyStats(int y);
  int drawWeekBars(int y);
  int drawMonthGrid(int y);
};
