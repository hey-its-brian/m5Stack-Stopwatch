#pragma once
#include <M5Unified.h>

#include "input.h"
#include "stopwatch.h"

// Hyperfocus check-in. Counts time only while something is being timed/tracked, then
// interrupts with a gentle full-screen prompt.
class Checkin {
 public:
  enum class Result : uint8_t { None, Ok, Snoozed, SwitchTask };

  void tick(uint32_t now, bool busy);
  bool showing() const { return showing_; }
  Result handle(const Input& in, uint32_t now);
  void draw(M5Canvas& c, uint32_t now);
  // Minutes until the next check-in, or -1 if off / not counting.
  int32_t minutesLeft(uint32_t now) const;

 private:
  uint32_t dueMs() const;
  void dismiss();

  Stopwatch sw_;
  bool showing_ = false;
  uint32_t snoozeDue_ = 0;  // overrides the interval when non-zero
  uint32_t shownAt_ = 0, lastChime_ = 0;
  uint32_t ranFor_ = 0;
  uint8_t chimes_ = 0;
  uint8_t prompt_ = 0;
};
