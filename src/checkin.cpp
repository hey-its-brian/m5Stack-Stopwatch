#include "checkin.h"

#include "alerts.h"
#include "config.h"
#include "settings.h"
#include "ui.h"

namespace {
constexpr int kSwitchBtnY = 300, kSwitchBtnW = 200, kSwitchBtnH = 46;
}

uint32_t Checkin::dueMs() const {
  return snoozeDue_ ? snoozeDue_ : g_settings.checkinMin * 60000UL;
}

void Checkin::tick(uint32_t now, bool busy) {
  if (!g_settings.checkinMin) {
    sw_.reset();
    showing_ = false;
    return;
  }
  if (showing_) {
    if (chimes_ < 3 && now - lastChime_ > 45000) {
      lastChime_ = now;
      ++chimes_;
      alerts::checkin();
    }
    return;
  }
  if (busy) sw_.start(now);
  else sw_.pause(now);

  if (sw_.elapsed(now) >= dueMs()) {
    ranFor_ = sw_.elapsed(now);
    sw_.pause(now);
    showing_ = true;
    shownAt_ = lastChime_ = now;
    chimes_ = 0;
    prompt_ = random(cfg::kNumCheckinPrompts);
    alerts::checkin();
  }
}

void Checkin::dismiss() {
  showing_ = false;
  alerts::stop();
}

Checkin::Result Checkin::handle(const Input& in, uint32_t now) {
  if (!showing_) return Result::None;
  // Ignore input for a moment so a press already in flight doesn't dismiss it unseen.
  if (now - shownAt_ < 800) return Result::None;

  if (in.tap && abs(in.ty - kSwitchBtnY) < kSwitchBtnH && abs(in.tx - ui::kCx) < kSwitchBtnW / 2 + 10) {
    dismiss();
    sw_.reset();
    snoozeDue_ = 0;
    return Result::SwitchTask;
  }
  if (in.a || in.tap) {
    dismiss();
    sw_.reset();
    snoozeDue_ = 0;
    return Result::Ok;
  }
  if (in.b) {
    dismiss();
    snoozeDue_ = sw_.elapsed(now) + cfg::kSnoozeMs;
    return Result::Snoozed;
  }
  return Result::None;
}

void Checkin::draw(M5Canvas& c, uint32_t now) {
  using namespace ui;
  c.fillScreen(col::bg);
  // Slow "breathing" ring.
  float breath = 0.55f + 0.45f * sinf(now / 900.0f);
  c.fillArc(kCx, kCy, kRingInner, kRingOuter, 0, 360, scale(col::teal, breath));

  text(c, "Check-in", kCx, kRowTitle - 20, &fonts::FreeSans12pt7b, col::teal);
  multiline(c, cfg::kCheckinPrompts[prompt_], kCy - 60, &fonts::FreeSansBold18pt7b, col::text);
  text(c, "going for " + fmtShort(ranFor_), kCx, kCy + 20, &fonts::FreeSans12pt7b, col::dim);

  c.drawRoundRect(kCx - kSwitchBtnW / 2, kSwitchBtnY - kSwitchBtnH / 2, kSwitchBtnW, kSwitchBtnH,
                  kSwitchBtnH / 2, col::violet);
  text(c, "Switch task", kCx, kSwitchBtnY + 1, &fonts::FreeSansBold12pt7b, col::violet);

  hints(c, "On track", "Snooze");
}

int32_t Checkin::minutesLeft(uint32_t now) const {
  if (!g_settings.checkinMin || !sw_.running) return -1;
  uint32_t el = sw_.elapsed(now), due = dueMs();
  return el >= due ? 0 : (due - el + 59999) / 60000;
}
