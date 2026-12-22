#include "ui.h"
#include "config.h"
#include "settings.h"
#include <Wire.h>

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

static bool addressPresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool uiInit() {
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);
#endif
  uint8_t address = OLED_ADDR;
  if (!addressPresent(address)) {
    address = 0x3C;
    if (!addressPresent(address)) return false;
  }
  if (!display.begin(SSD1306_SWITCHCAPVCC, address)) return false;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  return true;
}

static void appendChar(char* buf, size_t size, size_t& pos, char c) {
  if (pos + 1 < size) buf[pos++] = c;
}
static void appendUnsigned(char* buf, size_t size, size_t& pos, uint16_t number) {
  char rev[5];
  uint8_t n = 0;
  do { rev[n++] = '0' + number % 10U; number /= 10U; } while (number);
  while (n) appendChar(buf, size, pos, rev[--n]);
}
void uiFormatUnsigned(char* buf, size_t size, uint16_t number, const char* suffix) {
  if (!size) return;
  size_t pos = 0;
  appendUnsigned(buf, size, pos, number);
  while (*suffix) appendChar(buf, size, pos, *suffix++);
  buf[pos] = 0;
}
void uiFormatDuration(char* buf, size_t size, float seconds) {
  if (!size) return;
  uint16_t hundredths = (uint16_t)(seconds * 100.0f + 0.5f);
  size_t pos = 0;
  appendUnsigned(buf, size, pos, hundredths / 100U);
  appendChar(buf, size, pos, '.');
  appendChar(buf, size, pos, '0' + (hundredths / 10U) % 10U);
  if (hundredths % 10U) appendChar(buf, size, pos, '0' + hundredths % 10U);
  appendChar(buf, size, pos, ' ');
  appendChar(buf, size, pos, 's');
  buf[pos] = 0;
}

uint8_t uiMenuCount(UiMenu menu) {
  switch (menu) {
    case MENU_MAIN: return 3;
    case MENU_SHOCK: return 5;   // Shocktime, Freq, Duty, Scrambler Speed, Back
    case MENU_SYSTEM: return 2;
    case MENU_CONTROL: return 7;
  }
  return 0;
}

const __FlashStringHelper* uiMenuLabel(UiMenu menu, uint8_t index) {
  if (menu == MENU_MAIN) {
    if (index == 0) return F("Shock Settings");
    if (index == 1) return F("System Settings");
    return F("Back");
  }
  if (menu == MENU_SHOCK) {
    switch (index) {
      case 0: return F("Shocktime");
      case 1: return F("Frequency");
      case 2: return F("Duty Cycle");
      case 3: return F("Scrambler Speed");
      default: return F("Back");
    }
  }
  if (menu == MENU_SYSTEM) return index == 0 ? F("Controls") : F("Back");
  switch (index) {
    case 0: return F("Stable Time");
    case 1: return F("Lockout");
    case 2: return F("Steps/Click");
    case 3: return F("Debounce");
    case 4: return F("Long Press");
    case 5: return F("Defaults");
    default: return F("Back");
  }
}

static void menuHeader(const __FlashStringHelper* title) {
  display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(4, 2);
  display.print(title);
  display.setTextColor(SSD1306_WHITE);
}

static void drawPaginationDots(int count, int active) {
  int totalW = count * 6 - 2;
  int startX = (128 - totalW) / 2;
  for (int i = 0; i < count; i++) {
    int x = startX + i * 6;
    if (i == active)
      display.fillCircle(x, 60, 2, SSD1306_WHITE);
    else
      display.drawCircle(x, 60, 2, SSD1306_WHITE);
  }
}

static uint8_t previewCount(uint16_t total) {
  if (total <= 16) return (uint8_t)total;
  uint16_t limit = 16;
  uint8_t count = 16;
  while (total > limit && count < 20) {
    limit *= 2;
    ++count;
  }
  return count;
}

