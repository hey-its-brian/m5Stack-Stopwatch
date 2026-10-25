#include "clock.h"

#include <M5Unified.h>

#include "settings.h"

namespace clk {
namespace {

constexpr uint32_t kResyncMs = 30000;

uint32_t baseSec_ = 0;    // seconds of day at baseMs_
uint32_t baseMs_ = 0;
uint32_t day_ = 0;
bool synced_ = false;

int monthFromBuild(const char* m) {
  static const char* names = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const char* p = strstr(names, m);
  return p ? (p - names) / 3 + 1 : 1;
}

void resync() {
  m5::rtc_datetime_t dt;
  if (M5.Rtc.isEnabled() && M5.Rtc.getDateTime(&dt)) {
    baseSec_ = dt.time.hours * 3600UL + dt.time.minutes * 60UL + dt.time.seconds;
    day_ = dt.date.year * 10000UL + dt.date.month * 100UL + dt.date.date;
  }
  baseMs_ = millis();
  synced_ = true;
}

void ensureFresh() {
  if (!synced_ || millis() - baseMs_ > kResyncMs) resync();
}

}  // namespace

void begin() {
  if (!M5.Rtc.isEnabled()) return;
  m5::rtc_datetime_t dt;
  M5.Rtc.getDateTime(&dt);
  if (dt.date.year >= 2025) return;

  // RTC lost power: seed from the firmware build time ("Oct 25 2026", "12:34:56").
  char mon[4] = {0};
  int d = 1, y = 2026, h = 0, mi = 0, s = 0;
  sscanf(__DATE__, "%3s %d %d", mon, &d, &y);
  sscanf(__TIME__, "%d:%d:%d", &h, &mi, &s);
  m5::rtc_datetime_t set;
  set.date.year = y;
  set.date.month = monthFromBuild(mon);
  set.date.date = d;
  set.date.weekDay = 0;
  set.time.hours = h;
  set.time.minutes = mi;
  set.time.seconds = s;
  M5.Rtc.setDateTime(set);
}

uint32_t secondsOfDay() {
  ensureFresh();
  return (baseSec_ + (millis() - baseMs_) / 1000) % 86400UL;
}

uint32_t dayKey() {
  ensureFresh();
  return day_;
}

String format(uint32_t sec) {
  sec %= 86400UL;
  int h = sec / 3600, m = (sec / 60) % 60;
  char buf[12];
  if (g_settings.clock24h) {
    snprintf(buf, sizeof(buf), "%d:%02d", h, m);
  } else {
    int h12 = h % 12 == 0 ? 12 : h % 12;
    snprintf(buf, sizeof(buf), "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
  }
  return String(buf);
}

String now() { return format(secondsOfDay()); }

String endsAt(uint32_t msFromNow) { return format(secondsOfDay() + (msFromNow + 999) / 1000); }

void adjust(int32_t delta) {
  if (!M5.Rtc.isEnabled()) return;
  m5::rtc_datetime_t dt;
  if (!M5.Rtc.getDateTime(&dt)) return;
  int32_t sec = dt.time.hours * 3600L + dt.time.minutes * 60L + dt.time.seconds + delta;
  sec = ((sec % 86400L) + 86400L) % 86400L;  // stay on the same date
  dt.time.hours = sec / 3600;
  dt.time.minutes = (sec / 60) % 60;
  dt.time.seconds = sec % 60;
  M5.Rtc.setDateTime(dt);
  synced_ = false;
}

}  // namespace clk
