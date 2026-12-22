#include "Arduino.h"
#include "EEPROM.h"
#include "Wire.h"
#include "settings.h"
#include "encoder.h"
#include "shock.h"
#include "scrambler.h"
#include <vector>
#include "ui.h"
#include <assert.h>
#include <string.h>
#include <iostream>
uint32_t mockUs=0;
uint8_t mockPin[32];
WireStub Wire;
EEPROMStub EEPROM;
struct PinEvent {uint32_t us; uint8_t pin, value;};
struct LatchEvent {uint32_t us; uint16_t pattern;};
std::vector<PinEvent> pinEvents;
std::vector<LatchEvent> latches;
uint16_t shifting=0;
void digitalWrite(uint8_t p,uint8_t v){
  mockPin[p]=v;
  pinEvents.push_back({mockUs,p,v});
  if(p==PIN_RCLK && v==HIGH)latches.push_back({mockUs,shifting});
  mockUs+=4;
}
void shiftOut(uint8_t,uint8_t,uint8_t,uint8_t v){shifting=(shifting<<8)|v;}
void setup();
void loop();
static void elapsed(uint32_t duration){for(uint32_t i=0;i<duration;i++){mockUs+=1000;loop();}}
static void press(uint8_t pin){mockPin[pin]=LOW;elapsed(50);mockPin[pin]=HIGH;elapsed(50);}
static void tick(){ // 11 -> 01 -> 00 -> 10 -> 11, positive according to table
  const uint8_t seq[]={1,0,2,3};
  for(uint8_t ab:seq){mockPin[PIN_ENC_A]=(ab>>1)&1;mockPin[PIN_ENC_B]=ab&1;elapsed(4);}
  elapsed(10);
}
static bool screen(const char* value){return display.text.find(value)!=std::string::npos;}
int main(){
  memset(mockPin,HIGH,sizeof(mockPin));
  setup(); elapsed(40);
  assert(screen("1.0 s"));
  char value[16];uiFormatDuration(value,sizeof(value),4.9f);assert(!strcmp(value,"4.9 s"));
  press(PIN_ENC_BTN);assert(screen("Menue"));
  press(PIN_ENC_BTN);assert(screen("Einstellungen"));
  tick();tick();tick();tick();tick();tick();press(PIN_ENC_BTN);assert(screen("Bedienung"));
  press(PIN_ENC_BTN);assert(screen("1200 us"));
  tick();assert(screen("1300 us"));
  press(PIN_ENC_BTN);assert(screen("Bedienung"));
  assert(encoderSettings.stableUs==1300);
  encoderSettings.stableUs=2000;settingsLoad();assert(encoderSettings.stableUs==1300);
  assert(mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_ENABLE_SCR]==LOW);
  assert(mockPin[PIN_LED]!=LED_ACTIVE_LEVEL);
  pinEvents.clear();latches.clear();
  press(PIN_SHOCK_BTN);assert(screen("SCHOCK"));
  assert(shockIsActive() && mockPin[PIN_LED]==LED_ACTIVE_LEVEL);
  elapsed(1100);assert(screen("Bedienung"));
  assert(!shockIsActive() && mockPin[PIN_LED]!=LED_ACTIVE_LEVEL);
  assert(mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_ENABLE_SCR]==LOW);
  std::vector<PinEvent> enables;
  for(const auto& e:pinEvents)if(e.pin==PIN_ENABLE_DUM||e.pin==PIN_ENABLE_SCR)enables.push_back(e);
  assert(enables.size()==40); // 10 Paare, je ein Make/Break hin und zurueck
  for(size_t i=0;i<enables.size();i+=4){
    assert(enables[i].pin==PIN_ENABLE_SCR && enables[i].value==HIGH);
    assert(enables[i+1].pin==PIN_ENABLE_DUM && enables[i+1].value==LOW);
    assert(enables[i+1].us-enables[i].us >= settings.delayMake*1000UL);
    assert(enables[i+2].pin==PIN_ENABLE_DUM && enables[i+2].value==HIGH);
    assert(enables[i+3].pin==PIN_ENABLE_SCR && enables[i+3].value==LOW);
    assert(enables[i+3].us-enables[i+2].us >= settings.delayBreak*1000UL);
  }
  assert(!latches.empty() && latches.back().pattern==0);
  std::vector<uint16_t> patterns;
  for(size_t i=0;i<latches.size();++i){
    const auto& e=latches[i];
    assert((e.pattern & (e.pattern>>1) & 0x5555U)==0);
    if(e.pattern){
      patterns.push_back(e.pattern);
      if(i>0){assert(latches[i-1].pattern==0);assert(e.us-latches[i-1].us >= settings.bbmDelay*1000.0f);}
      assert(i+1<latches.size() && latches[i+1].pattern==0);
      uint32_t dwell=latches[i+1].us-e.us;
      assert(dwell>=20000 && dwell<=22000); // Mock-Polling nur alle 1 ms
    }
  }
  assert(patterns.size()==20);
  for(size_t i=0;i<patterns.size();i+=2)assert(scramblerInvert(patterns[i])==patterns[i+1]);
  assert(!scramblerSetPatternSafe(3));assert(latches.back().pattern==0);
  mockPin[PIN_SHOCK_BTN]=LOW;elapsed(2500);assert(screen("Bedienung"));
  elapsed(2500);assert(screen("Bedienung"));
  mockPin[PIN_SHOCK_BTN]=HIGH;elapsed(40);press(PIN_SHOCK_BTN);assert(screen("SCHOCK"));
  elapsed(1100);
  mockPin[PIN_SHOCK_BTN]=LOW;
  shockInit();
  elapsed(1500);
  assert(!shockIsActive() && mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_ENABLE_SCR]==LOW);
  mockPin[PIN_SHOCK_BTN]=HIGH;elapsed(40);
  press(PIN_SHOCK_BTN);assert(shockIsActive());
  elapsed(1100);
  settings.freq=13;settingsSave();
  EEPROM.bytes[64]=0xFF; // simuliert EEPROM aus der alten Software
  settingsLoad();assert(settings.freq==13 && encoderSettings.stableUs==1200);
  mockPin[PIN_ENC_BTN]=LOW;encoderSettings.stableUs=3300;settingsSave();
  setup();assert(encoderSettings.stableUs==1200);
  mockPin[PIN_ENC_BTN]=HIGH;elapsed(100);
  settings.mode=2;settings.freq=20;settings.pulseCount=5;settings.pulseDuty=20;
  pauseMode=PAUSE_EXTERNAL;settingsUpdateDerived();assert(settings.shockDuration==0.25f);
  pinEvents.clear();latches.clear();
  press(PIN_SHOCK_BTN);elapsed(400);assert(!shockIsActive());
  size_t enableCount=0, patternCount=0;
  for(const auto& e:pinEvents)if(e.pin==PIN_ENABLE_DUM||e.pin==PIN_ENABLE_SCR)++enableCount;
  for(const auto& e:latches)if(e.pattern)++patternCount;
  assert(enableCount==4 && patternCount==10);
  bool scr=false,dum=true;
  for(const auto& e:pinEvents){
    if(e.pin==PIN_ENABLE_SCR)scr=e.value==HIGH;
    if(e.pin==PIN_ENABLE_DUM)dum=e.value==HIGH;
    assert(scr||dum);
  }
  assert(dum && !scr);
  settingsSave();pauseMode=PAUSE_DUMMY;settingsLoad();assert(pauseMode==PAUSE_EXTERNAL);
  settings.mode=1;settings.freq=7;settings.shockDuration=1.5f;settingsUpdateDerived();assert(settings.pulseCount==10);
  settings.pulseDuty=50;pinEvents.clear();press(PIN_SHOCK_BTN);assert(!shockIsActive() && screen("Timing ungueltig"));
  settings.pulseDuty=0;elapsed(2000);press(PIN_SHOCK_BTN);assert(!shockIsActive() && screen("Kein Puls"));
  std::cout << "OK: Dauerformat, Menue, Encoder, EEPROM-Migration, Modusberechnung, Trigger, beide Pausenmodi, biphasische Musterpaare, BBM, MBB, LED, Timing-Ablehnung, kein Dauertrigger.\n";
}
