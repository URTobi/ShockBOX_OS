#include "shock.h"
#include "config.h"
#include "settings.h"
#include "scrambler.h"

static_assert(PIN_SHOCK_BTN != A4 && PIN_SHOCK_BTN != A5, "Shock-Taster darf nicht auf OLED-I2C A4/A5 liegen");
static_assert(PIN_LED != A4 && PIN_LED != A5, "Status-LED darf nicht auf OLED-I2C A4/A5 liegen");
static_assert(PIN_SHOCK_BTN != PIN_LED, "Shock-Taster und Status-LED brauchen getrennte Pins");

enum Phase { IDLE, PREPARE, MAKE_FIRST, A_ON, BBM_GAP, B_ON, PAIR_BREAK, PAUSE, RETURN_DUMMY };
static Phase phase = IDLE;
static uint32_t phaseStartUs = 0;
static uint32_t runStartUs = 0;
static uint32_t nextPairUs = 0;
static uint32_t periodUs = 0;
static uint32_t durationUs = 0;
static uint32_t widthUs = 0;
static uint32_t makeUs = 0;
static uint32_t breakUs = 0;
static uint32_t overlapStartUs = 0;
static uint16_t pairsDone = 0;
static uint16_t targetPairs = 0;
static uint16_t basePattern = 0;
static bool useDummy = true;
static bool dummyOn = true;
static bool scrOn = false;
static bool btnRaw = !SHOCK_BTN_ACTIVE_LEVEL;
static bool btnStable = !SHOCK_BTN_ACTIVE_LEVEL;
static bool btnArmed = false;
static uint32_t btnChangeMs = 0;
static ShockError errorMessage = SHOCK_OK;

static const uint32_t TIMING_RESERVE_US = 1000UL;

static void led(bool on) {
  digitalWrite(PIN_LED, on ? LED_ACTIVE_LEVEL : !LED_ACTIVE_LEVEL);
}
static void setDummy(bool on) {
  if (dummyOn != on) digitalWrite(PIN_ENABLE_DUM, on ? HIGH : LOW);
  dummyOn = on;
}
static void setScr(bool on) {
  if (scrOn != on) digitalWrite(PIN_ENABLE_SCR, on ? HIGH : LOW);
  scrOn = on;
}

void shockInit() {
  digitalWrite(PIN_ENABLE_DUM, HIGH);
  pinMode(PIN_ENABLE_DUM, OUTPUT);
  digitalWrite(PIN_ENABLE_SCR, LOW);
  pinMode(PIN_ENABLE_SCR, OUTPUT);
  led(false);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SHOCK_BTN, SHOCK_BTN_ACTIVE_LEVEL == LOW ? INPUT_PULLUP : INPUT);
  btnRaw = btnStable = digitalRead(PIN_SHOCK_BTN);
  btnChangeMs = millis();
  btnArmed = false;
  dummyOn = true;
  scrOn = false;
  errorMessage = SHOCK_OK;
  phase = IDLE;
}

static bool buttonPressed() {
  uint32_t now = millis();
  bool raw = digitalRead(PIN_SHOCK_BTN);
  if (raw != btnRaw) { btnRaw = raw; btnChangeMs = now; }
  if (now - btnChangeMs < SHOCK_BTN_DEBOUNCE_MS) return false;
  if (btnStable != btnRaw) {
    btnStable = btnRaw;
    if (btnStable == SHOCK_BTN_ACTIVE_LEVEL) {
      bool pressed = btnArmed;
      btnArmed = false;
      return pressed;
    }
  }
  if (btnStable != SHOCK_BTN_ACTIVE_LEVEL) btnArmed = true;
  return false;
}

static void finish() {
  if (!dummyOn) { setDummy(true); overlapStartUs = micros(); }
  if (scrOn) {
    phase = RETURN_DUMMY;
  } else {
    scramblerSetPatternSafe(0);
    led(false);
    phase = IDLE;
  }
}

