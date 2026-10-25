#include "focus.h"

#include "../alerts.h"
#include "../clock.h"
#include "../config.h"
#include "../settings.h"
#include "../ui.h"

namespace {
constexpr uint32_t kFlowLapMs = 25 * 60000UL;  // flow ring fills once per 25 min
}

uint16_t Focus::accent() const { return col::tomato; }

uint16_t Focus::phaseColor(Phase p) const {
  switch (p) {
    case Phase::Work: return flow_ ? col::violet : col::tomato;
    case Phase::Short: return col::green;
    default: return col::cyan;
  }
}

const char* Focus::phaseName(Phase p) const {
  switch (p) {
    case Phase::Work: return flow_ ? "Flow" : "Focus";
    case Phase::Short: return "Break";
    default: return "Long Break";
  }
}

uint32_t Focus::phaseMs(Phase p) const {
  switch (p) {
    case Phase::Work: return flow_ ? 0 : g_settings.workMin * 60000UL;
    case Phase::Short: return flow_ ? flowBreakMs_ : g_settings.shortBreakMin * 60000UL;
    default: return g_settings.longBreakMin * 60000UL;
  }
}

uint32_t Focus::remaining(uint32_t now) const {
  uint32_t el = sw_.elapsed(now);
  return el >= durMs_ ? 0 : durMs_ - el;
}

void Focus::reset() {
  st_ = St::Setup;
  sw_.reset();
  phase_ = next_ = Phase::Work;
  sessions_ = 0;
  focusedMs_ = 0;
  alerts::stop();
}

void Focus::startPhase(Phase p, uint32_t now) {
  phase_ = p;
  durMs_ = phaseMs(p);
  sw_.reset();
  sw_.start(now);
  st_ = St::Running;
}

void Focus::finishPhase(uint32_t now) {
  uint32_t el = sw_.elapsed(now);
  sw_.pause(now);
  if (phase_ == Phase::Work) {
    ++sessions_;
    focusedMs_ += el;
    uint8_t rounds = g_settings.roundsPerLong ? g_settings.roundsPerLong : 4;
    next_ = (!flow_ && sessions_ % rounds == 0) ? Phase::Long : Phase::Short;
  } else {
    next_ = Phase::Work;
  }
  st_ = St::Waiting;
  lastNag_ = now;
  nags_ = 0;
  alerts::phase();
  attention_ = true;
}

void Focus::takeFlowBreak(uint32_t now) {
  uint32_t el = sw_.elapsed(now);
  ++sessions_;
  focusedMs_ += el;
  uint8_t ratio = g_settings.flowRatio ? g_settings.flowRatio : 5;
  flowBreakMs_ = max<uint32_t>(60000UL, el / ratio);
  alerts::click();
  startPhase(Phase::Short, now);
}

void Focus::tick(uint32_t now) {
  if (st_ == St::Running && durMs_ && remaining(now) == 0) {
    finishPhase(now);
  } else if (st_ == St::Waiting && nags_ < 5 && now - lastNag_ >= 60000) {
    lastNag_ = now;
    ++nags_;
    alerts::nudge();
  }
}

void Focus::handle(const Input& in, uint32_t now) {
  if (in.bHold && st_ != St::Setup) {
    reset();
    return;
  }
  bool flowWork = flow_ && phase_ == Phase::Work;
  switch (st_) {
    case St::Setup:
      if (in.a) {
        alerts::click();
        startPhase(Phase::Work, now);
      } else if (in.b || in.tap) {
        flow_ = !flow_;
      }
      break;
    case St::Running:
    case St::Paused:
      if (in.a) {
        if (st_ == St::Running) { sw_.pause(now); st_ = St::Paused; }
        else { sw_.start(now); st_ = St::Running; }
      } else if (in.b) {
        if (flowWork) takeFlowBreak(now);
        else finishPhase(now);  // skip ahead
      }
      break;
    case St::Waiting:
      if (in.a) {
        alerts::stop();
        startPhase(next_, now);
      } else if (in.b && next_ != Phase::Work) {
        alerts::stop();
        startPhase(Phase::Work, now);  // skip the break
      }
      break;
  }
}

