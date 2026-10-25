// ADHD focus toolkit for the M5Stack StopWatch.
//   Visual Timer  - draining color ring for time blindness, with "ends at" time
//   Focus         - Pomodoro / Flowmodoro
//   Task Log      - one-press task-switch logging with daily totals
//   Check-in      - gentle hyperfocus interrupts while anything is running
//
// Global controls: hold KEY A (yellow) = back to menu. Everything keeps running in the
// background, and a finished timer pulls itself to the front.

#include <M5Unified.h>

#include "alerts.h"
#include "app.h"
#include "checkin.h"
#include "clock.h"
#include "config.h"
#include "input.h"
#include "modes/focus.h"
#include "modes/menu.h"
#include "modes/settings_mode.h"
#include "modes/task_log.h"
#include "modes/visual_timer.h"
#include "settings.h"
#include "ui.h"

namespace {

M5Canvas canvas(&M5.Display);
Checkin checkin;
TaskLog taskLog;
Menu menu(checkin);
VisualTimer visualTimer;
Focus focus;
SettingsMode settingsMode(taskLog);

Mode* const modes[] = {&menu, &visualTimer, &focus, &taskLog, &settingsMode};
static_assert(sizeof(modes) / sizeof(modes[0]) == (size_t)ModeId::Count, "mode table");

ModeId active = ModeId::Menu;
uint32_t lastInput = 0;
uint32_t lastDraw = 0;
bool dimmed = false;

void wake(uint32_t now) {
  lastInput = now;
  if (dimmed) {
    dimmed = false;
    M5.Display.setBrightness(brightnessValue());
  }
}

void render(uint32_t now) {
  canvas.fillScreen(col::bg);
  if (checkin.showing()) {
    checkin.draw(canvas, now);
  } else {
    Mode& m = app::mode(active);
    m.draw(canvas, now);
    if (m.showClock()) {
      ui::text(canvas, clk::now(), ui::kCx, ui::kRowClock, &fonts::FreeSans9pt7b, col::dim);
    }
  }
  canvas.pushSprite(0, 0);
}

}  // namespace

namespace app {

void go(ModeId id) {
  uint32_t now = millis();
  modes[(int)active]->leave(now);
  active = id;
  modes[(int)id]->enter(now);
}

Mode& mode(ModeId id) { return *modes[(int)id]; }

}  // namespace app

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  randomSeed(esp_random());

  loadSettings();
  applySettings();
  inputBegin();
  clk::begin();
  taskLog.begin();

  canvas.setPsram(true);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(M5.Display.width(), M5.Display.height())) {
    canvas.setColorDepth(8);  // fallback if PSRAM is unavailable
    canvas.createSprite(M5.Display.width(), M5.Display.height());
  }
  lastInput = millis();
}

void loop() {
  M5.update();
  uint32_t now = millis();
  Input in = readInput();

  if (in.any()) {
    bool wasDimmed = dimmed;
    wake(now);
    if (wasDimmed) in = Input();  // first press only wakes the screen
  }

  bool busy = false;
  for (Mode* m : modes) {
    m->tick(now);
    busy |= m->busy();
  }
  checkin.tick(now, busy);

  // A finished timer jumps to the front.
  for (int i = 0; i < (int)ModeId::Count; ++i) {
    if (modes[i]->takeAttention()) {
      if ((int)active != i) app::go((ModeId)i);
      wake(now);
    }
  }

  if (checkin.showing()) {
    wake(now);
    if (checkin.handle(in, now) == Checkin::Result::SwitchTask) app::go(ModeId::TaskLog);
  } else if (in.aHold && active != ModeId::Menu) {
    app::go(ModeId::Menu);
  } else {
    modes[(int)active]->handle(in, now);
  }

  alerts::update(now);

  if (g_settings.dimAfterSec && !dimmed && now - lastInput > g_settings.dimAfterSec * 1000UL) {
    dimmed = true;
    M5.Display.setBrightness(cfg::kDimBrightness);
  }

  // ~30 fps normally, 2 fps while dimmed to save battery.
  if (now - lastDraw >= (dimmed ? 500u : 33u)) {
    lastDraw = now;
    render(now);
  }
  delay(1);
}
