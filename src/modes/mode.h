#pragma once
#include <M5Unified.h>

#include "../input.h"

// Milliseconds until the next half-second, for blinking elements.
inline uint32_t untilBlink(uint32_t now) { return 500 - now % 500 + 1; }
// Milliseconds until a displayed seconds counter changes.
inline uint32_t untilTick(uint32_t ms, bool countingDown) {
  return (countingDown ? ms % 1000 : 1000 - ms % 1000) + 1;
}

// A screen/feature. Every mode is ticked every loop (so timers keep running in the
// background); only the active one receives input and draws.
class Mode {
 public:
  virtual ~Mode() = default;
  virtual const char* title() const = 0;
  virtual uint16_t accent() const = 0;

  virtual void enter(uint32_t now) {}
  virtual void leave(uint32_t now) {}
  virtual void tick(uint32_t now) {}
  virtual void handle(const Input& in, uint32_t now) = 0;
  virtual void draw(M5Canvas& c, uint32_t now) = 0;

  // True while something is actively being timed (drives hyperfocus check-ins).
  virtual bool busy() const { return false; }
  // One-line status for the menu.
  virtual String status(uint32_t now) const { return String(); }
  // Whether the small clock should be drawn at the top.
  virtual bool showClock() const { return true; }
  // How long until the screen next needs redrawing (nothing changes in between).
  virtual uint32_t refreshMs(uint32_t now) const { return 1000; }
  // Minimal ring for the dimmed "glance" screen. Return false if nothing to show.
  virtual bool glance(uint32_t now, float& frac, uint16_t& color) const { return false; }

  // Raised when the mode needs the user (alarm); the app switches to it.
  bool takeAttention() {
    bool a = attention_;
    attention_ = false;
    return a;
  }

 protected:
  bool attention_ = false;
};
