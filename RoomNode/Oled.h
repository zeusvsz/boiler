#pragma once
#include <Adafruit_SSD1306.h>

// Initialize and control the OLED
bool  oledBegin();
void  oledOn();
void  oledOff();
void  oledClear();      // clear buffer + show
void  oledClearBuffer();// clear buffer, no show (for custom batching)

// Access the underlying display if you need low-level drawing
Adafruit_SSD1306& oled();
