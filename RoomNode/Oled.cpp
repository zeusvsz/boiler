#include "Oled.h"
#include "Config.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static Adafruit_SSD1306 g_display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

Adafruit_SSD1306& oled() { return g_display; }

bool oledBegin() {
  if (!g_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    return false;
  }
  g_display.clearDisplay();
  g_display.setTextColor(SSD1306_WHITE);
  // g_display.setCP437(true); // leave commented; not in your default build
  oledOff(); // start off to save power
  return true;
}

void oledOn()  { g_display.ssd1306_command(SSD1306_DISPLAYON); }
void oledOff() { g_display.ssd1306_command(SSD1306_DISPLAYOFF); }

void oledClearBuffer() {
  g_display.clearDisplay();
}

void oledClear() {
  g_display.clearDisplay();
  g_display.display();
}
