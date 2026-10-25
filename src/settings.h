#pragma once
#include <cstdint>

struct Settings {
  uint16_t visualMinutes  = 25;
  uint8_t  workMin        = 25;
  uint8_t  shortBreakMin  = 5;
  uint8_t  longBreakMin   = 15;
  uint8_t  roundsPerLong  = 4;
  uint8_t  flowRatio      = 5;    // flowmodoro break = work / ratio
  uint8_t  checkinMin     = 45;   // 0 = off
  uint8_t  volume         = 3;    // 0..5
  uint8_t  vibration      = 2;    // 0 off, 1 low, 2 high
  uint8_t  brightness     = 3;    // 1..5
  uint8_t  dimAfterSec    = 60;   // 0 = never
  bool     clock24h       = false;
};

extern Settings g_settings;

void loadSettings();
void saveSettings();
void applySettings();  // push brightness/volume to hardware

uint8_t brightnessValue();  // 0..255 for the panel
