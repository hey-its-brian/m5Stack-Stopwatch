#pragma once
#include <cstdint>

// Build an RGB565 color at compile time.
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

namespace col {
constexpr uint16_t bg      = rgb(0, 0, 0);
constexpr uint16_t text    = rgb(235, 235, 235);
constexpr uint16_t dim     = rgb(110, 110, 110);
constexpr uint16_t track   = rgb(28, 28, 32);
constexpr uint16_t keyA    = rgb(255, 205, 40);   // yellow button, upper left
constexpr uint16_t keyB    = rgb(60, 140, 255);   // blue button, upper right
constexpr uint16_t green   = rgb(60, 220, 110);
constexpr uint16_t amber   = rgb(255, 170, 30);
constexpr uint16_t red     = rgb(255, 60, 60);
constexpr uint16_t tomato  = rgb(255, 90, 60);
constexpr uint16_t cyan    = rgb(40, 210, 230);
constexpr uint16_t violet  = rgb(170, 110, 255);
constexpr uint16_t teal    = rgb(30, 200, 170);
}  // namespace col

namespace cfg {

// Task logger categories. Edit freely (up to 8); colors line up by index.
constexpr const char* kCategories[] = {
  "Deep Work", "Admin", "Meetings", "Chores", "Break", "Distracted",
};
constexpr uint16_t kCategoryColors[] = {
  col::violet, col::keyB, col::cyan, col::amber, col::green, col::red,
};
constexpr int kNumCategories = sizeof(kCategories) / sizeof(kCategories[0]);
static_assert(kNumCategories <= 8, "max 8 categories");
static_assert(sizeof(kCategoryColors) / sizeof(kCategoryColors[0]) == kNumCategories,
              "one color per category");

// Hyperfocus check-in prompts, one is picked at random. Use '\n' for line breaks.
constexpr const char* kCheckinPrompts[] = {
  "Still doing what\nyou meant to?",
  "Drink some\nwater",
  "Stand up\n& stretch",
  "Drop your\nshoulders",
  "Eaten anything\nlately?",
  "Bathroom\nbreak?",
  "Is this the most\nimportant thing?",
  "Look at something\nfar away",
};
constexpr int kNumCheckinPrompts = sizeof(kCheckinPrompts) / sizeof(kCheckinPrompts[0]);

// Visual timer presets cycled with KEY B (minutes).
constexpr uint16_t kTimerPresets[] = {5, 10, 15, 20, 25, 30, 45, 60, 90, 120};
constexpr int kNumTimerPresets = sizeof(kTimerPresets) / sizeof(kTimerPresets[0]);

constexpr uint32_t kSnoozeMs     = 10 * 60 * 1000UL;
constexpr uint32_t kHoldMs       = 700;
constexpr uint32_t kDimBrightness = 12;

}  // namespace cfg
