#ifndef SHOCK_H
#define SHOCK_H

#include <Arduino.h>

void shockInit();
void shockPoll();
bool shockIsActive();
void shockTrigger();
enum ShockError : uint8_t { SHOCK_OK, SHOCK_NO_PULSE, SHOCK_TIMING_INVALID, SHOCK_TOO_SHORT, SHOCK_PATTERN_ERROR, SHOCK_TIMING_MISSED };
ShockError shockTakeError(); // einmalig

#endif
