#pragma once
#include "../stopwatch.h"
#include "mode.h"

// Pomodoro (fixed work/break cycles) and Flowmodoro (work until you stop; the break
// you earn is work / ratio). Phase changes wait for you to press start, and re-nudge
// if you don't.
class Focus : public Mode {
 public:
  const char* title() const override { return "Focus"; }
  uint16_t accent() const override;
  void tick(uint32_t now) override;
  void handle(const Input& in, uint32_t now) override;
  void draw(M5Canvas& c, uint32_t now) override;
  bool busy() const override { return st_ == St::Running; }
  String status(uint32_t now) const override;
  uint32_t refreshMs(uint32_t now) const override;
  bool glance(uint32_t now, float& frac, uint16_t& color) const override;

 private:
  enum class St : uint8_t { Setup, Running, Paused, Waiting };
  enum class Phase : uint8_t { Work, Short, Long };

  void startPhase(Phase p, uint32_t now);
  void finishPhase(uint32_t now);
  void takeFlowBreak(uint32_t now);
  void reset();
  uint32_t phaseMs(Phase p) const;
  uint32_t remaining(uint32_t now) const;
  uint16_t phaseColor(Phase p) const;
  const char* phaseName(Phase p) const;

  St st_ = St::Setup;
  Phase phase_ = Phase::Work;
  Phase next_ = Phase::Work;
  bool flow_ = false;
  Stopwatch sw_;
  uint32_t durMs_ = 0;  // 0 = count up (flow work)
  uint32_t flowBreakMs_ = 0;
  uint16_t sessions_ = 0;  // completed work sessions
  uint32_t focusedMs_ = 0;  // total work time this run
  uint32_t lastNag_ = 0;
  uint8_t nags_ = 0;
};
