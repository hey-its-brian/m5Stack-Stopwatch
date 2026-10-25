# m5Stack-Stopwatch: ADHD Focus Toolkit

Firmware for the **M5Stack StopWatch** (SKU C152: ESP32-S3R8, 1.75" 466×466 round AMOLED,
two keys + touch, vibration motor, RTC). It combines four ADHD-friendly tools into one device.
Each tool keeps running in the background while you use the others.

| Tool | What it does |
|---|---|
| **Visual Timer** | The screen edge is a ring that drains and shifts green → amber → red. It shows when the timer **ends** as a clock time. You can hide the digits for a purely visual sense of time. It gives a soft buzz at 5 min and 1 min left. |
| **Focus** | **Pomodoro** (work/short/long cycles with round dots) or **Flowmodoro**: you work until *you* stop, and your break is work ÷ ratio. Phase changes wait for you, with a gentle nudge every minute. |
| **Task Log** | One press says what you're doing now. It tracks today's time per category (a donut around the edge), your current stint, how many **task switches** you made, and yesterday's totals. It resets at midnight via the RTC. |
| **Check-in** | Counts only while something is running. Every N minutes it shows a calm full-screen prompt (water, stretch, "is this what you meant to be doing?"). *On track*, *Snooze 10*, or *Switch task* (jumps to the Task Log). |

When a timer finishes, it brings itself to the front with sound and vibration, wherever you are.

## Controls

**KEY A** = yellow (upper left), **KEY B** = blue (upper right). The on-screen pills always show what A and B do right now.

| | Everywhere |
|---|---|
| Hold **A** | Back to menu (Settings: save & exit) |
| Hold **B** | Reset the current timer (Settings: previous item; Task Log: summary) |
| Any input while dimmed | Wakes the screen only (no accidental presses) |

| Screen | A | B | Touch |
|---|---|---|---|
| Menu | Open | Next | Tap a row to open it, swipe to scroll |
| Visual Timer (setup) | Start | Next preset (5…120 min) | Tap left −1 min / right +1 min |
| Visual Timer (running) | Pause / resume | Hide / show digits | Tap = hide/show digits |
| Focus (setup) | Start | Toggle Pomodoro / Flow | Tap = toggle |
| Focus (running) | Pause / resume | Skip phase (Flow: take your break) | |
| Focus (phase done) | Start next phase | Skip break | |
| Task Log | Start/stop, or confirm pick | Pick next category (armed for 4 s) | Tap = today's summary |
| Check-in | On track | Snooze 10 min | "Switch task" button |
| Settings | Change value | Next item | Tap left − / right + |

## Settings

Check-in interval (off/15–90 min), focus/short/long lengths, rounds per long break, flow
break ratio, volume, vibration (off/low/high), brightness, auto-dim, screen off, power saver,
12/24h clock, clock hour/minute adjust, and *Clear today's log* (press A twice). Settings and the task log persist across reboots.

On first boot the RTC is set from the firmware build time. Fine-tune it in Settings → Clock hour/minute.

## Battery life

- **Redraws only on change.** Each screen reports when it next changes, usually once a second, so the
  display isn't refreshed 30×/s for nothing.
- **Dim → glance → off.** After *Auto-dim* (default 60 s) the screen drops to a minimal "glance"
  view: a thin progress ring, the time, and what's running, so few AMOLED pixels are lit. After
  *Screen off* (default 60 s more) the panel sleeps. Alarms and check-ins turn it back on.
- **Light sleep** (*Power saver*, on by default). While dimmed or off, the CPU sleeps between
  updates and either key wakes it instantly. Touch is only checked every 0.5–1 s in this state,
  so **press a key to wake it**. Light sleep is skipped while on USB power so the serial link stays up.
- **80 MHz CPU** instead of 240 MHz.
- **Unused hardware off:** the IMU and microphone are never started, and the speaker amp is powered
  down 0.5 s after each sound.
- Wi-Fi and Bluetooth are never turned on.

If keys feel laggy waking from dim, or anything misbehaves after waking, set *Power saver* to Off
to confirm whether light sleep is the cause.

## Customizing

Edit `src/config.h`:
- `kCategories` / `kCategoryColors`: your task log categories (up to 8)
- `kCheckinPrompts`: the check-in messages
- `kTimerPresets`: visual timer presets

## Build & flash

Requires [PlatformIO](https://platformio.org/) (VS Code extension or CLI).

```bash
pio run -t upload     # build + flash over USB-C
pio device monitor    # serial log
```

If the upload doesn't start, retry. If it still fails, see the
[StopWatch docs](https://docs.m5stack.com/en/core/StopWatch) for entering download mode.

Uses [M5Unified](https://github.com/m5stack/M5Unified) 0.2.28 + M5GFX 0.2.35 (the first releases with
StopWatch support) on the [pioarduino](https://github.com/pioarduino/platform-espressif32) ESP32
platform (Arduino core 3.x). OPI-PSRAM is enabled in `platformio.ini`, which M5GFX requires for
correct AMOLED rendering.

## Layout

```
src/
  main.cpp              loop, mode switching, auto-dim, render
  config.h              categories, prompts, colors, presets
  settings.*            persisted settings (NVS)
  input.*               keys + touch -> Input
  alerts.*              non-blocking sound + vibration patterns
  clock.*               RTC wall clock, "ends at" times
  checkin.*             hyperfocus check-in overlay
  ui.*                  ring/arc/text helpers for the round screen
  modes/                menu, visual_timer, focus, task_log, settings_mode
```
