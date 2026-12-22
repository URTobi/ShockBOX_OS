#ifndef SCRAMBLER_H
#define SCRAMBLER_H

#include <Arduino.h>

void scramblerInit();
uint16_t scramblerDeadTimeUs();
bool scramblerSetPatternSafe(uint16_t pattern);  // mit Break-before-Make
uint16_t scramblerGenerateValid();               // sicheres 16-Bit Muster (nie A+B gleichzeitig)
uint16_t scramblerInvert(uint16_t pattern);      // Polarität tauschen (A<->B)

#endif
