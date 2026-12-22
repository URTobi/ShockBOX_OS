#pragma once
#include <stdint.h>
struct WireStub {
 bool addr3c=true, addr3d=true; uint8_t address=0;
 void begin(){}
 void beginTransmission(uint8_t v){address=v;}
 uint8_t endTransmission(){return (address==0x3c && addr3c)||(address==0x3d && addr3d)?0:2;}
};
extern WireStub Wire;
