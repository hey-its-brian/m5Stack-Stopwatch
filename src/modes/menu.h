#pragma once
#include "mode.h"

class Checkin;

class Menu : public Mode {
 public:
  explicit Menu(Checkin& checkin) : checkin_(checkin) {}
  const char* title() const override { return "Menu"; }
  uint16_t accent() const override;
  void handle(const Input& in, uint32_t now) override;
  void draw(M5Canvas& c, uint32_t now) override;
  bool showClock() const override { return false; }

 private:
  Checkin& checkin_;
  int cursor_ = 0;
};