static void drawPulsePreview(uint8_t x, uint8_t top, uint8_t width, uint8_t height) {
  // vereinfacht: nur noch schematische Darstellung
  const uint8_t bottom = top + height - 1;
  display.drawFastHLine(x, bottom, width, SSD1306_WHITE);
  // einfache Pulse-Andeutung
  uint8_t on = constrain(settings.pulseDuty, 1, 50);
  uint8_t barW = (width * on) / 100;
  if (barW > 2) display.fillRect(x + 4, top, barW, height - 2, SSD1306_WHITE);
}

static void rightAligned(const char* value, uint8_t right, uint8_t y) {
  uint8_t length = 0;
  while (value[length]) ++length;
  display.setCursor(right - length * 6, y);
  display.print(value);
}

void uiDrawHome() {
  display.clearDisplay();
  menuHeader(F("SHOCKBOX"));

  char buf[16];
  // Shocktime
  uiFormatDuration(buf, sizeof(buf), settings.shockDuration);
  display.setCursor(4, 16);
  display.print(F("Time "));
  display.print(buf);

  // Frequency
  uiFormatUnsigned(buf, sizeof(buf), settings.freq, " Hz");
  display.setCursor(4, 28);
  display.print(F("Freq "));
  display.print(buf);

  // Duty
  uiFormatUnsigned(buf, sizeof(buf), settings.pulseDuty, "%");
  display.setCursor(4, 40);
  display.print(F("Duty "));
  display.print(buf);

  // Berechnete ON-Time (pro Phase)
  uint32_t periodUs = 1000000UL / settings.freq;
  uint32_t onUs = periodUs * settings.pulseDuty / 100UL;
  uiFormatUnsigned(buf, sizeof(buf), (uint16_t)(onUs > 65535 ? 65535 : onUs), " us");
  display.setCursor(4, 52);
  display.print(F("ON   "));
  display.print(buf);

  display.display();
}

void uiDrawMenu(UiMenu menu, int selected) {
  int count = uiMenuCount(menu);
  const __FlashStringHelper* title = menu == MENU_MAIN ? F("Menu") :
      menu == MENU_SHOCK ? F("Shock Settings") :
      menu == MENU_SYSTEM ? F("System Settings") : F("Controls");
  display.clearDisplay();
  menuHeader(title);

  int start = constrain(selected - 1, 0, max(0, count - 3));
  for (int i = 0; i < 3 && (start + i) < count; i++) {
    int idx = start + i;
    int y = 15 + i * 14;
    bool isSel = (idx == selected);

    if (isSel) {
      display.fillRoundRect(6, y, 116, 13, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.drawRoundRect(6, y, 116, 13, 3, SSD1306_WHITE);
      display.setTextColor(SSD1306_WHITE);
    }
    display.setCursor(12, y + 3);
    display.print(uiMenuLabel(menu, idx));
  }

  if (count > 3) drawPaginationDots(count, selected);

  display.setTextColor(SSD1306_WHITE);
  display.display();
}

void uiDrawEdit(const __FlashStringHelper* name, const char* valueStr, float percent) {
  display.clearDisplay();
  menuHeader(F("Edit"));
  display.setCursor(4, 16);
  display.print(name);
  display.setCursor(4, 32);
  display.print(valueStr);
  if (percent >= 0) {
    display.drawRect(4, 52, 120, 8, SSD1306_WHITE);
    int fill = (int)(118 * constrain(percent, 0.0f, 100.0f) / 100.0f);
    if (fill > 0) display.fillRect(5, 53, fill, 6, SSD1306_WHITE);
  }
  display.display();
}

void uiDrawShockEdit(const __FlashStringHelper* name, const char* valueStr, bool showCount) {
  // nicht mehr verwendet, aber Signatur beibehalten
  uiDrawEdit(name, valueStr, -1);
}

void uiDrawShock() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(40, 28);
  display.print(F("SHOCK"));
  display.display();
}

void uiDrawNotice(const __FlashStringHelper* message) {
  display.clearDisplay();
  menuHeader(F("Error"));
  display.setCursor(4, 18);
  display.print(F("Run stopped"));
  display.setCursor(4, 32);
  display.print(message);
  display.setCursor(4, 46);
  display.print(F("Check setup"));
  display.display();
}
