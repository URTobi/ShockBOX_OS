#include <Arduino.h>
#include <string.h>
#include "config.h"
#include "settings.h"
#include "encoder.h"
#include "ui.h"
#include "shock.h"
#include "scrambler.h"

enum AppState { STATE_HOME, STATE_MAIN_MENU, STATE_SHOCK_MENU, STATE_SYSTEM_MENU, STATE_CONTROL_MENU, STATE_EDIT, STATE_SHOCK, STATE_NOTICE };
static AppState state = STATE_HOME;
static AppState stateBeforeShock = STATE_HOME;
static AppState editMenu = STATE_SHOCK_MENU;
static AppState stateBeforeNotice = STATE_HOME;
static uint32_t noticeStartMs = 0;
static int menuIndex = 0;
static int editParam = 0;

static bool startupOK = false;

static const __FlashStringHelper* errorText(ShockError error) {
  switch (error) {
    case SHOCK_NO_PULSE: return F("No pulses");
    case SHOCK_TIMING_INVALID: return F("Invalid timing");
    case SHOCK_TOO_SHORT: return F("Duration short");
    case SHOCK_PATTERN_ERROR: return F("Pattern error");
    case SHOCK_TIMING_MISSED: return F("Timing missed");
    default: return F("Error");
  }
}

static int bounded(int value, int delta, int step, int lo, int hi) {
  return (int)constrain((long)value + (long)delta * step, (long)lo, (long)hi);
}

static void drawEdit() {
  char buf[16];
  const __FlashStringHelper* name;
  float percent = -1;
  if (editMenu == STATE_CONTROL_MENU) {
    name = uiMenuLabel(MENU_CONTROL, editParam);
    switch (editParam) {
      case 0: uiFormatUnsigned(buf, sizeof(buf), encoderSettings.stableUs, " us"); break;
      case 1: uiFormatUnsigned(buf, sizeof(buf), encoderSettings.lockoutMs, " ms"); break;
      case 2: uiFormatUnsigned(buf, sizeof(buf), encoderSettings.stepsPerClick); break;
      case 3: uiFormatUnsigned(buf, sizeof(buf), encoderSettings.debounceMs, " ms"); break;
      default: uiFormatUnsigned(buf, sizeof(buf), encoderSettings.longMs, " ms"); break;
    }
  } else {
    // Shock Settings: 0=Shocktime, 1=Freq, 2=Duty, 3=Scrambler Speed
    name = uiMenuLabel(MENU_SHOCK, editParam);
    switch (editParam) {
      case 0: // Shocktime
        uiFormatDuration(buf, sizeof(buf), settings.shockDuration);
        percent = settings.shockDuration / 10.0f * 100.0f;
        break;
      case 1: // Frequency
        uiFormatUnsigned(buf, sizeof(buf), settings.freq, " Hz");
        percent = settings.freq;
        break;
      case 2: // Duty
        uiFormatUnsigned(buf, sizeof(buf), settings.pulseDuty, "%");
        percent = settings.pulseDuty * 2.0f;
        break;
      case 3: // Scrambler Speed
        uiFormatUnsigned(buf, sizeof(buf), settings.scramblerSpeedUs, " us");
        percent = settings.scramblerSpeedUs / 20.0f; // grob
        break;
      default: buf[0] = 0; break;
    }
  }
  uiDrawEdit(name, buf, percent);
}

static void redraw() {
  switch (state) {
    case STATE_HOME: uiDrawHome(); break;
    case STATE_MAIN_MENU: uiDrawMenu(MENU_MAIN, menuIndex); break;
    case STATE_SHOCK_MENU: uiDrawMenu(MENU_SHOCK, menuIndex); break;
    case STATE_SYSTEM_MENU: uiDrawMenu(MENU_SYSTEM, menuIndex); break;
    case STATE_CONTROL_MENU: uiDrawMenu(MENU_CONTROL, menuIndex); break;
    case STATE_EDIT: drawEdit(); break;
    case STATE_SHOCK: uiDrawShock(); break;
    case STATE_NOTICE: break;
  }
}

static void enterMenu(AppState next, int selected = 0) {
  state = next;
  menuIndex = selected;
  redraw();
}

static void saveEdit() {
  settingsSave();
  if (editMenu == STATE_CONTROL_MENU) encoderApplySettings();
}