void shockTrigger() {
  if (phase != IDLE) return;
  if (settings.freq == 0 || settings.pulseDuty == 0) {
    errorMessage = SHOCK_NO_PULSE;
    return;
  }
  periodUs = 1000000UL / settings.freq;
  widthUs = periodUs * settings.pulseDuty / 100UL;
  makeUs = (uint32_t)settings.delayMake * 1000UL;
  breakUs = (uint32_t)settings.delayBreak * 1000UL;
  durationUs = (uint32_t)(settings.shockDuration * 1000000.0f + 0.5f);
  useDummy = pauseMode == PAUSE_DUMMY;

  // Anzahl der Pulse aus Dauer und Frequenz berechnen
  uint32_t maxPairs = durationUs / periodUs;
  if (maxPairs > 65535) maxPairs = 65535;
  targetPairs = (uint16_t)maxPairs;
  if (!targetPairs) { errorMessage = SHOCK_TOO_SHORT; return; }

  if (2UL * widthUs + scramblerDeadTimeUs() + TIMING_RESERVE_US > periodUs ||
      (useDummy && (widthUs <= makeUs + TIMING_RESERVE_US || widthUs <= breakUs + TIMING_RESERVE_US))) {
    errorMessage = SHOCK_TIMING_INVALID;
    return;
  }

  pairsDone = 0;
  errorMessage = SHOCK_OK;
  phase = PREPARE;
}

static void startPair() {
  basePattern = scramblerGenerateValid();
  if (!scramblerSetPatternSafe(basePattern)) { errorMessage = SHOCK_PATTERN_ERROR; finish(); return; }
  if (useDummy) {
    setScr(true);
    overlapStartUs = micros();
  }
  phaseStartUs = micros();
  if (pairsDone == 0) runStartUs = phaseStartUs;
  nextPairUs = runStartUs + ((uint32_t)pairsDone + 1U) * periodUs;
  phase = A_ON;
}

void shockPoll() {
  bool pressed = buttonPressed();
  if (phase == IDLE) {
    led(false);
    if (pressed) shockTrigger();
    return;
  }
  uint32_t now = micros();

  switch (phase) {
    case PREPARE:
      led(true);
      if (useDummy) {
        runStartUs = now;
        startPair();
      } else {
        setScr(true);
        overlapStartUs = micros();
        phase = MAKE_FIRST;
      }
      break;
    case MAKE_FIRST:
      if (now - overlapStartUs >= makeUs) {
        setDummy(false);
        runStartUs = micros();
        startPair();
      }
      break;
    case A_ON:
      if (useDummy && dummyOn && now - overlapStartUs >= makeUs) setDummy(false);
      if (now - phaseStartUs >= widthUs) {
        scramblerSetPatternSafe(0);
        phaseStartUs = micros();
        phase = BBM_GAP;
      }
      break;
    case BBM_GAP:
      if (now - phaseStartUs >= scramblerDeadTimeUs()) {
        if (!scramblerSetPatternSafe(scramblerInvert(basePattern))) {
          errorMessage = SHOCK_PATTERN_ERROR; finish(); break;
        }
        phaseStartUs = micros();
        phase = B_ON;
      }
      break;
    case B_ON:
      if (useDummy && !dummyOn && now - phaseStartUs >= widthUs - breakUs) {
        setDummy(true);
        overlapStartUs = micros();
      }
      if (now - phaseStartUs >= widthUs) {
        if (useDummy && micros() - overlapStartUs >= breakUs) setScr(false);
        scramblerSetPatternSafe(0);
        if (useDummy && scrOn) phase = PAIR_BREAK;
        else { ++pairsDone; phase = PAUSE; }
      }
      break;
    case PAIR_BREAK:
      if (now - overlapStartUs >= breakUs) {
        setScr(false);
        ++pairsDone;
        phase = PAUSE;
      }
      break;
    case PAUSE:
      if (now - runStartUs >= durationUs) {
        if (pairsDone < targetPairs) errorMessage = SHOCK_TIMING_MISSED;
        finish(); break;
      }
      if (pairsDone < targetPairs && (int32_t)(now - nextPairUs) >= 0) {
        if (durationUs - (now - runStartUs) < 2UL * widthUs + scramblerDeadTimeUs() + TIMING_RESERVE_US) {
          errorMessage = SHOCK_TIMING_MISSED;
          finish(); break;
        }
        startPair();
      }
      break;
    case RETURN_DUMMY:
      if (now - overlapStartUs >= breakUs) {
        setScr(false);
        scramblerSetPatternSafe(0);
        led(false);
        phase = IDLE;
      }
      break;
    default: break;
  }
}

bool shockIsActive() { return phase != IDLE; }
ShockError shockTakeError() {
  ShockError message = errorMessage;
  errorMessage = SHOCK_OK;
  return message;
}
