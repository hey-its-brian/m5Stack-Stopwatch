#include "visual_timer.h"

#include "../alerts.h"
#include "../clock.h"
#include "../config.h"
#include "../settings.h"
#include "../ui.h"

uint16_t VisualTimer::accent() const { return col::green; }

uint32_t VisualTimer::remaining(uint32_t now) const {
  uint32_t el = sw_.elapsed(now);
  return el >= durMs_ ? 0 : durMs_ - el;
}

void VisualTimer::start(uint32_t now) {
  durMs_ = minutes_ * 60000UL;
  sw_.reset();
  sw_.start(now);
  warned5_ = durMs_ <= 10 * 60000UL;  // only warn when the warning is meaningful
  warned1_ = durMs_ <= 3 * 60000UL;
  st_ = St::Running;
  if (g_settings.visualMinutes != minutes_) {
    g_settings.visualMinutes = minutes_;
    saveSettings();
  }
}

void VisualTimer::tick(uint32_t now) {
  if (!loaded_) {
    minutes_ = g_settings.visualMinutes;
    loaded_ = true;
  }
  if (st_ == St::Running) {
    uint32_t rem = remaining(now);
    if (!warned5_ && rem <= 5 * 60000UL) { warned5_ = true; alerts::nudge(); }
    if (!warned1_ && rem <= 60000UL) { warned1_ = true; alerts::nudge(); }
    if (rem == 0) {
      sw_.pause(now);
      st_ = St::Done;
      lastNag_ = now;
      nags_ = 0;
      alerts::alarm();
      attention_ = true;
    }
  } else if (st_ == St::Done && nags_ < 10 && now - lastNag_ >= 30000) {
    lastNag_ = now;
    ++nags_;
    alerts::alarm();
  }
}

void VisualTimer::handle(const Input& in, uint32_t now) {
  switch (st_) {
    case St::Setup:
      if (in.a) {
        alerts::click();
        start(now);
      } else if (in.b) {
        int i = 0;
        while (i < cfg::kNumTimerPresets && cfg::kTimerPresets[i] <= minutes_) ++i;
        minutes_ = cfg::kTimerPresets[i % cfg::kNumTimerPresets];
      } else if (in.tapLeft() && minutes_ > 1) {
        --minutes_;
      } else if (in.tapRight() && minutes_ < 180) {
        ++minutes_;
      }
      break;
    case St::Running:
      if (in.a) { sw_.pause(now); st_ = St::Paused; }
      else if (in.b || in.tap) showDigits_ = !showDigits_;
      else if (in.bHold) { sw_.reset(); st_ = St::Setup; }
      break;
    case St::Paused:
      if (in.a) { sw_.start(now); st_ = St::Running; }
      else if (in.b || in.tap) showDigits_ = !showDigits_;
      else if (in.bHold) { sw_.reset(); st_ = St::Setup; }
      break;
    case St::Done:
      if (in.any()) {
        alerts::stop();
        st_ = St::Setup;
      }
      break;
  }
}

void VisualTimer::draw(M5Canvas& c, uint32_t now) {
  using namespace ui;
  uint32_t rem = st_ == St::Setup ? minutes_ * 60000UL : remaining(now);
  float frac = st_ == St::Setup ? 1.0f : (float)rem / durMs_;
  uint16_t color = urgency(frac);
  bool blink = (now / 500) % 2;

  if (st_ == St::Done) {
    ring(c, 1.0f, blink ? col::red : scale(col::red, 0.25f));
  } else if (st_ == St::Paused) {
    ring(c, frac, blink ? color : scale(color, 0.35f));
  } else {
    ring(c, frac, color);
  }

  text(c, st_ == St::Setup ? "Visual Timer" : "remaining", kCx, kRowTitle,
       &fonts::FreeSans12pt7b, col::dim);

  switch (st_) {
    case St::Setup:
      digits(c, String(minutes_), kCy - 10, col::text);
      text(c, "minutes", kCx, kCy + 60, &fonts::FreeSans12pt7b, col::dim);
      text(c, "<  tap -1   |   tap +1  >", kCx, kRowSub, &fonts::FreeSans9pt7b, col::dim);
      hints(c, "Start", "Preset");
      holdHint(c, "hold A: menu");
      break;
    case St::Running:
    case St::Paused:
      if (showDigits_) {
        digits(c, fmtDuration(rem), kCy - 10, st_ == St::Paused ? col::dim : col::text);
      } else {
        // Hidden digits: a big filled pie conveys time left without numbers.
        arc(c, 0, 360.0f * frac, 0, 120, scale(color, 0.6f));
      }
      if (st_ == St::Paused) {
        text(c, "PAUSED", kCx, kRowSub - 30, &fonts::FreeSansBold12pt7b, col::amber);
      } else {
        text(c, "ends " + clk::endsAt(rem), kCx, kRowSub - 30, &fonts::FreeSans12pt7b, col::text);
      }
      hints(c, st_ == St::Paused ? "Resume" : "Pause", showDigits_ ? "Hide #" : "Show #");
      holdHint(c, "hold A: menu   hold B: reset");
      break;
    case St::Done:
      text(c, "TIME'S UP", kCx, kCy - 10, &fonts::FreeSansBold24pt7b, blink ? col::red : col::text);
      text(c, "press anything", kCx, kRowSub, &fonts::FreeSans12pt7b, col::dim);
      break;
  }
}

uint32_t VisualTimer::refreshMs(uint32_t now) const {
  switch (st_) {
    case St::Running: return showDigits_ ? untilTick(remaining(now), true) : 1000;
    case St::Paused:
    case St::Done: return untilBlink(now);
    default: return 1000;
  }
}

bool VisualTimer::glance(uint32_t now, float& frac, uint16_t& color) const {
  if (st_ != St::Running && st_ != St::Paused) return false;
  frac = (float)remaining(now) / durMs_;
  color = ui::urgency(frac);
  return true;
}

String VisualTimer::status(uint32_t now) const {
  switch (st_) {
    case St::Running: return ui::fmtDuration(remaining(now)) + " left";
    case St::Paused: return "paused";
    case St::Done: return "done!";
    default: return String(minutes_) + " min";
  }
}
