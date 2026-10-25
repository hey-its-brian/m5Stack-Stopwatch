#include "ui.h"

#include "config.h"

namespace ui {

String fmtDuration(uint32_t ms) {
  uint32_t s = ms / 1000;
  char buf[16];
  if (s >= 3600) {
    snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", (unsigned long)(s / 3600),
             (unsigned long)((s / 60) % 60), (unsigned long)(s % 60));
  } else {
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  }
  return String(buf);
}

String fmtShort(uint32_t ms) {
  uint32_t m = ms / 60000;
  char buf[16];
  if (m >= 60) {
    snprintf(buf, sizeof(buf), "%luh %02lum", (unsigned long)(m / 60), (unsigned long)(m % 60));
  } else {
    snprintf(buf, sizeof(buf), "%lum", (unsigned long)m);
  }
  return String(buf);
}

uint16_t lerp(uint16_t a, uint16_t b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  int r = ar + (br - ar) * t, g = ag + (bg - ag) * t, bl = ab + (bb - ab) * t;
  return (r << 11) | (g << 5) | bl;
}

uint16_t urgency(float f) {
  if (f > 0.5f) return lerp(col::amber, col::green, (f - 0.5f) / 0.5f);
  if (f > 0.2f) return lerp(col::red, col::amber, (f - 0.2f) / 0.3f);
  return col::red;
}

uint16_t scale(uint16_t c, float k) { return lerp(0, c, k); }

void arc(M5Canvas& c, float from, float to, int r0, int r1, uint16_t color) {
  if (to <= from) return;
  if (to - from >= 360.0f) {
    c.fillArc(kCx, kCy, r0, r1, 0, 360, color);
    return;
  }
  // LovyanGFX: 0 deg = 3 o'clock. Shift so 0 = 12 o'clock.
  float a = from + 270.0f, b = to + 270.0f;
  while (a >= 360.0f) { a -= 360.0f; b -= 360.0f; }
  if (b <= 360.0f) {
    c.fillArc(kCx, kCy, r0, r1, a, b, color);
  } else {
    c.fillArc(kCx, kCy, r0, r1, a, 360.0f, color);
    c.fillArc(kCx, kCy, r0, r1, 0.0f, b - 360.0f, color);
  }
}

void ring(M5Canvas& c, float frac, uint16_t color, uint16_t trackColor) {
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  c.fillArc(kCx, kCy, kRingInner, kRingOuter, 0, 360, trackColor ? trackColor : col::track);
  if (frac > 0.001f) {
    arc(c, 0, 360.0f * frac, kRingInner, kRingOuter, color);
    // Rounded leading edge.
    float rad = (360.0f * frac - 90.0f) * DEG_TO_RAD;
    int rm = (kRingInner + kRingOuter) / 2, rr = (kRingOuter - kRingInner) / 2;
    c.fillCircle(kCx + cosf(rad) * rm, kCy + sinf(rad) * rm, rr, color);
    c.fillCircle(kCx, kCy - rm, rr, color);
  }
}

void text(M5Canvas& c, const String& s, int x, int y, const lgfx::IFont* font, uint16_t color,
          float size, textdatum_t datum) {
  c.setFont(font);
  c.setTextSize(size);
  c.setTextDatum(datum);
  c.setTextColor(color);
  c.drawString(s, x, y);
}

void multiline(M5Canvas& c, const char* s, int y, const lgfx::IFont* font, uint16_t color,
               float size) {
  c.setFont(font);
  c.setTextSize(size);
  int lh = c.fontHeight() + 6;
  int lines = 1;
  for (const char* p = s; *p; ++p) lines += *p == '\n';
  int top = y - (lines - 1) * lh / 2;
  String all(s);
  int start = 0, line = 0;
  while (start <= (int)all.length()) {
    int nl = all.indexOf('\n', start);
    if (nl < 0) nl = all.length();
    text(c, all.substring(start, nl), kCx, top + line * lh, font, color, size);
    start = nl + 1;
    ++line;
  }
}

void digits(M5Canvas& c, const String& s, int y, uint16_t color, int maxW, float size) {
  c.setFont(&fonts::Font7);
  c.setTextSize(size);
  int w = c.textWidth(s);
  if (w > maxW) size *= (float)maxW / w;
  text(c, s, kCx, y, &fonts::Font7, color, size);
}

void hints(M5Canvas& c, const char* a, const char* b) {
  const int y = kRowHints, h = 34, gap = 10;
  c.setFont(&fonts::FreeSansBold9pt7b);
  c.setTextSize(1);
  bool both = a && *a && b && *b;
  auto pill = [&](const char* key, const char* label, uint16_t color, bool left) {
    if (!label || !*label) return;
    c.setFont(&fonts::FreeSansBold9pt7b);
    c.setTextSize(1);
    int w = c.textWidth(label) + 46;
    int x = !both ? kCx - w / 2 : (left ? kCx - gap / 2 - w : kCx + gap / 2);
    c.drawRoundRect(x, y - h / 2, w, h, h / 2, color);
    c.fillCircle(x + h / 2, y, h / 2 - 5, color);
    text(c, key, x + h / 2, y + 1, &fonts::FreeSansBold9pt7b, col::bg);
    text(c, label, x + h + 4, y + 1, &fonts::FreeSansBold9pt7b, col::text, 1.0f,
         textdatum_t::middle_left);
  };
  pill("A", a, col::keyA, true);
  pill("B", b, col::keyB, false);
}

void holdHint(M5Canvas& c, const char* s) { text(c, s, kCx, kRowHold, &fonts::FreeSans9pt7b, col::dim); }

}  // namespace ui
