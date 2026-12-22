#include "settings.h"
#include <EEPROM.h>
#include <math.h>

Settings settings;
PauseMode pauseMode = PAUSE_DUMMY;
EncoderSettings encoderSettings;
const EncoderSettings defaultEncoderSettings = {1200, 8, 4, 30, 700};

static const int EEPROM_ADDR = 0;
static const uint8_t EEPROM_MAGIC = 0x5C;  // erhöht, damit alte Settings neu initialisiert werden
static const int ENC_ADDR = 64;
static const uint8_t ENC_MAGIC = 0xE1;
static const int PAUSE_ADDR = 96;
static const uint8_t PAUSE_MAGIC = 0xE2;
static_assert(ENC_ADDR + sizeof(EncoderSettings) + 1 <= PAUSE_ADDR, "EEPROM-Bloecke ueberlappen");
static_assert(sizeof(Settings) + 1 <= ENC_ADDR, "EEPROM-Bloecke ueberlappen");

void encoderSettingsValidate() {
  encoderSettings.stableUs = constrain(encoderSettings.stableUs, 100, 5000);
  encoderSettings.lockoutMs = constrain(encoderSettings.lockoutMs, 0, 50);
  if (encoderSettings.stepsPerClick != 1 && encoderSettings.stepsPerClick != 2 &&
      encoderSettings.stepsPerClick != 4) encoderSettings.stepsPerClick = 4;
  encoderSettings.debounceMs = constrain(encoderSettings.debounceMs, 5, 100);
  encoderSettings.longMs = constrain(encoderSettings.longMs, 250, 2000);
}

uint8_t settingsMaxDuty() {
  // Periodendauer in µs
  uint32_t periodUs = 1000000UL / (settings.freq ? settings.freq : 1);
  // Mindestens 2x Scrambler-Speed + etwas Reserve pro Puls für sicheres Schalten
  uint32_t minOverheadUs = 2UL * settings.scramblerSpeedUs + 200UL;
  if (minOverheadUs >= periodUs) return 5;  // sehr konservativ
  uint32_t maxOnUs = periodUs - minOverheadUs;
  uint8_t maxDuty = (uint8_t)((maxOnUs * 100UL) / periodUs);
  if (maxDuty > 50) maxDuty = 50;   // biphasisch: max 50% pro Phase
  if (maxDuty < 5) maxDuty = 5;
  return maxDuty;
}

void settingsLoad() {
  uint8_t magic;
  EEPROM.get(EEPROM_ADDR, magic);
  bool newSettings = magic != EEPROM_MAGIC;
  if (newSettings) {
    settings.freq = DEFAULT_FREQ;
    settings.shockDuration = 1.0f;
    settings.pulseDuty = 20;
    settings.delayMake = DEFAULT_DELAY_MAKE;
    settings.delayBreak = DEFAULT_DELAY_BREAK;
    settings.bbmDelay = 1.0f;
    settings.scramblerSpeedUs = 500;  // Default 500 µs (LH1500AT-typisch)
  } else {
    EEPROM.get(EEPROM_ADDR + 1, settings);
  }
  EEPROM.get(ENC_ADDR, magic);
  bool newEncoderSettings = magic != ENC_MAGIC;
  if (newEncoderSettings) encoderSettings = defaultEncoderSettings;
  else EEPROM.get(ENC_ADDR + 1, encoderSettings);
  EEPROM.get(PAUSE_ADDR, magic);
  bool newPause = magic != PAUSE_MAGIC;
  uint8_t savedPause = 0;
  if (!newPause) EEPROM.get(PAUSE_ADDR + 1, savedPause);
  pauseMode = savedPause == PAUSE_EXTERNAL ? PAUSE_EXTERNAL : PAUSE_DUMMY;
  settingsUpdateDerived();
  encoderSettingsValidate();
  if (newSettings || newEncoderSettings || newPause) settingsSave();
}

void settingsSave() {
  EEPROM.put(EEPROM_ADDR + 1, settings);
  EEPROM.put(EEPROM_ADDR, EEPROM_MAGIC);
  EEPROM.put(ENC_ADDR + 1, encoderSettings);
  EEPROM.put(ENC_ADDR, ENC_MAGIC);
  EEPROM.put(PAUSE_ADDR + 1, (uint8_t)pauseMode);
  EEPROM.put(PAUSE_ADDR, PAUSE_MAGIC);
}

void settingsUpdateDerived() {
  settings.freq = constrain(settings.freq, 1, 100);
  if (!isfinite(settings.shockDuration)) settings.shockDuration = 1.0f;
  settings.shockDuration = constrain(settings.shockDuration, 0.1f, 10.0f);
  if (settings.delayMake == 0 || settings.delayMake == 0xFFFFU) settings.delayMake = DEFAULT_DELAY_MAKE;
  if (settings.delayBreak == 0 || settings.delayBreak == 0xFFFFU) settings.delayBreak = DEFAULT_DELAY_BREAK;
  if (!isfinite(settings.bbmDelay)) settings.bbmDelay = 1.0f;
  settings.bbmDelay = constrain(settings.bbmDelay, BBM_MIN_MS, 10.0f);
  settings.scramblerSpeedUs = constrain(settings.scramblerSpeedUs, 100, 2000);

  // Duty auf den durch Scrambler-Speed erlaubten Maximalwert begrenzen
  uint8_t maxD = settingsMaxDuty();
  if (settings.pulseDuty > maxD) settings.pulseDuty = maxD;
  if (settings.pulseDuty < 1) settings.pulseDuty = 1;
}