void Focus::draw(M5Canvas& c, uint32_t now) {
  using namespace ui;
  bool blink = (now / 500) % 2;

  if (st_ == St::Setup) {
    ring(c, 1.0f, scale(phaseColor(Phase::Work), 0.5f));
    text(c, flow_ ? "Flowmodoro" : "Pomodoro", kCx, kRowTitle, &fonts::FreeSansBold18pt7b,
         phaseColor(Phase::Work));
    if (flow_) {
      multiline(c, "Work as long as\nyou're in the zone.", kCy - 30, &fonts::FreeSans12pt7b,
                col::text);
      char buf[48];
      snprintf(buf, sizeof(buf), "Break = work / %u", g_settings.flowRatio);
      text(c, buf, kCx, kCy + 40, &fonts::FreeSans12pt7b, col::dim);
    } else {
      char buf[48];
      snprintf(buf, sizeof(buf), "%u / %u / %u min", g_settings.workMin, g_settings.shortBreakMin,
               g_settings.longBreakMin);
      text(c, buf, kCx, kCy - 30, &fonts::FreeSansBold18pt7b, col::text);
      snprintf(buf, sizeof(buf), "long break every %u", g_settings.roundsPerLong);
      text(c, buf, kCx, kCy + 30, &fonts::FreeSans12pt7b, col::dim);
    }
    hints(c, "Start", flow_ ? "Pomodoro" : "Flow");
    holdHint(c, "hold A: menu");
    return;
  }

  Phase shown = st_ == St::Waiting ? next_ : phase_;
  uint16_t color = phaseColor(shown);
  bool countUp = flow_ && phase_ == Phase::Work;
  uint32_t el = sw_.elapsed(now);

  // Ring
  if (st_ == St::Waiting) {
    ring(c, 1.0f, blink ? color : scale(color, 0.3f));
  } else if (countUp) {
    float lap = (float)(el % kFlowLapMs) / kFlowLapMs;
    uint16_t track = (el / kFlowLapMs) ? scale(color, 0.3f) : 0;
    ring(c, lap, st_ == St::Paused && blink ? scale(color, 0.4f) : color, track);
  } else {
    float frac = durMs_ ? (float)remaining(now) / durMs_ : 0;
    ring(c, frac, st_ == St::Paused && blink ? scale(color, 0.4f) : color);
  }

  // Title + round dots
  text(c, phaseName(phase_), kCx, kRowTitle, &fonts::FreeSansBold18pt7b, phaseColor(phase_));
  if (!flow_) {
    uint8_t rounds = g_settings.roundsPerLong ? g_settings.roundsPerLong : 4;
    uint8_t filled = sessions_ % rounds;
    if (sessions_ && filled == 0 && (st_ == St::Waiting || phase_ == Phase::Long)) filled = rounds;
    int spacing = 26, x0 = kCx - (rounds - 1) * spacing / 2;
    for (int i = 0; i < rounds; ++i) {
      int x = x0 + i * spacing, y = kRowTitle + 34;
      if (i < filled) c.fillCircle(x, y, 7, col::tomato);
      else c.drawCircle(x, y, 7, col::dim);
    }
  }

  if (st_ == St::Waiting) {
    text(c, shown == Phase::Work ? "Break's over" : "Nice work!", kCx, kCy - 40,
         &fonts::FreeSansBold18pt7b, col::text);
    char buf[40];
    if (shown == Phase::Work) {
      snprintf(buf, sizeof(buf), "Ready for %s?", phaseName(Phase::Work));
    } else {
      snprintf(buf, sizeof(buf), "%s: %s", phaseName(shown), fmtShort(phaseMs(shown)).c_str());
    }
    text(c, buf, kCx, kCy + 10, &fonts::FreeSans12pt7b, color);
    text(c, "focused " + fmtShort(focusedMs_), kCx, kRowSub, &fonts::FreeSans12pt7b, col::dim);
    hints(c, shown == Phase::Work ? "Focus" : "Break", shown == Phase::Work ? "" : "Skip");
    holdHint(c, "hold A: menu   hold B: reset");
    return;
  }

  digits(c, fmtDuration(countUp ? el : remaining(now)), kCy, st_ == St::Paused ? col::dim : col::text);

  if (st_ == St::Paused) {
    text(c, "PAUSED", kCx, kRowSub - 20, &fonts::FreeSansBold12pt7b, col::amber);
  } else if (countUp) {
    uint8_t ratio = g_settings.flowRatio ? g_settings.flowRatio : 5;
    text(c, "break earned " + fmtDuration(max<uint32_t>(60000UL, el / ratio)), kCx, kRowSub - 20,
         &fonts::FreeSans12pt7b, col::text);
  } else {
    text(c, "ends " + clk::endsAt(remaining(now)), kCx, kRowSub - 20, &fonts::FreeSans12pt7b,
         col::text);
  }
  hints(c, st_ == St::Paused ? "Resume" : "Pause", countUp ? "Break" : "Skip");
  holdHint(c, "hold A: menu   hold B: reset");
}

uint32_t Focus::refreshMs(uint32_t now) const {
  if (st_ == St::Paused || st_ == St::Waiting) return untilBlink(now);
  if (st_ != St::Running) return 1000;
  if (flow_ && phase_ == Phase::Work) return untilTick(sw_.elapsed(now), false);
  return untilTick(remaining(now), true);
}

bool Focus::glance(uint32_t now, float& frac, uint16_t& color) const {
  if (st_ != St::Running && st_ != St::Paused) return false;
  color = phaseColor(phase_);
  if (flow_ && phase_ == Phase::Work) {
    frac = (float)(sw_.elapsed(now) % kFlowLapMs) / kFlowLapMs;
  } else {
    frac = durMs_ ? (float)remaining(now) / durMs_ : 0;
  }
  return true;
}

String Focus::status(uint32_t now) const {
  switch (st_) {
    case St::Setup: return flow_ ? "flow" : "pomodoro";
    case St::Paused: return "paused";
    case St::Waiting: return "waiting for you";
    default: break;
  }
  if (flow_ && phase_ == Phase::Work) return ui::fmtDuration(sw_.elapsed(now));
  return String(phaseName(phase_)) + " " + ui::fmtDuration(remaining(now));
}
