#ifndef CONFIG_H
#define CONFIG_H

// Pins (Arduino Nano)
#define PIN_ENC_A        3
#define PIN_ENC_B        2
#define PIN_ENC_BTN      4
#ifndef PIN_SHOCK_BTN
#define PIN_SHOCK_BTN    A3
#endif
#ifndef PIN_LED
#define PIN_LED          5
#endif
#define PIN_ENABLE_SCR   7
#define PIN_ENABLE_DUM   8
#define PIN_RCLK         10
#define PIN_SER          11
#define PIN_SRCLK        13

#ifndef LED_ACTIVE_LEVEL
#define LED_ACTIVE_LEVEL HIGH
#endif
#ifndef SHOCK_BTN_ACTIVE_LEVEL
#define SHOCK_BTN_ACTIVE_LEVEL LOW
#endif
#define SHOCK_BTN_DEBOUNCE_MS 30UL

#define BBM_MIN_MS 0.1f

// Display
#define SCREEN_WIDTH     128
#define SCREEN_HEIGHT    64
#define OLED_ADDR        0x3D

// Defaults
#define DEFAULT_FREQ           10
#define DEFAULT_SHOCK_DUR      1.0f
#define DEFAULT_PULSE_DUTY     20
#define MAX_SHOCK_DUR          10.0f
#define DEFAULT_DELAY_MAKE     5
#define DEFAULT_DELAY_BREAK    5

#endif
