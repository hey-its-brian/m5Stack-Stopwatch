#include "alerts.h"

#include <M5Unified.h>

#include "settings.h"

namespace alerts {
namespace {

struct Step {
  uint16_t freq;     // 0 = silent
  uint16_t ms;
  uint8_t vibe;      // 0 = motor off for this step
};

constexpr int kMaxSteps = 16;
Step queue_[kMaxSteps];
int len_ = 0;
int idx_ = 0;
uint32_t nextAt_ = 0;
bool vibing_ = false;
uint32_t quietSince_ = 0;  // when the last pattern finished

constexpr uint32_t kSpeakerOffDelayMs = 500;

uint8_t vibeLevel(uint8_t want) {
  switch (g_settings.vibration) {
    case 0: return 0;
    case 1: return want ? 140 : 0;
    default: return want ? 255 : 0;
  }
}

void play(std::initializer_list<Step> steps) {
  len_ = 0;
  for (const auto& s : steps) {
    if (len_ < kMaxSteps) queue_[len_++] = s;
  }
  idx_ = 0;
  nextAt_ = 0;
}

}  // namespace

void update(uint32_t now) {
  if (idx_ >= len_) {
    if (vibing_) {
      M5.Power.setVibration(0);
      vibing_ = false;
    }
    if (!quietSince_) quietSince_ = now;
    // Power the codec/amp down between sounds; tone() restarts it on demand.
    if (M5.Speaker.isRunning() && !M5.Speaker.isPlaying() && now - quietSince_ > kSpeakerOffDelayMs) {
      M5.Speaker.end();
    }
    return;
  }
  quietSince_ = 0;
  if (nextAt_ && (int32_t)(now - nextAt_) < 0) return;

  const Step& s = queue_[idx_++];
  if (s.freq && g_settings.volume) M5.Speaker.tone(s.freq, s.ms);
  uint8_t v = vibeLevel(s.vibe);
  if (v || vibing_) {
    M5.Power.setVibration(v);
    vibing_ = v != 0;
  }
  nextAt_ = now + s.ms;
}

void stop() {
  len_ = idx_ = 0;
  M5.Speaker.stop();
  M5.Power.setVibration(0);
  vibing_ = false;
}

bool busy() { return idx_ < len_ || vibing_ || M5.Speaker.isRunning(); }

void click() { play({{2200, 25, 0}}); }

void nudge() { play({{880, 120, 1}, {0, 60, 0}}); }

void alarm() {
  play({{988, 140, 1}, {0, 60, 0}, {1319, 140, 1}, {0, 60, 0}, {1568, 260, 1},
        {0, 400, 0}, {988, 140, 1}, {0, 60, 0}, {1319, 140, 1}, {0, 60, 0}, {1568, 260, 1}});
}

void phase() { play({{784, 160, 1}, {0, 80, 0}, {1175, 240, 1}}); }

void checkin() { play({{660, 220, 1}, {0, 120, 0}, {880, 320, 0}}); }

}  // namespace alerts
