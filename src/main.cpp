// ADHD focus toolkit for the M5Stack StopWatch.
//   Visual Timer  - draining color ring for time blindness, with "ends at" time
//   Focus         - Pomodoro / Flowmodoro
//   Task Log      - one-press task-switch logging with daily totals
//   Check-in      - gentle hyperfocus interrupts while anything is running
//
// Global controls: hold KEY A (yellow) = back to menu. Everything keeps running in the
// background, and a finished timer pulls itself to the front.
//
// Power: the screen is redrawn only when something on it changes. After idling it dims
// to a minimal "glance" ring, then switches off. While dimmed/off the CPU light-sleeps
// between updates and wakes instantly on either key.

#include <M5Unified.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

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

constexpr uint32_t kCpuMhz = 80;
constexpr gpio_num_t kKeyPins[] = {GPIO_NUM_2, GPIO_NUM_1};  // KEY A, KEY B (active low)
constexpr uint32_t kCheckinFrameMs = 150;   // breathing animation
constexpr uint32_t kGlanceFrameMs = 1000;
constexpr uint32_t kDimSleepMaxMs = 500;    // touch is polled this often while dimmed
constexpr uint32_t kOffSleepMaxMs = 1000;
constexpr uint32_t kUsbCheckMs = 5000;

M5Canvas canvas(&M5.Display);
Checkin checkin;
TaskLog taskLog;
Menu menu(checkin);
VisualTimer visualTimer;
Focus focus;
SettingsMode settingsMode(taskLog);

Mode* const modes[] = {&menu, &visualTimer, &focus, &taskLog, &settingsMode};
static_assert(sizeof(modes) / sizeof(modes[0]) == (size_t)ModeId::Count, "mode table");

enum class Screen : uint8_t { On, Dim, Off };

ModeId active = ModeId::Menu;
Screen screen = Screen::On;
uint32_t lastInput = 0;
uint32_t dimmedAt = 0;
uint32_t nextDrawAt = 0;
bool needDraw = true;
bool usbPowered = false;
uint32_t lastUsbCheck = 0;

void wake(uint32_t now) {
  lastInput = now;
  if (screen == Screen::On) return;
  if (screen == Screen::Off) M5.Display.wakeup();
  M5.Display.setBrightness(brightnessValue());
  screen = Screen::On;
  needDraw = true;
}

void updateScreenState(uint32_t now) {
  if (screen == Screen::On && g_settings.dimAfterSec &&
      now - lastInput > g_settings.dimAfterSec * 1000UL) {
    screen = Screen::Dim;
    dimmedAt = now;
    M5.Display.setBrightness(cfg::kDimBrightness);
    needDraw = true;
  } else if (screen == Screen::Dim && g_settings.screenOffSec &&
             now - dimmedAt > g_settings.screenOffSec * 1000UL) {
    screen = Screen::Off;
    M5.Display.sleep();
  }
}

// Dimmed view: as few lit AMOLED pixels as possible. A thin progress ring for whatever
// is running, plus the time.
void renderGlance(uint32_t now) {
  canvas.fillScreen(col::bg);
  Mode* shown = &app::mode(active);
  float frac;
  uint16_t color;
  bool has = shown->glance(now, frac, color);
  for (int i = 0; !has && i < (int)ModeId::Count; ++i) {
    shown = modes[i];
    has = shown->glance(now, frac, color);
  }
  if (has) {
    ui::arc(canvas, 0, 360.0f * frac, ui::kRingOuter - 6, ui::kRingOuter, color);
    ui::text(canvas, shown->status(now), ui::kCx, ui::kCy + 40, &fonts::FreeSans9pt7b, col::dim);
  }
  ui::text(canvas, clk::now(), ui::kCx, ui::kCy, &fonts::FreeSans12pt7b, col::dim);
  canvas.pushSprite(0, 0);
}

