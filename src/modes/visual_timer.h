#pragma once
#include "../stopwatch.h"
#include "mode.h"

// Time-blindness timer: the whole screen edge is a ring that drains and shifts
// green -> amber -> red. Digits can be hidden for a purely visual sense of time.
class VisualTimer : public Mode {
 public:
  const char* title() const override { return "Visual Timer"; }
  uint16_t accent() const override;
  void tick(uint32_t now) override;
  void handle(const Input& in, uint32_t now) override;
  void draw(M5Canvas& c, uint32_t now) override;
  bool busy() const override { return st_ == St::Running; }
  String status(uint32_t now) const override;
  uint32_t refreshMs(uint32_t now) const override;
  bool glance(uint32_t now, float& frac, uint16_t& color) const override;

 private:
  enum class St : uint8_t { Setup, Running, Paused, Done };

  uint32_t remaining(uint32_t now) const;
  void start(uint32_t now);

  St st_ = St::Setup;
  Stopwatch sw_;
  uint16_t minutes_ = 25;
  uint32_t durMs_ = 0;
  bool showDigits_ = true;
  bool warned5_ = false, warned1_ = false;
  bool loaded_ = false;
  uint32_t lastNag_ = 0;
  uint8_t nags_ = 0;
};
