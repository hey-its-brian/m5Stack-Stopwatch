#pragma once
#include "mode.h"

class TaskLog;

// Scroll-wheel settings list. B = next item, A = change value, tap left/right = -/+.
class SettingsMode : public Mode {
 public:
  explicit SettingsMode(TaskLog& log) : log_(log) {}
  const char* title() const override { return "Settings"; }
  uint16_t accent() const override;
  void enter(uint32_t now) override;
  void leave(uint32_t now) override;
  void handle(const Input& in, uint32_t now) override;
  void draw(M5Canvas& c, uint32_t now) override;
  String status(uint32_t now) const override;

 private:
  void change(int dir, uint32_t now);
  String value(int item, uint32_t now) const;

  TaskLog& log_;
  int item_ = 0;
  bool changed_ = false;
  uint32_t confirmAt_ = 0;  // "clear log" needs a second press
};
