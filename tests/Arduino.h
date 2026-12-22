#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#define F(x) (x)
typedef char __FlashStringHelper;
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define INPUT 0
#define MSBFIRST 1
#define A3 17
#define A4 18
#define A5 19
#define A7 21
#define constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))
template<class T> inline T max(T a,T b){return a>b?a:b;}
extern uint32_t mockUs;
extern uint8_t mockPin[32];
inline uint32_t millis(){return mockUs/1000;}
inline uint32_t micros(){return mockUs;}
inline void pinMode(uint8_t,uint8_t){}
inline uint8_t digitalRead(uint8_t p){return mockPin[p];}
void digitalWrite(uint8_t p,uint8_t v);
inline void delay(unsigned long n){mockUs+=n*1000;}
inline void delayMicroseconds(unsigned int n){mockUs+=n;}
void shiftOut(uint8_t,uint8_t,uint8_t,uint8_t);
inline long analogRead(uint8_t){return 1;}
inline void randomSeed(unsigned long n){srand(n);}
inline long random(long n){return rand()%n;}
