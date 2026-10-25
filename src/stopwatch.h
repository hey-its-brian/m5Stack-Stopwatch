#pragma once
#include <cstdint>

// Pausable elapsed-time counter based on millis().
struct Stopwatch {
  uint32_t accum = 0;
  uint32_t startedAt = 0;
  bool running = false;

  void start(uint32_t now) {
    if (!running) {
      startedAt = now;
      running = true;
    }
  }
  void pause(uint32_t now) {
    if (running) {
      accum += now - startedAt;
      running = false;
    }
  }
  void reset() {
    accum = 0;
    running = false;
  }
  uint32_t elapsed(uint32_t now) const { return accum + (running ? now - startedAt : 0); }
};
