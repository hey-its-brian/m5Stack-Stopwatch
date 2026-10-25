#pragma once
#include <Arduino.h>

// Wall clock backed by the RX8130 RTC. Reads are cached and extrapolated with millis().
namespace clk {
void begin();                      // seeds the RTC from build time if it looks unset
uint32_t secondsOfDay();           // 0..86399
uint32_t dayKey();                 // YYYYMMDD
String format(uint32_t secOfDay);  // "3:45 PM" or "15:45" per settings
String now();
String endsAt(uint32_t msFromNow);
void adjust(int32_t deltaSeconds); // nudges the RTC (used by Settings)
}  // namespace clk
