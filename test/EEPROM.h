#pragma once
#include <string.h>
struct EEPROMStub {
 unsigned char bytes[1024];
 EEPROMStub(){memset(bytes,255,sizeof(bytes));}
 template<class T> void get(int n,T& t){memcpy(&t, bytes+n, sizeof(T));}
 template<class T> void put(int n,const T& t){memcpy(bytes+n,&t,sizeof(T));}
};
extern EEPROMStub EEPROM;
