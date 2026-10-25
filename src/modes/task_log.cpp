#include "task_log.h"

#include <Preferences.h>

#include "../alerts.h"
#include "../clock.h"
#include "../ui.h"

namespace {
constexpr uint32_t kPreviewMs = 4000;  // how long a B-press "pick" stays armed
constexpr uint32_t kSaveEveryMs = 60000;
constexpr const char* kNs = "tasklog";
}  // namespace

void TaskLog::begin() {
  Preferences p;
  if (p.begin(kNs, true)) {
    day_ = p.getUInt("day", 0);
    if (p.getBytesLength("tot") == sizeof(totalSec_)) p.getBytes("tot", totalSec_, sizeof(totalSec_));
    switches_ = p.getUShort("sw", 0);
    ydayTotalSec_ = p.getUInt("ytot", 0);
    ydaySwitches_ = p.getUShort("ysw", 0);
    p.end();
  }
  uint32_t today = clk::dayKey();
  if (today && day_ != today) rollover(today, millis());
}

void TaskLog::save() {
  Preferences p;
  if (!p.begin(kNs, false)) return;
  p.putUInt("day", day_);
  p.putBytes("tot", totalSec_, sizeof(totalSec_));
  p.putUShort("sw", switches_);
  p.putUInt("ytot", ydayTotalSec_);
  p.putUShort("ysw", ydaySwitches_);
  p.end();
  dirty_ = false;
}

// Move whole elapsed seconds of the running stint into the persisted totals.
void TaskLog::commit(uint32_t now) {
  if (active_ < 0) return;
  uint32_t sec = (now - uncommittedFrom_) / 1000;
  if (!sec) return;
  totalSec_[active_] += sec;
  uncommittedFrom_ += sec * 1000;
  dirty_ = true;
}

void TaskLog::rollover(uint32_t newDay, uint32_t now) {
  commit(now);
  uint32_t sum = 0;
  for (auto s : totalSec_) sum += s;
  // Only treat it as "yesterday" if the stored day actually had data.
  if (day_) {
    ydayTotalSec_ = sum;
    ydaySwitches_ = switches_;
  }
  memset(totalSec_, 0, sizeof(totalSec_));
  switches_ = 0;
  day_ = newDay;
  save();
}

void TaskLog::clearToday() {
  uint32_t now = millis();
  commit(now);
  memset(totalSec_, 0, sizeof(totalSec_));
  switches_ = 0;
  uncommittedFrom_ = now;
  save();
}

uint32_t TaskLog::totalMs(int i, uint32_t now) const {
  uint32_t ms = totalSec_[i] * 1000UL;
  if (i == active_) ms += now - uncommittedFrom_;
  return ms;
}

uint32_t TaskLog::todayMs(uint32_t now) const {
  uint32_t sum = 0;
  for (int i = 0; i < cfg::kNumCategories; ++i) sum += totalMs(i, now);
  return sum;
}

void TaskLog::select(int i, uint32_t now) {
  commit(now);
  if (i == active_) {
    active_ = -1;  // pressing the running task stops tracking
  } else {
    if (active_ >= 0) ++switches_;
    active_ = i;
    activeSince_ = uncommittedFrom_ = now;
  }
  dirty_ = true;
  save();
  alerts::click();
}

void TaskLog::enter(uint32_t now) {
  summary_ = false;
  cursor_ = active_ >= 0 ? active_ : cursor_;
  cursorAt_ = 0;
}

void TaskLog::tick(uint32_t now) {
  if (now - lastDayCheck_ > 10000) {
    lastDayCheck_ = now;
    uint32_t today = clk::dayKey();
    if (today && day_ && today != day_) rollover(today, now);
    else if (today && !day_) day_ = today;
  }
  if (active_ >= 0 && now - lastSave_ > kSaveEveryMs) {
    lastSave_ = now;
    commit(now);
  }
  if (dirty_ && now - lastSave_ > 5000) {
    lastSave_ = now;
    save();
  }
}

void TaskLog::handle(const Input& in, uint32_t now) {
  if (in.tap || in.bHold) {
    summary_ = !summary_;
    return;
  }
  if (summary_) {
    if (in.a || in.b) summary_ = false;
    return;
  }
  bool picking = cursorAt_ && now - cursorAt_ < kPreviewMs;
  if (in.b || in.flickDown) {
    int from = (!picking && active_ >= 0) ? active_ : cursor_;
    cursor_ = (from + 1) % cfg::kNumCategories;
    cursorAt_ = now;
  } else if (in.flickUp) {
    cursor_ = (cursor_ + cfg::kNumCategories - 1) % cfg::kNumCategories;
    cursorAt_ = now;
  } else if (in.a) {
    if (picking || active_ < 0) select(cursor_, now);
    else select(active_, now);  // stop
    cursorAt_ = 0;
  }
}

