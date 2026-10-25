#pragma once
#include <cstdint>

// Non-blocking sound + vibration patterns. Call alerts::update() every loop.
namespace alerts {
void update(uint32_t now);
void stop();
bool busy();  // a pattern is playing or the speaker is still powered

void click();    // UI feedback
void nudge();    // soft "heads up" (5 / 1 minute warnings)
void alarm();    // timer finished
void phase();    // pomodoro phase change
void checkin();  // gentle hyperfocus check-in
}  // namespace alerts
