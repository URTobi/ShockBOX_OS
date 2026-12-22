#ifndef UI_H
#define UI_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 display;
enum UiMenu : uint8_t { MENU_MAIN, MENU_SHOCK, MENU_SYSTEM, MENU_CONTROL };
const __FlashStringHelper* uiMenuLabel(UiMenu menu, uint8_t index);
uint8_t uiMenuCount(UiMenu menu);
bool uiInit();
void uiDrawHome();
void uiFormatUnsigned(char* buf, size_t size, uint16_t number, const char* suffix = "");
void uiFormatDuration(char* buf, size_t size, float seconds);
void uiDrawMenu(UiMenu menu, int selected);
void uiDrawEdit(const __FlashStringHelper* name, const char* valueStr, float percent = -1);
void uiDrawShockEdit(const __FlashStringHelper* name, const char* valueStr, bool showCount);
void uiDrawShock();
void uiDrawNotice(const __FlashStringHelper* message);

#endif
