#include "scrambler.h"
#include "config.h"
#include "settings.h"

// Mapping: 
// U12: QA=CH1A, QB=CH1B, QC=CH2A, QD=CH2B, ... QH=CH4B
// U15: QA=CH5A, QB=CH5B, ... QH=CH8B
// Bit layout in uint16_t (MSB first when shifting):
// bit15=CH1A, bit14=CH1B, bit13=CH2A, bit12=CH2B, ... bit1=CH8A, bit0=CH8B

static uint16_t lastPattern = 0;
static uint32_t zeroSinceUs = 0;

static void latchPattern(uint16_t pattern) {
  shiftOut(PIN_SER, PIN_SRCLK, MSBFIRST, (pattern >> 8) & 0xFF);
  shiftOut(PIN_SER, PIN_SRCLK, MSBFIRST, pattern & 0xFF);
  digitalWrite(PIN_RCLK, HIGH);
  delayMicroseconds(1);
  digitalWrite(PIN_RCLK, LOW);
}

void scramblerInit() {
  digitalWrite(PIN_SER, LOW);
  digitalWrite(PIN_SRCLK, LOW);
  digitalWrite(PIN_RCLK, LOW);
  pinMode(PIN_SER, OUTPUT);
  pinMode(PIN_SRCLK, OUTPUT);
  pinMode(PIN_RCLK, OUTPUT);
  digitalWrite(PIN_RCLK, LOW);
  randomSeed(analogRead(A7) ^ micros());
  lastPattern = 0;
  latchPattern(0);  // alles aus
  zeroSinceUs = micros();
}

// Erzeugt ein sicheres Muster: für jeden Kanal höchstens A oder B, nie beide.
// Hier: jeder Kanal bekommt zufällig genau eine Polarität (A oder B).
uint16_t scramblerGenerateValid() {
  uint16_t pat = 0;
  for (int ch = 0; ch < 8; ch++) {
    bool useA = random(2);          // 50% A oder B
    int bitA = 15 - (ch * 2);       // CH1A=15, CH2A=13, ...
    int bitB = bitA - 1;
    if (useA) pat |= (1U << bitA);
    else      pat |= (1U << bitB);
  }
  return pat;
}

// Invert = Polarität aller Kanäle tauschen (A<->B). Bleibt sicher.
uint16_t scramblerInvert(uint16_t pattern) {
  uint16_t inv = 0;
  for (int ch = 0; ch < 8; ch++) {
    int bitA = 15 - (ch * 2);
    int bitB = bitA - 1;
    bool a = pattern & (1U << bitA);
    bool b = pattern & (1U << bitB);
    if (a) inv |= (1U << bitB);
    if (b) inv |= (1U << bitA);
    // falls beide aus waren, bleiben beide aus
  }
  return inv;
}

uint16_t scramblerDeadTimeUs() {
  const float deadMs = constrain(settings.bbmDelay, BBM_MIN_MS, 10.0f);
  return (uint16_t)(deadMs * 1000.0f + 0.5f);
}

// Break-before-Make auch ueber getrennte Funktionsaufrufe hinweg.
bool scramblerSetPatternSafe(uint16_t pattern) {
  const bool valid = (pattern & (pattern >> 1) & 0x5555U) == 0;
  if (!valid) pattern = 0;
  if (pattern == lastPattern) return valid;

  // Aktuelles Muster zuerst vollstaendig trennen.
  if (lastPattern != 0) {
    latchPattern(0);
    lastPattern = 0;
    zeroSinceUs = micros();
  }
  if (pattern == 0) return valid;

  // Bei null -> neu wird die seit dem wirklichen Null-Latch vergangene
  // Zeit beruecksichtigt. Auch bei direktem Wechsel nie ohne Totzeit.
  uint32_t elapsedUs = micros() - zeroSinceUs;
  uint16_t deadUs = scramblerDeadTimeUs();
  if (elapsedUs < deadUs) delayMicroseconds((uint16_t)(deadUs - elapsedUs));
  latchPattern(pattern);
  lastPattern = pattern;
  return valid;
}
