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
static void press(uint8_t pin){bool active = pin==PIN_SHOCK_BTN ? SHOCK_BTN_ACTIVE_LEVEL : LOW;mockPin[pin]=active;elapsed(50);mockPin[pin]=!active;elapsed(50);}
static void tick(){ // 11 -> 01 -> 00 -> 10 -> 11, positive according to table
  const uint8_t seq[]={1,0,2,3};
  for(uint8_t ab:seq){mockPin[PIN_ENC_A]=(ab>>1)&1;mockPin[PIN_ENC_B]=ab&1;elapsed(4);}
  elapsed(10);
}
static bool screen(const char* value){return display.text.find(value)!=std::string::npos;}
static size_t verticalEdges(){size_t n=0;for(const auto& line:display.lines)if(!line.horizontal)++n;return n;}
static int firstPulseWidth(int top){for(const auto& line:display.lines)if(line.horizontal&&line.y==top)return line.length;return 0;}
static void tickBack(){const uint8_t seq[]={2,0,1,3};for(uint8_t ab:seq){mockPin[PIN_ENC_A]=(ab>>1)&1;mockPin[PIN_ENC_B]=ab&1;elapsed(4);}elapsed(10);}

int main(){
  memset(mockPin,HIGH,sizeof(mockPin));
  mockPin[PIN_SHOCK_BTN]=!SHOCK_BTN_ACTIVE_LEVEL;
  setup(); elapsed(40);
  assert(screen("1.0 s"));
  char value[16];uiFormatDuration(value,sizeof(value),4.9f);assert(!strcmp(value,"4.9 s"));
  assert(PIN_ENC_A==3 && PIN_ENC_B==2);
  // Preview is visual only, uses the current settings and fits 128x64.
  Settings original=settings;
  settings.pulseCount=3;settings.pulseDuty=40;uiDrawHome();
  assert(verticalEdges()==6 && screen("3 PULSES") && screen("40%"));
  int wide=firstPulseWidth(25);assert(wide>2);
  settings.pulseDuty=15;uiDrawHome();assert(verticalEdges()==6 && firstPulseWidth(25)<wide);
  settings.pulseCount=5;uiDrawHome();assert(verticalEdges()==10 && screen("5 PULSES"));
  settings.pulseCount=500;uiDrawHome();assert(verticalEdges()==40 && screen("500 PULSES") && screen("PREVIEW+"));
  settings.pulseDuty=0;uiDrawHome();assert(verticalEdges()==0 && display.lines.size()==1);
  settings.pulseCount=0;settings.pulseDuty=20;uiDrawHome();assert(verticalEdges()==0);
  settings=original;
  uiDrawHome();
  // Layout: unchanged small header, at most three fixed-width native-font rows,
  // all glyph bounds validated in display mock for every possible selection.
  for(UiMenu menu : {MENU_MAIN,MENU_SHOCK,MENU_SYSTEM,MENU_CONTROL}) {
    for(int i=0;i<uiMenuCount(menu);++i){
      uiDrawMenu(menu,i);
      assert(display.prints.size()<=4 && display.prints[0].sx==1 && display.prints[0].sy==1);
      assert(!display.bitmaps.empty());
      for(const auto& g:display.bitmaps)assert(g.w==8 && g.h==13);
      assert(display.rectangles.size()==2 && display.rectangles[1].h==15);
      for(size_t row=1;row<display.prints.size();++row){
        assert(display.prints[row].mono && display.prints[row].y==14+(int)(row-1)*17);
        assert(display.prints[row].value.size()<=15);
        int start=constrain(i-1,0,max(0,(int)uiMenuCount(menu)-3));
        assert(display.prints[row].value==uiMenuLabel(menu,start+(int)row-1));
      }
    }
  }
  uiDrawHome();
  press(PIN_ENC_BTN);assert(screen("Menu")&&screen("Shock Settings")&&screen("System Settings")&&screen("Back"));
  press(PIN_ENC_BTN);assert(screen("Shock Settings")&&screen("Mode")&&screen("Frequency")&&screen("Duration"));
  press(PIN_ENC_BTN);assert(screen("Edit")&&screen("Duration"));
  press(PIN_ENC_BTN);assert(screen("Shock Settings"));
  tick();press(PIN_ENC_BTN);assert(screen("Frequency")&&screen("PREVIEW")&&verticalEdges()==20);
  tick();assert(settings.freq==11&&screen("11 Hz")&&verticalEdges()==22);
  tickBack();assert(settings.freq==10&&screen("10 Hz")&&verticalEdges()==20);
  press(PIN_ENC_BTN);assert(screen("Shock Settings"));
  for(int i=0;i<5;++i) tick();
  assert(screen("Back")&&screen("Pulse #")&&screen("Pulse Pause"));
  press(PIN_ENC_BTN);assert(screen("Menu"));
  tick();press(PIN_ENC_BTN);assert(screen("System Settings")&&screen("Controls"));
  press(PIN_ENC_BTN);assert(screen("Controls")&&screen("Stable Time"));
  press(PIN_ENC_BTN);assert(screen("1200 us"));
  tick();assert(screen("1300 us"));
  press(PIN_ENC_BTN);assert(screen("Controls"));
  assert(encoderSettings.stableUs==1300);
  encoderSettings.stableUs=2000;settingsLoad();assert(encoderSettings.stableUs==1300);
  assert(mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_ENABLE_SCR]==LOW);
  assert(mockPin[PIN_LED]!=LED_ACTIVE_LEVEL);
  pinEvents.clear();latches.clear();
  press(PIN_SHOCK_BTN);assert(screen("SHOCK"));
  assert(shockIsActive() && mockPin[PIN_LED]==LED_ACTIVE_LEVEL);
  elapsed(1100);assert(screen("Controls"));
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
  mockPin[PIN_SHOCK_BTN]=SHOCK_BTN_ACTIVE_LEVEL;elapsed(2500);assert(screen("Controls"));
  elapsed(2500);assert(screen("Controls"));
  mockPin[PIN_SHOCK_BTN]=!SHOCK_BTN_ACTIVE_LEVEL;elapsed(40);press(PIN_SHOCK_BTN);assert(screen("SHOCK"));
  elapsed(1100);
  mockPin[PIN_SHOCK_BTN]=SHOCK_BTN_ACTIVE_LEVEL;
  shockInit();
  elapsed(1500);
  assert(!shockIsActive() && mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_ENABLE_SCR]==LOW);
  mockPin[PIN_SHOCK_BTN]=!SHOCK_BTN_ACTIVE_LEVEL;elapsed(40);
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
  settings.pulseDuty=50;pinEvents.clear();press(PIN_SHOCK_BTN);assert(!shockIsActive() && screen("Invalid timing"));
  settings.pulseDuty=0;elapsed(2000);press(PIN_SHOCK_BTN);assert(!shockIsActive() && screen("No pulses"));
  // Wenn kein OLED antwortet, darf der Shock-Taster trotz Halten nicht aktivieren.
  mockPin[PIN_ENC_BTN]=HIGH;mockPin[PIN_SHOCK_BTN]=!SHOCK_BTN_ACTIVE_LEVEL;
  Wire.addr3c=Wire.addr3d=false;
  setup();pinEvents.clear();press(PIN_SHOCK_BTN);elapsed(100);assert(!shockIsActive());
  assert(mockPin[PIN_ENABLE_SCR]==LOW && mockPin[PIN_ENABLE_DUM]==HIGH && mockPin[PIN_LED]!=LED_ACTIVE_LEVEL);
  for(const auto& e:pinEvents)assert(!(e.pin==PIN_ENABLE_SCR && e.value==HIGH));
  // ACK, aber kein Framebuffer: ebenfalls Sperre.
  Wire.addr3c=true;display.allocationOK=false;
  setup();pinEvents.clear();press(PIN_SHOCK_BTN);assert(!shockIsActive());
  for(const auto& e:pinEvents)assert(!(e.pin==PIN_ENABLE_SCR && e.value==HIGH));
  // Korrekte Fallback-Adresse bei vorhandenem OLED.
  display.allocationOK=true;setup();assert(display.lastAddress==0x3c && screen("SHOCKBOX"));
  char limited[3];uiFormatDuration(limited,sizeof(limited),1.25f);assert(!strcmp(limited,"1."));
  std::cout << "OK: Native 8x13 fixed-width font and 2-pixel row spacing, Waveform preview (duty, count, zero, dense, live edit), English UI, 3-row layout, menu navigation, swapped encoder pins, Dauerformat, Menue, Encoder, EEPROM-Migration, Modusberechnung, Trigger, beide Pausenmodi, biphasische Musterpaare, BBM, MBB, LED, Timing-Ablehnung, kein Dauertrigger, OLED-ACK-Fallback und Startsperre bei Display-Fehler.\n";
}
