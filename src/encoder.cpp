#include "encoder.h"
#include "config.h"
#include "settings.h"
#if defined(__AVR__)
#include <avr/pgmspace.h>
#endif

// Der urspruengliche Algorithmus bleibt erhalten; Parameter werden erst
// beim Bestaetigen uebernommen, damit das Menue bedienbar bleibt.
static EncoderSettings runtimeSettings = {1200, 8, 4, 30, 700};

#if defined(__AVR__)
static const int8_t ENC_TABLE[16] PROGMEM = {
#else
static const int8_t ENC_TABLE[16] = {
#endif
  0, -1,  1,  0,
  1,  0,  0, -1,
 -1,  0,  0,  1,
  0,  1, -1,  0
};

static uint8_t  rawAB = 0;
static uint8_t  stableAB = 0;
static uint32_t rawSinceUs = 0;
static int8_t   cycleAccum = 0;
static uint32_t lockUntilMs = 0;

static int pendingDelta = 0;
static bool shortFired = false;
static bool longFired = false;

void encoderApplySettings() {
  encoderSettingsValidate();
  runtimeSettings = encoderSettings;
  rawAB = stableAB = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  rawSinceUs = micros();
  cycleAccum = 0;
  lockUntilMs = millis();
  pendingDelta = 0;
}

void encoderInit() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_BTN, INPUT_PULLUP);
  encoderApplySettings();
}

void encoderPoll() {
  uint32_t nowUs = micros();
  uint32_t nowMs = millis();

  // Encoder
  if ((int32_t)(nowMs - lockUntilMs) >= 0) {
    uint8_t ab = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    if (ab != rawAB) {
      rawAB = ab;
      rawSinceUs = nowUs;
    } else if ((nowUs - rawSinceUs) >= runtimeSettings.stableUs && ab != stableAB) {
      uint8_t idx = ((stableAB << 2) | ab) & 0x0F;
#if defined(__AVR__)
      int8_t step = (int8_t)pgm_read_byte(&ENC_TABLE[idx]);
#else
      int8_t step = ENC_TABLE[idx];
#endif
      stableAB = ab;
      if (step != 0) {
        cycleAccum += step;
        if (cycleAccum >= runtimeSettings.stepsPerClick) {
          cycleAccum = 0;
          lockUntilMs = nowMs + runtimeSettings.lockoutMs;
          pendingDelta += 1;
        } else if (cycleAccum <= -runtimeSettings.stepsPerClick) {
          cycleAccum = 0;
          lockUntilMs = nowMs + runtimeSettings.lockoutMs;
          pendingDelta -= 1;
        }
      }
    }
  }

  // Button (Original-Logik)
  static bool lastStable = true;
  static bool lastRaw = true;
  static uint32_t lastChange = 0;
  static uint32_t pressStart = 0;
  static bool longAlready = false;

  bool raw = digitalRead(PIN_ENC_BTN);
  if (raw != lastRaw) {
    lastRaw = raw;
    lastChange = nowMs;
  }
  if (nowMs - lastChange < runtimeSettings.debounceMs) return;

  if (raw == lastStable) {
    if (!lastStable && !longAlready && (nowMs - pressStart >= runtimeSettings.longMs)) {
      longAlready = true;
      longFired = true;
    }
    return;
  }

  lastStable = raw;
  if (!raw) {                 // Press start
    pressStart = nowMs;
    longAlready = false;
  } else if (!longAlready) {  // Short release
    shortFired = true;
  }
}

int encoderGetDelta() {
  int d = pendingDelta;
  pendingDelta = 0;
  return d;
}

bool encoderButtonShort() {
  bool f = shortFired;
  shortFired = false;
  return f;
}

bool encoderButtonLong() {
  bool f = longFired;
  longFired = false;
  return f;
}