void render(uint32_t now) {
  if (screen == Screen::Dim && !checkin.showing()) {
    renderGlance(now);
    nextDrawAt = now + kGlanceFrameMs;
    return;
  }
  canvas.fillScreen(col::bg);
  Mode& m = app::mode(active);
  if (checkin.showing()) {
    checkin.draw(canvas, now);
    nextDrawAt = now + kCheckinFrameMs;
  } else {
    m.draw(canvas, now);
    if (m.showClock()) {
      ui::text(canvas, clk::now(), ui::kCx, ui::kRowClock, &fonts::FreeSans9pt7b, col::dim);
    }
    nextDrawAt = now + m.refreshMs(now);
  }
  canvas.pushSprite(0, 0);
}

bool anyKeyDown() {
  for (auto pin : kKeyPins) {
    if (!gpio_get_level(pin)) return true;
  }
  return M5.Touch.getCount() > 0;
}

// Light sleep until the next redraw (or a cap), waking early on either key.
void lightSleep(uint32_t ms) {
  for (auto pin : kKeyPins) gpio_wakeup_enable(pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000ULL);
  esp_light_sleep_start();
  for (auto pin : kKeyPins) gpio_wakeup_disable(pin);
}

void idle(uint32_t now) {
  if (now - lastUsbCheck > kUsbCheckMs || !lastUsbCheck) {
    lastUsbCheck = now;
    usbPowered = M5.Power.getVBUSVoltage() > 4000;  // sleeping would drop the USB serial link
  }
  bool canSleep = g_settings.powerSaver && screen != Screen::On && !checkin.showing() &&
                  !usbPowered && !alerts::busy() && !anyKeyDown();
  if (!canSleep) {
    delay(screen == Screen::On ? 10 : 20);
    return;
  }
  uint32_t cap = screen == Screen::Off ? kOffSleepMaxMs : kDimSleepMaxMs;
  uint32_t ms = cap;
  if (screen == Screen::Dim && (int32_t)(nextDrawAt - now) > 0) ms = min(cap, nextDrawAt - now);
  if (ms >= 20) lightSleep(ms);
  else delay(ms);
}

}  // namespace

namespace app {

void go(ModeId id) {
  uint32_t now = millis();
  modes[(int)active]->leave(now);
  active = id;
  modes[(int)id]->enter(now);
  needDraw = true;
}

Mode& mode(ModeId id) { return *modes[(int)id]; }

}  // namespace app

void setup() {
  setCpuFrequencyMhz(kCpuMhz);

  auto cfg = M5.config();
  cfg.internal_imu = false;  // unused: leave the BMI270 in its low-power reset state
  cfg.internal_mic = false;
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
    bool wasAsleep = screen != Screen::On;
    wake(now);
    if (wasAsleep) in = Input();  // first press only wakes the screen
    needDraw = true;
  }

  bool busy = false;
  for (Mode* m : modes) {
    m->tick(now);
    busy |= m->busy();
  }
  bool checkinWasShowing = checkin.showing();
  checkin.tick(now, busy);
  if (checkin.showing() != checkinWasShowing) needDraw = true;

  // A finished timer jumps to the front.
  for (int i = 0; i < (int)ModeId::Count; ++i) {
    if (modes[i]->takeAttention()) {
      if ((int)active != i) app::go((ModeId)i);
      wake(now);
      needDraw = true;
    }
  }

  if (checkin.showing()) {
    wake(now);
    auto result = checkin.handle(in, now);
    if (result == Checkin::Result::SwitchTask) app::go(ModeId::TaskLog);
    if (result != Checkin::Result::None) needDraw = true;
  } else if (in.aHold && active != ModeId::Menu) {
    app::go(ModeId::Menu);
  } else {
    modes[(int)active]->handle(in, now);
  }

  alerts::update(now);
  updateScreenState(now);

  if (screen != Screen::Off && (needDraw || (int32_t)(now - nextDrawAt) >= 0)) {
    needDraw = false;
    render(now);
  }
  idle(now);
}
