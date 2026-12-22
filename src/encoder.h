#ifndef ENCODER_H
#define ENCODER_H

#include <Arduino.h>

void encoderInit();
void encoderApplySettings();
void encoderPoll();
int  encoderGetDelta();
bool encoderButtonShort();
bool encoderButtonLong();

#endif
