#pragma once
#include "Arduino.h"
#include "Wire.h"
#include <string>
#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_SWITCHCAPVCC 2
struct Adafruit_SSD1306 {
 std::string text;
 Adafruit_SSD1306(int,int,WireStub*,int){}
 bool begin(int,int){return true;}
 void clearDisplay(){text.clear();}
 void setTextColor(int){}
 void setTextSize(int){}
 void setCursor(int,int){}
 void print(const char* x){text+=x; text+='\n';}
 void display(){}
 void fillRect(int,int,int,int,int){}
 void drawRect(int,int,int,int,int){}
 void drawRoundRect(int,int,int,int,int,int){}
 void fillRoundRect(int,int,int,int,int,int){}
 void fillTriangle(int,int,int,int,int,int,int){}
};