static void adjustEdit(int delta) {
  if (editMenu == STATE_CONTROL_MENU) {
    switch (editParam) {
      case 0: encoderSettings.stableUs = bounded(encoderSettings.stableUs, delta, 100, 100, 5000); break;
      case 1: encoderSettings.lockoutMs = bounded(encoderSettings.lockoutMs, delta, 1, 0, 50); break;
      case 2: {
        static const uint8_t steps[] = {1, 2, 4};
        int idx = encoderSettings.stepsPerClick == 1 ? 0 : encoderSettings.stepsPerClick == 2 ? 1 : 2;
        encoderSettings.stepsPerClick = steps[bounded(idx, delta, 1, 0, 2)];
        break;
      }
      case 3: encoderSettings.debounceMs = bounded(encoderSettings.debounceMs, delta, 5, 5, 100); break;
      case 4: encoderSettings.longMs = bounded(encoderSettings.longMs, delta, 50, 250, 2000); break;
    }
    encoderSettingsValidate();
  } else {
    switch (editParam) {
      case 0: // Shocktime 0.1..10.0 in 0.1 Schritten
        settings.shockDuration = bounded((int)(settings.shockDuration * 10.0f + 0.5f), delta, 1, 1, 100) / 10.0f;
        break;
      case 1: // Frequency 1..100
        settings.freq = bounded(settings.freq, delta, 1, 1, 100);
        break;
      case 2: // Duty (wird später begrenzt)
        settings.pulseDuty = bounded(settings.pulseDuty, delta, 1, 1, 50);
        break;
      case 3: // Scrambler Speed 100..2000 µs
        settings.scramblerSpeedUs = bounded(settings.scramblerSpeedUs, delta, 50, 100, 2000);
        break;
    }
    settingsUpdateDerived();  // begrenzt Duty automatisch
  }
  redraw();
}

void setup() {
  startupOK = false;
  state = STATE_HOME;
  menuIndex = 0;
  shockInit();
  settingsLoad();
  pinMode(PIN_ENC_BTN, INPUT_PULLUP);
  if (digitalRead(PIN_ENC_BTN) == LOW) {
    encoderSettings = defaultEncoderSettings;
    settingsSave();
  }
  encoderInit();
  if (!uiInit()) return;
  scramblerInit();
  redraw();
  startupOK = true;
}

void loop() {
  if (!startupOK) { delay(10); return; }
  shockPoll();
  encoderPoll();
  int delta = encoderGetDelta();
  bool shortBtn = encoderButtonShort();
  bool longBtn = encoderButtonLong();

  if (shockIsActive()) {
    if (state != STATE_SHOCK) {
      stateBeforeShock = state == STATE_NOTICE ? stateBeforeNotice : state;
      state = STATE_SHOCK;
      redraw();
    }
    return;
  }
  const bool shockJustEnded = state == STATE_SHOCK;
  if (shockJustEnded) {
    state = stateBeforeShock;
    redraw();
  }
  ShockError error = shockTakeError();
  if (error != SHOCK_OK) {
    if (state != STATE_NOTICE) stateBeforeNotice = state;
    state = STATE_NOTICE;
    noticeStartMs = millis();
    uiDrawNotice(errorText(error));
    return;
  }
  if (shockJustEnded) return;
  if (state == STATE_NOTICE) {
    if (millis() - noticeStartMs >= 1800UL || delta || shortBtn || longBtn) {
      state = stateBeforeNotice;
      redraw();
    }
    return;
  }
  if (longBtn) {
    if (state == STATE_EDIT) saveEdit();
    enterMenu(STATE_HOME);
    return;
  }

  switch (state) {
    case STATE_HOME:
      if (shortBtn) enterMenu(STATE_MAIN_MENU);
      break;
    case STATE_MAIN_MENU:
      if (delta) { menuIndex = bounded(menuIndex, delta, 1, 0, uiMenuCount(MENU_MAIN) - 1); redraw(); }
      if (shortBtn) {
        if (menuIndex == 0) enterMenu(STATE_SHOCK_MENU);
        else if (menuIndex == 1) enterMenu(STATE_SYSTEM_MENU);
        else enterMenu(STATE_HOME);
      }
      break;
    case STATE_SHOCK_MENU:
      if (delta) { menuIndex = bounded(menuIndex, delta, 1, 0, uiMenuCount(MENU_SHOCK) - 1); redraw(); }
      if (shortBtn) {
        if (menuIndex == uiMenuCount(MENU_SHOCK) - 1) enterMenu(STATE_MAIN_MENU, 0);
        else { editMenu = state; editParam = menuIndex; state = STATE_EDIT; redraw(); }
      }
      break;
    case STATE_SYSTEM_MENU:
      if (delta) { menuIndex = bounded(menuIndex, delta, 1, 0, uiMenuCount(MENU_SYSTEM) - 1); redraw(); }
      if (shortBtn) {
        if (menuIndex == 0) enterMenu(STATE_CONTROL_MENU);
        else enterMenu(STATE_MAIN_MENU, 1);
      }
      break;
    case STATE_CONTROL_MENU:
      if (delta) { menuIndex = bounded(menuIndex, delta, 1, 0, uiMenuCount(MENU_CONTROL) - 1); redraw(); }
      if (shortBtn) {
        if (menuIndex == uiMenuCount(MENU_CONTROL) - 1) enterMenu(STATE_SYSTEM_MENU, 0);
        else if (menuIndex == 5) {
          encoderSettings = defaultEncoderSettings;
          settingsSave();
          encoderApplySettings();
          enterMenu(STATE_CONTROL_MENU, 0);
        } else { editMenu = state; editParam = menuIndex; state = STATE_EDIT; redraw(); }
      }
      break;
    case STATE_EDIT:
      if (delta) adjustEdit(delta);
      if (shortBtn) { saveEdit(); enterMenu(editMenu, editParam); }
      break;
    default: break;
  }
}
