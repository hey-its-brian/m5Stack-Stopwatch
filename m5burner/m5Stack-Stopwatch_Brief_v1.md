# M5Burner Listing: ADHD Focus Toolkit

Paste these into **M5Burner → USER CUSTOM → Publish** (log in with your M5Stack community account first).

| Field | Value |
|---|---|
| **Name** | ADHD Focus Toolkit |
| **Version** | v1.0.0 |
| **Device** | StopWatch |
| **GitHub** | https://github.com/hey-its-brian/m5stack-stopwatch |
| **FirmWare** | `ADHD-Focus-Toolkit_StopWatch_v1.0.0.bin` (merged image, flash at 0x0) |
| **Cover** | `ADHD-Focus-Toolkit_Cover_v1.png` (800×800) |

## Description (short)

Focus tools for ADHD brains: a color-draining visual timer for time blindness, Pomodoro/Flowmodoro, one-press task-switch logging, and gentle hyperfocus check-ins. They all run at once in the background.

## Description (full)

ADHD Focus Toolkit turns the StopWatch into a focus companion. Four tools run together in the background:

• Visual Timer: the screen edge drains and shifts green → amber → red, and it shows the clock time it ends. You can hide the digits for a pure "feel" of time. It gives a soft buzz at 5 min and 1 min left.
• Focus: classic Pomodoro, or Flowmodoro (work until you stop, earn work ÷ 5 as a break). Phase changes wait for you and nudge gently.
• Task Log: one press says what you're doing now. It shows today's time per category as a ring, your current stint, how many times you switched tasks, and yesterday's totals.
• Check-in: while anything is running, a calm prompt every 45 min ("drink water", "is this what you meant to be doing?"). On track, snooze, or switch task.

Controls: KEY A (yellow) = start/pause/select, KEY B (blue) = next/skip. Hold A = menu. Finished timers jump to the front with sound and vibration.

Battery-friendly: redraws only on change, dims to a minimal glance ring, turns the screen off, and light-sleeps while idle. Press a key to wake.

Tip: set the clock in Settings → Clock hour / Clock minute after flashing.

## Before you publish

- [ ] **Make the GitHub repo public**, or leave the GitHub field blank. A private link won't open for others.
- [ ] **Merge `claude/adhd-focus-firmware` into `main`** so the link shows this code. The `main` branch currently has only the README.
- [ ] **Flash and test it on your own StopWatch first.** This binary has been compiled but not run on hardware.
- [ ] **Clock:** the binary was built in a UTC environment. On a device whose RTC is unset, the clock starts at the build time in UTC. The description already tells users to set it in Settings.
- [ ] Optional: rebuild locally (`pio run`) so the seeded clock matches your build time, then use `.pio/build/m5stack-stopwatch/firmware.factory.bin`.

## Firmware file details

- Merged image layout: bootloader `0x0`, partitions `0x8000`, boot_app0 `0xE000`, app `0x10000`
- Size: 761,088 bytes
- SHA-256: `038f17cb3983148bb0d4316a32327e7527e8de1111b852e79e7670668c357443`
- Built with: pioarduino (Arduino-ESP32 3.3.12), M5Unified 0.2.28, M5GFX 0.2.35
- To flash manually: `esptool.py --chip esp32s3 write_flash 0x0 ADHD-Focus-Toolkit_StopWatch_v1.0.0.bin`
