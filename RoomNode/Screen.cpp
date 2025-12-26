#include "Screen.h"
#include "Oled.h"
#include "Config.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <arduino-timer.h>

static void drawDegreeSymbol(int16_t x, int16_t y) {
  oled().drawCircle(x, y, 1, SSD1306_WHITE);
}

static void drawSunBottomLeft(bool on = true) {
  const int16_t cx = 8;   // center X
  const int16_t cy = SCREEN_HEIGHT - 8; // center Y (bottom-left area)
  const uint8_t r = 3;    // inner circle radius
  const uint8_t rayLen = 3; // length of rays beyond the core

  if (!on) {
    oled().fillRect(0, SCREEN_HEIGHT - 16, 16, 16, SSD1306_BLACK);
    return;
  }

  // Draw small filled circle (sun core)
  oled().fillCircle(cx, cy, r, SSD1306_WHITE);

  // Draw 8 rays (cardinal + diagonal)
  const int8_t dx[8] = { 1, 0, -1,  0,  1, -1, -1,  1 };
  const int8_t dy[8] = { 0, -1,  0,  1, -1, -1,  1,  1 };

  for (uint8_t i = 0; i < 8; i++) {
    int16_t x0 = cx + dx[i] * (r + 1);
    int16_t y0 = cy + dy[i] * (r + 1);
    int16_t x1 = cx + dx[i] * (r + rayLen);
    int16_t y1 = cy + dy[i] * (r + rayLen);
    oled().drawLine(x0, y0, x1, y1, SSD1306_WHITE);
  }
}

void screenBegin() {
  // Placeholder if you later pick a custom font, etc.
}

// internal helper to lay out the whole frame
static void drawFrame(float currentTemp, float targetTemp, int batteryPercent) {
  // ---------- Top row ----------
  oled().setTextSize(1);
  oled().setTextColor(SSD1306_WHITE);

  // Target temperature (top left)
  oled().setCursor(0, 0);
  oled().print(targetTemp, 1);
  int16_t xAfterTarget = oled().getCursorX();
  int16_t yAfterTarget = oled().getCursorY();
  drawDegreeSymbol(xAfterTarget + 2, yAfterTarget);
  oled().setCursor(xAfterTarget + 4, yAfterTarget);
  oled().print("C");

  // Battery percentage (top right)
  char batteryStr[8];
  sprintf(batteryStr, "%d%%", batteryPercent);
  int16_t x1, y1; uint16_t w, h;
  oled().getTextBounds(batteryStr, 0, 0, &x1, &y1, &w, &h);
  oled().setCursor(SCREEN_WIDTH - w - 2, 0);
  oled().print(batteryStr);

  // Bottom row current temp
  oled().setTextSize(2);
  char currentStr[8];
  dtostrf(currentTemp, 4, 1, currentStr);
  int16_t tx1, ty1; uint16_t tw, th;
  oled().getTextBounds(currentStr, 0, 0, &tx1, &ty1, &tw, &th);
  int16_t xCenter = (SCREEN_WIDTH - tw - 12) / 2;
  int16_t yCenter = SCREEN_HEIGHT - 16;
  oled().setCursor(xCenter, yCenter);
  oled().print(currentStr);
  int16_t xAfter = oled().getCursorX();
  int16_t yAfter = oled().getCursorY();
  drawDegreeSymbol(xAfter + 2, yAfter);
  oled().setCursor(xAfter + 4, yAfter);
  oled().print("C");

  drawSunBottomLeft(currentTemp < targetTemp);
}

static void drawScreenQuickInternal(float currentTemp, float targetTemp, int batteryPercent) {
  oledOn();                 // turn panel on immediately
  oledClearBuffer();        // clear back-buffer only
  drawFrame(currentTemp, targetTemp, batteryPercent);
  oled().display();         // push to screen NOW
}

static void updateTargetTempTopLeftInternal(float targetTemp, float currentTemp) {
  // wipe a safe top-left band (height ~8px at textSize=1)
  oled().fillRect(0, 0, SCREEN_WIDTH / 2, 8, SSD1306_BLACK);

  oled().setTextSize(1);
  oled().setTextColor(SSD1306_WHITE);
  oled().setCursor(0, 0);
  oled().print(targetTemp, 1);

  int16_t xT = oled().getCursorX(), yT = oled().getCursorY();
  oled().drawCircle(xT + 2, yT, 1, SSD1306_WHITE); // degree dot
  oled().setCursor(xT + 4, yT);
  oled().print("C");

  // Optionally re-draw bottom-left sun if the clearRect overlapped it
  drawSunBottomLeft(currentTemp < targetTemp);

  oled().display();
}

static void drawStarting() {
  oledOn();                 // turn panel on immediately
  oledClearBuffer();        // clear back-buffer only
  oled().setTextSize(1);
  oled().setTextColor(SSD1306_WHITE);

  oled().setCursor(0, 0);
  oled().print("Szia! Lets' go!");

  oled().display();         // push to screen NOW
}

// ------------------------------------------------------------------
// Screen controller helpers
// ------------------------------------------------------------------

static auto screenTimer = timer_create_default();
static Timer<>::Task screenOffTask;
static bool screenActive = false;

static bool screenOffCb(void*) {
  oledClear();
  oledOff();
  screenActive = false;
  screenOffTask = {};
  return false;
}

static void scheduleScreenOff() {
  if (screenOffTask) {
    screenTimer.cancel(screenOffTask);
    screenOffTask = {};
  }
  screenOffTask = screenTimer.in(OLED_SHOW_MS, screenOffCb);
}

void screenControllerInit() {
  screenActive = false;
  screenOffTask = {};
}

void screenShowStatus(float currentTemp, float targetTemp, int batteryPercent) {
  drawScreenQuickInternal(currentTemp, targetTemp, batteryPercent);
  screenActive = true;
  scheduleScreenOff();
}

void screenUpdateTargetDisplay(float targetTemp, float currentTemp) {
  updateTargetTempTopLeftInternal(targetTemp, currentTemp);
  screenActive = true;
  scheduleScreenOff();
}

void screenTick() {
  screenTimer.tick();
}

bool screenIsActive() {
  return screenActive;
}

void screenShutdown() {
  if (screenOffTask) {
    screenTimer.cancel(screenOffTask);
    screenOffTask = {};
  }
  if (screenActive) {
    oledClear();
    oledOff();
    screenActive = false;
  }
}

void screenBootAnimation(void (*blinkFn)()) {
  drawStarting();
  if (blinkFn) {
    blinkFn();
    delay(1000);
    blinkFn();
    delay(1000);
    blinkFn();
    delay(1000);
  }
}
