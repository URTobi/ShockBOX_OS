#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include "config.h"

struct Settings {
  uint8_t  freq;            // 1..100 Hz
  float    shockDuration;   // 0.1..10.0 s (Shocktime)
  uint8_t  pulseDuty;       // 1..50 % (wird durch Scrambler-Speed begrenzt)
  uint16_t delayMake;
  uint16_t delayBreak;
  float    bbmDelay;        // Break-before-Make in ms
  uint16_t scramblerSpeedUs; // Schaltzeit des langsamsten OptoMOS in µs (begrenzt Duty)
};

// Eigener EEPROM-Block
struct EncoderSettings {
  uint16_t stableUs;
  uint16_t lockoutMs;
  uint8_t stepsPerClick;
  uint16_t debounceMs;
  uint16_t longMs;
};

enum PauseMode : uint8_t { PAUSE_DUMMY = 0, PAUSE_EXTERNAL = 1 };
extern PauseMode pauseMode;

extern Settings settings;
extern EncoderSettings encoderSettings;
extern const EncoderSettings defaultEncoderSettings;

void settingsLoad();
void settingsSave();
void settingsUpdateDerived();
void encoderSettingsValidate();

// Hilfsfunktion: maximale erlaubte Duty in % basierend auf Scrambler-Speed
uint8_t settingsMaxDuty();

#endif
