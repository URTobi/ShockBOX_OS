#pragma once
#include "Arduino.h"
#include "Wire.h"
#include "menu_font.h"
#include <string>
#include <vector>
#include <cassert>
#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_SWITCHCAPVCC 2
struct PrintedText {std::string value; int x,y,sx,sy; bool mono; int color;};
struct DrawnLine {int x,y,length; bool horizontal;};
struct DrawnBitmap {int x,y,w,h,color; const uint8_t* data;};
struct DrawnRect {int x,y,w,h,r,color;};
struct Adafruit_SSD1306 {
 std::string text;
 std::vector<PrintedText> prints;
 std::vector<DrawnLine> lines;
 std::vector<DrawnBitmap> bitmaps;
 std::vector<DrawnRect> rectangles;
 bool allocationOK=true;
 int lastAddress=0, x=0, y=0, sx=1, sy=1, color=SSD1306_WHITE;
 Adafruit_SSD1306(int,int,WireStub*,int){}
 bool begin(int,int address){lastAddress=address;return allocationOK;}
 void clearDisplay(){text.clear();prints.clear();lines.clear();bitmaps.clear();rectangles.clear();}
 void setTextColor(int c){color=c;}
 void setTextSize(int n){sx=sy=n;}
 void setTextSize(int w,int h){sx=w;sy=h;}
 void setCursor(int a,int b){x=a;y=b;}
 void print(const char* v){
   int width=(int)std::string(v).size()*6*sx;
   assert(x>=0 && y>=0 && x+width<=128 && y+8*sy<=64);
   prints.push_back({v,x,y,sx,sy,false,color});
   text+=v; text+='\n'; x+=width;
 }
 void drawBitmap(int xx,int yy,const uint8_t* data,int w,int h,int c){
   assert(xx>=0 && yy>=0 && xx+w<=128 && yy+h<=64 && w==MENU_FONT_WIDTH && h==MENU_FONT_HEIGHT);
   bitmaps.push_back({xx,yy,w,h,c,data});
   static const char chars[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz #%()./+-?";
   char glyph=0;
   for(const char* p=chars;*p;++p)if(oledMenuGlyph(*p)==data){glyph=*p;break;}
   assert(glyph);
   if(!prints.empty() && prints.back().mono && prints.back().y==yy &&
      prints.back().x+(int)prints.back().value.size()*MENU_FONT_WIDTH==xx && prints.back().color==c){
      prints.back().value+=glyph; text.pop_back(); text+=glyph; text+='\n';
   }else{
      prints.push_back({std::string(1,glyph),xx,yy,1,1,true,c}); text+=glyph; text+='\n';
   }
 }
 void display(){}
 void drawFastHLine(int x,int y,int n,int){assert(x>=0 && y>=0 && n>0 && x+n<=128 && y<64);lines.push_back({x,y,n,true});}
 void drawFastVLine(int x,int y,int n,int){assert(x>=0 && x<128 && y>=0 && n>0 && y+n<=64);lines.push_back({x,y,n,false});}
 void fillRect(int x,int y,int w,int h,int c){rectangles.push_back({x,y,w,h,0,c});}
 void drawRect(int,int,int,int,int){}
 void drawRoundRect(int,int,int,int,int,int){}
 void fillRoundRect(int x,int y,int w,int h,int r,int c){rectangles.push_back({x,y,w,h,r,c});}
 void fillTriangle(int,int,int,int,int,int,int){}
};
