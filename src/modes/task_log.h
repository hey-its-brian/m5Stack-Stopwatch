#pragma once
#include "../config.h"
#include "mode.h"

// Task-switch logger: one tap to say what you're doing now. Keeps per-category totals
// for today (rolls over at midnight via the RTC), counts context switches, and shows
// where the day went as a donut around the screen edge.
class TaskLog : public Mode {
 public:
  void begin();
  const char* title() const override { return "Task Log"; }
  uint16_t accent() const override { return col::violet; }
  void enter(uint32_t now) override;
  void tick(uint32_t now) override;
  void handle(const Input& in, uint32_t now) override;
  void draw(M5Canvas& c, uint32_t now) override;
  bool busy() const override { return active_ >= 0; }
  String status(uint32_t now) const override;
  uint32_t refreshMs(uint32_t now) const override;
  bool glance(uint32_t now, float& frac, uint16_t& color) const override;

  void clearToday();

 private:
  uint32_t totalMs(int i, uint32_t now) const;
  uint32_t todayMs(uint32_t now) const;
  void select(int i, uint32_t now);
  void commit(uint32_t now);
  void save();
  void rollover(uint32_t newDay, uint32_t now);
  void drawMain(M5Canvas& c, uint32_t now);
  void drawSummary(M5Canvas& c, uint32_t now);

  uint32_t day_ = 0;
  uint32_t totalSec_[cfg::kNumCategories] = {};
  uint16_t switches_ = 0;
  uint32_t ydayTotalSec_ = 0;
  uint16_t ydaySwitches_ = 0;

  int active_ = -1;
  uint32_t activeSince_ = 0;  // millis() when the current stint started
  uint32_t uncommittedFrom_ = 0;
  int cursor_ = 0;
  uint32_t cursorAt_ = 0;     // when B last moved the cursor
  bool summary_ = false;
  bool dirty_ = false;
  uint32_t lastSave_ = 0;
  uint32_t lastDayCheck_ = 0;
};