void TaskLog::drawMain(M5Canvas& c, uint32_t now) {
  using namespace ui;
  uint32_t total = todayMs(now);

  // Donut of today's time by category.
  c.fillArc(kCx, kCy, kRingInner, kRingOuter, 0, 360, col::track);
  if (total > 0) {
    float a = 0;
    for (int i = 0; i < cfg::kNumCategories; ++i) {
      float span = 360.0f * totalMs(i, now) / total;
      if (span > 0.5f) {
        arc(c, a, a + span - (span > 3 ? 1.5f : 0), kRingInner, kRingOuter,
            i == active_ ? cfg::kCategoryColors[i] : scale(cfg::kCategoryColors[i], 0.6f));
      }
      a += span;
    }
  }

  bool picking = cursorAt_ && now - cursorAt_ < kPreviewMs;
  text(c, "today " + fmtDuration(total), kCx, kRowTitle, &fonts::FreeSans12pt7b, col::dim);

  if (picking) {
    text(c, "switch to", kCx, kCy - 70, &fonts::FreeSans12pt7b, col::dim);
    text(c, cfg::kCategories[cursor_], kCx, kCy - 20, &fonts::FreeSansBold24pt7b,
         cfg::kCategoryColors[cursor_]);
    // Position dots
    int sp = 22, x0 = kCx - (cfg::kNumCategories - 1) * sp / 2;
    for (int i = 0; i < cfg::kNumCategories; ++i) {
      if (i == cursor_) c.fillCircle(x0 + i * sp, kCy + 30, 7, cfg::kCategoryColors[i]);
      else c.drawCircle(x0 + i * sp, kCy + 30, 5, col::dim);
    }
    text(c, "today " + fmtDuration(totalMs(cursor_, now)), kCx, kRowSub - 20,
         &fonts::FreeSans12pt7b, col::text);
    hints(c, cursor_ == active_ ? "Stop" : "Go", "Next");
  } else if (active_ >= 0) {
    text(c, cfg::kCategories[active_], kCx, kCy - 75, &fonts::FreeSansBold18pt7b,
         cfg::kCategoryColors[active_]);
    digits(c, fmtDuration(now - activeSince_), kCy, col::text);
    text(c, "this stint  |  today " + fmtShort(totalMs(active_, now)), kCx, kRowSub - 20,
         &fonts::FreeSans9pt7b, col::dim);
    hints(c, "Stop", "Switch");
  } else {
    text(c, "Not tracking", kCx, kCy - 40, &fonts::FreeSansBold18pt7b, col::text);
    text(c, cfg::kCategories[cursor_], kCx, kCy + 10, &fonts::FreeSansBold12pt7b,
         cfg::kCategoryColors[cursor_]);
    char buf[32];
    snprintf(buf, sizeof(buf), "%u switches today", switches_);
    text(c, buf, kCx, kRowSub - 20, &fonts::FreeSans9pt7b, col::dim);
    hints(c, "Start", "Choose");
  }
  holdHint(c, "hold A: menu   tap: summary");
}

void TaskLog::drawSummary(M5Canvas& c, uint32_t now) {
  using namespace ui;
  uint32_t total = todayMs(now);
  uint32_t maxMs = 1;
  for (int i = 0; i < cfg::kNumCategories; ++i) maxMs = max(maxMs, totalMs(i, now));

  text(c, "Today", kCx, kRowTitle - 30, &fonts::FreeSansBold18pt7b, col::text);
  int rowH = 34, top = kCy - (cfg::kNumCategories * rowH) / 2 + 10;
  int left = kCx - 165, barX = kCx - 25, barMax = 120;
  for (int i = 0; i < cfg::kNumCategories; ++i) {
    int y = top + i * rowH;
    uint32_t ms = totalMs(i, now);
    text(c, cfg::kCategories[i], left, y, &fonts::FreeSans9pt7b,
         i == active_ ? cfg::kCategoryColors[i] : col::text, 1.0f, textdatum_t::middle_left);
    int w = (int)((uint64_t)barMax * ms / maxMs);
    c.fillRoundRect(barX, y - 8, max(w, 3), 16, 4, cfg::kCategoryColors[i]);
    text(c, fmtShort(ms), barX + barMax + 12, y, &fonts::FreeSans9pt7b, col::dim, 1.0f,
         textdatum_t::middle_left);
  }
  char buf[64];
  snprintf(buf, sizeof(buf), "%s total  |  %u switches", fmtShort(total).c_str(), switches_);
  text(c, buf, kCx, kRowHints - 10, &fonts::FreeSans9pt7b, col::text);
  if (ydayTotalSec_) {
    snprintf(buf, sizeof(buf), "yesterday %s  |  %u switches",
             fmtShort(ydayTotalSec_ * 1000UL).c_str(), ydaySwitches_);
    text(c, buf, kCx, kRowHold - 12, &fonts::FreeSans9pt7b, col::dim);
  }
}

void TaskLog::draw(M5Canvas& c, uint32_t now) {
  if (summary_) drawSummary(c, now);
  else drawMain(c, now);
}

uint32_t TaskLog::refreshMs(uint32_t now) const {
  uint32_t ms = active_ >= 0 ? untilTick(now - activeSince_, false) : 1000;
  if (cursorAt_ && now - cursorAt_ < kPreviewMs) ms = min(ms, kPreviewMs - (now - cursorAt_) + 1);
  return ms;
}

bool TaskLog::glance(uint32_t, float& frac, uint16_t& color) const {
  if (active_ < 0) return false;
  frac = 1.0f;  // a full ring in the color of what you're doing
  color = cfg::kCategoryColors[active_];
  return true;
}

String TaskLog::status(uint32_t now) const {
  if (active_ < 0) return "idle";
  return String(cfg::kCategories[active_]) + " " + ui::fmtShort(now - activeSince_);
}
