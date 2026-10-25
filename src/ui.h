#pragma once
#include <M5Unified.h>

// Drawing helpers for the 466x466 round AMOLED. Everything renders into one PSRAM canvas.
namespace ui {

constexpr int kSize = 466;
constexpr int kCx = kSize / 2;
constexpr int kCy = kSize / 2;
constexpr int kRingOuter = 230;
constexpr int kRingInner = 202;

// Layout rows (y centers) used by every mode so screens feel consistent.
constexpr int kRowClock = 62;
constexpr int kRowTitle = 112;
constexpr int kRowSub = 312;
constexpr int kRowHints = 362;
constexpr int kRowHold = 400;

String fmtDuration(uint32_t ms);  // "4:05", "12:34", "1:02:03"
String fmtShort(uint32_t ms);     // "45m", "1h 05m"

// Color helpers
uint16_t lerp(uint16_t a, uint16_t b, float t);
uint16_t urgency(float remainingFrac);  // green -> amber -> red
uint16_t scale(uint16_t c, float k);    // darken

// Arc in degrees, 0 = 12 o'clock, clockwise. Handles wrap past 360.
void arc(M5Canvas& c, float fromDeg, float toDeg, int r0, int r1, uint16_t color);
// Full-edge progress ring. frac = filled portion starting at 12 o'clock.
void ring(M5Canvas& c, float frac, uint16_t color, uint16_t trackColor = 0);

// Text
void text(M5Canvas& c, const String& s, int x, int y, const lgfx::IFont* font,
          uint16_t color, float size = 1.0f, textdatum_t datum = textdatum_t::middle_center);
void multiline(M5Canvas& c, const char* s, int y, const lgfx::IFont* font, uint16_t color,
               float size = 1.0f);
// 7-segment style digits, auto-shrunk to fit maxW.
void digits(M5Canvas& c, const String& s, int y, uint16_t color, int maxW = 320, float size = 2.2f);

// Button hints: [A] label  [B] label, plus a dim "hold" line under them.
void hints(M5Canvas& c, const char* a, const char* b);
void holdHint(M5Canvas& c, const char* s);

}  // namespace ui
