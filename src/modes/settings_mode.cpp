#include "settings_mode.h"

#include "../alerts.h"
#include "../clock.h"
#include "../config.h"
#include "../settings.h"
#include "../ui.h"
#include "task_log.h"

namespace {

enum Item : uint8_t {
  kCheckin, kWork, kShort, kLong, kRounds, kFlowRatio, kVolume, kVibration, kBrightness,
  kAutoDim, kScreenOff, kPowerSaver, kClockFmt, kClockHour, kClockMin, kClearLog, kNumItems
};

const char* const kNames[kNumItems] = {
  "Check-in every", "Focus length", "Short break", "Long break", "Long break every",
  "Flow break ratio", "Volume", "Vibration", "Brightness", "Auto-dim", "Screen off", "Power saver", "Clock format",
  "Clock hour", "Clock minute", "Clear today's log",
};

constexpr uint8_t kCheckinOpts[] = {0, 15, 20, 30, 45, 60, 90};
constexpr uint8_t kDimOpts[] = {0, 30, 60, 120, 240};
constexpr uint8_t kScreenOffOpts[] = {0, 30, 60, 120, 240};
constexpr uint32_t kConfirmMs = 3000;

// Step through a list of allowed values, wrapping at either end.
template <size_t N>
uint8_t stepList(const uint8_t (&opts)[N], uint8_t cur, int dir) {
  size_t i = 0;
  while (i < N && opts[i] != cur) ++i;
  if (i == N) return opts[0];
  return opts[(i + N + dir) % N];
}

// Step within [lo, hi] by `step`, wrapping.
uint8_t stepRange(uint8_t cur, int dir, int lo, int hi, int step) {
  int v = cur + dir * step;
  if (v > hi) v = lo;
  if (v < lo) v = hi;
  return v;
}

}  // namespace

uint16_t SettingsMode::accent() const { return col::dim; }

void SettingsMode::enter(uint32_t) {
  changed_ = false;
  confirmAt_ = 0;
}

void SettingsMode::leave(uint32_t) {
  if (changed_) saveSettings();
  changed_ = false;
}

void SettingsMode::change(int dir, uint32_t now) {
  Settings& s = g_settings;
  switch (item_) {
    case kCheckin: s.checkinMin = stepList(kCheckinOpts, s.checkinMin, dir); break;
    case kWork: s.workMin = stepRange(s.workMin, dir, 10, 60, 5); break;
    case kShort: s.shortBreakMin = stepRange(s.shortBreakMin, dir, 3, 15, 1); break;
    case kLong: s.longBreakMin = stepRange(s.longBreakMin, dir, 10, 30, 5); break;
    case kRounds: s.roundsPerLong = stepRange(s.roundsPerLong, dir, 2, 6, 1); break;
    case kFlowRatio: s.flowRatio = stepRange(s.flowRatio, dir, 3, 6, 1); break;
    case kVolume: s.volume = stepRange(s.volume, dir, 0, 5, 1); break;
    case kVibration: s.vibration = stepRange(s.vibration, dir, 0, 2, 1); break;
    case kBrightness: s.brightness = stepRange(s.brightness, dir, 1, 5, 1); break;
    case kAutoDim: s.dimAfterSec = stepList(kDimOpts, s.dimAfterSec, dir); break;
    case kScreenOff: s.screenOffSec = stepList(kScreenOffOpts, s.screenOffSec, dir); break;
    case kPowerSaver: s.powerSaver = !s.powerSaver; break;
    case kClockFmt: s.clock24h = !s.clock24h; break;
    case kClockHour: clk::adjust(dir * 3600); return;
    case kClockMin: clk::adjust(dir * 60); return;
    case kClearLog:
      if (confirmAt_ && now - confirmAt_ < kConfirmMs) {
        log_.clearToday();
        confirmAt_ = 0;
        alerts::phase();
      } else {
        confirmAt_ = now;
      }
      return;
  }
  changed_ = true;
  applySettings();
  if (item_ == kVolume || item_ == kVibration) alerts::nudge();  // preview
}

String SettingsMode::value(int item, uint32_t now) const {
  const Settings& s = g_settings;
  static const char* const kVib[] = {"Off", "Low", "High"};
  switch (item) {
    case kCheckin: return s.checkinMin ? String(s.checkinMin) + " min" : "Off";
    case kWork: return String(s.workMin) + " min";
    case kShort: return String(s.shortBreakMin) + " min";
    case kLong: return String(s.longBreakMin) + " min";
    case kRounds: return String(s.roundsPerLong) + " rounds";
    case kFlowRatio: return "work / " + String(s.flowRatio);
    case kVolume: return s.volume ? String(s.volume) + " / 5" : "Mute";
    case kVibration: return kVib[s.vibration > 2 ? 2 : s.vibration];
    case kBrightness: return String(s.brightness) + " / 5";
    case kAutoDim: return s.dimAfterSec ? String(s.dimAfterSec) + " s" : "Never";
    case kScreenOff: return s.screenOffSec ? String(s.screenOffSec) + " s after dim" : "Never";
    case kPowerSaver: return s.powerSaver ? "On" : "Off";
    case kClockFmt: return s.clock24h ? "24 hour" : "12 hour";
    case kClockHour:
    case kClockMin: return clk::now();
    case kClearLog: return (confirmAt_ && now - confirmAt_ < kConfirmMs) ? "Press A again" : "Press A";
  }
  return String();
}

void SettingsMode::handle(const Input& in, uint32_t now) {
  if (in.b || in.flickUp) {
    item_ = (item_ + 1) % kNumItems;
    confirmAt_ = 0;
  } else if (in.bHold || in.flickDown) {
    item_ = (item_ + kNumItems - 1) % kNumItems;
    confirmAt_ = 0;
  } else if (in.a || in.tapRight()) {
    change(+1, now);
  } else if (in.tapLeft()) {
    change(-1, now);
  }
}

void SettingsMode::draw(M5Canvas& c, uint32_t now) {
  using namespace ui;
  c.fillArc(kCx, kCy, kRingInner + 22, kRingOuter, 0, 360, col::track);
  // Position indicator on the ring.
  float seg = 360.0f / (float)kNumItems;
  arc(c, item_ * seg + 1, (item_ + 1) * seg - 1, kRingInner + 22, kRingOuter, col::keyB);

  text(c, "Settings", kCx, kRowTitle, &fonts::FreeSans12pt7b, col::dim);

  int prev = (item_ + kNumItems - 1) % kNumItems, next = (item_ + 1) % kNumItems;
  text(c, kNames[prev], kCx, kCy - 85, &fonts::FreeSans9pt7b, scale(col::dim, 0.6f));
  text(c, kNames[item_], kCx, kCy - 40, &fonts::FreeSansBold12pt7b, col::text);
  bool danger = item_ == kClearLog && confirmAt_ && now - confirmAt_ < kConfirmMs;
  text(c, value(item_, now), kCx, kCy + 10, &fonts::FreeSansBold18pt7b,
       danger ? col::red : col::keyA);
  text(c, kNames[next], kCx, kCy + 65, &fonts::FreeSans9pt7b, scale(col::dim, 0.6f));
  if (item_ != kClearLog) {
    text(c, "<  tap -    |    tap +  >", kCx, kRowSub, &fonts::FreeSans9pt7b, col::dim);
  }

  hints(c, item_ == kClearLog ? "Clear" : "Change", "Next");
  holdHint(c, "hold A: save & exit   hold B: back");
}

String SettingsMode::status(uint32_t) const {
  return g_settings.checkinMin ? "check-in " + String(g_settings.checkinMin) + "m" : "check-in off";
}
