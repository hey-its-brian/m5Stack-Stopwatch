#include "input.h"

#include <M5Unified.h>

#include "config.h"

bool Input::tapLeft() const { return tap && tx < M5.Display.width() / 2; }
bool Input::tapRight() const { return tap && tx >= M5.Display.width() / 2; }

void inputBegin() {
  M5.BtnA.setHoldThresh(cfg::kHoldMs);
  M5.BtnB.setHoldThresh(cfg::kHoldMs);
  M5.Touch.setFlickThresh(40);
}

Input readInput() {
  Input in;
  in.a = M5.BtnA.wasClicked();
  in.b = M5.BtnB.wasClicked();
  in.aHold = M5.BtnA.wasHold();
  in.bHold = M5.BtnB.wasHold();

  if (M5.Touch.isEnabled() && M5.Touch.getCount()) {
    auto t = M5.Touch.getDetail();
    if (t.wasClicked()) {
      in.tap = true;
      in.tx = t.x;
      in.ty = t.y;
    } else if (t.wasFlicked()) {
      int dy = t.distanceY();
      if (abs(dy) > abs(t.distanceX())) {
        in.flickUp = dy < 0;
        in.flickDown = dy > 0;
      }
    }
  }
  return in;
}
