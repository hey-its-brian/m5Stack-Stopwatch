#include "menu.h"

#include "../app.h"
#include "../checkin.h"
#include "../clock.h"
#include "../config.h"
#include "../ui.h"

namespace {
constexpr ModeId kItems[] = {ModeId::Visual, ModeId::Focus, ModeId::TaskLog, ModeId::Settings};
constexpr int kNumItems = sizeof(kItems) / sizeof(kItems[0]);
constexpr int kRowTop = 180, kRowStep = 56, kRowW = 340, kRowH = 46;
}  // namespace

uint16_t Menu::accent() const { return col::text; }

void Menu::handle(const Input& in, uint32_t) {
  if (in.b || in.flickUp) cursor_ = (cursor_ + 1) % kNumItems;
  else if (in.flickDown) cursor_ = (cursor_ + kNumItems - 1) % kNumItems;
  else if (in.a) app::go(kItems[cursor_]);
  else if (in.tap) {
    for (int i = 0; i < kNumItems; ++i) {
      int y = kRowTop + i * kRowStep;
      if (abs(in.ty - y) <= kRowH / 2 && abs(in.tx - ui::kCx) <= kRowW / 2) {
        cursor_ = i;
        app::go(kItems[i]);
      }
    }
  }
}

void Menu::draw(M5Canvas& c, uint32_t now) {
  using namespace ui;
  text(c, clk::now(), kCx, 92, &fonts::FreeSansBold24pt7b, col::text);

  int32_t bat = M5.Power.getBatteryLevel();
  if (bat >= 0) {
    uint16_t bc = bat > 30 ? col::dim : (bat > 15 ? col::amber : col::red);
    text(c, String(bat) + "%" + (M5.Power.isCharging() == m5::Power_Class::is_charging ? " +" : ""),
         kCx, 132, &fonts::FreeSans9pt7b, bc);
  }

  for (int i = 0; i < kNumItems; ++i) {
    Mode& m = app::mode(kItems[i]);
    int y = kRowTop + i * kRowStep, x = kCx - kRowW / 2;
    bool sel = i == cursor_;
    uint16_t ac = m.accent();
    if (sel) c.fillRoundRect(x, y - kRowH / 2, kRowW, kRowH, kRowH / 2, scale(ac, 0.25f));
    c.drawRoundRect(x, y - kRowH / 2, kRowW, kRowH, kRowH / 2, sel ? ac : col::track);
    c.fillCircle(x + 26, y, 7, m.busy() ? ac : scale(ac, 0.4f));
    text(c, m.title(), x + 44, y + 1, &fonts::FreeSansBold12pt7b, sel ? col::text : col::dim, 1.0f,
         textdatum_t::middle_left);
    text(c, m.status(now), x + kRowW - 22, y + 1, &fonts::FreeSans9pt7b, sel ? col::text : col::dim,
         1.0f, textdatum_t::middle_right);
  }

  text(c, "A open    B next", kCx, 394, &fonts::FreeSans9pt7b, col::dim);
  int32_t left = checkin_.minutesLeft(now);
  if (left >= 0) {
    text(c, "check-in in " + String(left) + " min", kCx, 420, &fonts::FreeSans9pt7b, col::teal);
  }
}
