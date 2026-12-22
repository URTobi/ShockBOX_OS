# Shockbox Nano – native monospaced menu font

Complete Visual Studio Code / PlatformIO C++ project based on `Schockbox_Nano_VSC_Waveform`.

## Typography and menu layout

- Menu and edit labels use a native 1-bit bitmap font derived from Noto Sans Mono Regular, rasterized at 13 pixels. Each character has the same 8-pixel advance and is drawn directly; no 2x scaling or horizontally squeezed text remains in the menu.
- Three menu rows remain visible. Each selected-row highlight is now 15 pixels high, one pixel less than before. The 17-pixel row pitch produces a 2-pixel gap rather than 1 pixel. The 12-pixel header and its small font remain unchanged.
- `Pulse Count` is abbreviated to `Pulse #`, and the corresponding derived-value/error labels are shortened to fit. `Shock Settings` and `System Settings` fit in full without compression.
- Larger edit values and notices use the same fixed-width font. The wave shape, graph coordinates, home layout and numeric context labels remain unchanged.
- The 72-glyph bitmap subset occupies 936 bytes in program flash (`PROGMEM` on AVR). It needs no new framebuffer and no additional font table in SRAM. `menu_font.cpp` and `menu_font.h` are required for the project. Attribution and licensing for the source font are in `licenses/Noto-Sans-Mono-OFL.txt`.

`Menu_Font_Preview.png` shows a simulated image rendered from the actual font bitmaps and display coordinates. Small header text is approximated in the simulation. The physical screen remains 128×64 pixels, so visible pixel edges are unavoidable; this revision uses the native resolution rather than doubling the old small font.

## Install and test

Extract the archive, open the folder containing `platformio.ini` in VS Code and build/upload (board `nanoatmega328`). If copying to an existing project, include the two new `menu_font.*` files plus the updated `ui.cpp` and `main.cpp`.

PC C++ tests verify the 8×13 glyph bounds, uniform advance, three visible menu rows, 15-pixel highlights, full labels with no truncation, previous live waveform preview, menu navigation, EEPROM settings and the pulse-driver regression tests. Pins, pulse driver, scrambler, LED/button handling, timing, encoder algorithm and EEPROM source files are byte-for-byte unchanged. No real AVR build or physical OLED test was available. Test the display first with the passive test rig's power stage disconnected.

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itests -Isrc src/*.cpp tests/test.cpp -o /tmp/font_test && /tmp/font_test
```
