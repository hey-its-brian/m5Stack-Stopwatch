#pragma once
#include <cstdint>

// One frame of user input. KEY A = yellow (upper left), KEY B = blue (upper right).
struct Input {
  bool a = false, b = false;          // short click
  bool aHold = false, bHold = false;  // long press (fires once)
  bool tap = false;
  int16_t tx = 0, ty = 0;
  bool flickUp = false, flickDown = false;

  bool any() const { return a || b || aHold || bHold || tap || flickUp || flickDown; }
  bool tapLeft() const;   // tap on the left half of the screen
  bool tapRight() const;
};

void inputBegin();
Input readInput();
