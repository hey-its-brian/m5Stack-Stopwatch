#include "settings.h"

#include <M5Unified.h>
#include <Preferences.h>

Settings g_settings;

namespace {
constexpr uint8_t kVersion = 1;
constexpr uint8_t kVolumeLevels[] = {0, 40, 80, 130, 190, 255};
constexpr uint8_t kBrightLevels[] = {0, 30, 70, 120, 180, 255};
}  // namespace

void loadSettings() {
  Preferences p;
  if (!p.begin("focus", true)) return;
  size_t len = p.getBytesLength("cfg");
  if (p.getUChar("ver", 0) == kVersion && len > 0 && len <= sizeof(Settings)) {
    p.getBytes("cfg", &g_settings, len);  // shorter (older) saves keep defaults for new fields
  }
  p.end();
}

void saveSettings() {
  Preferences p;
  if (!p.begin("focus", false)) return;
  p.putUChar("ver", kVersion);
  p.putBytes("cfg", &g_settings, sizeof(Settings));
  p.end();
}

uint8_t brightnessValue() {
  uint8_t i = g_settings.brightness;
  if (i < 1) i = 1;
  if (i > 5) i = 5;
  return kBrightLevels[i];
}

void applySettings() {
  M5.Display.setBrightness(brightnessValue());
  uint8_t v = g_settings.volume > 5 ? 5 : g_settings.volume;
  M5.Speaker.setVolume(kVolumeLevels[v]);
}
