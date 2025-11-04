#include "Config.h"
#include "TempSensor.h"
#include "Oled.h"
#include "Screen.h"
#include "Logger.h"
#include <LowPower.h>
#include <arduino-timer.h>


// -------------------- State --------------------
volatile bool wakeDec    = false;
volatile bool wakeInc    = false;
volatile bool screenIsOn = false;
volatile bool heatingIsOn = false;

float targetTemperature = DEFAULT_TARGET_TEMP;
float lastMeasuredTemp  = NAN;     // cached value for instant draw

enum class WakeReason : uint8_t { TemperatureRead, Dec, Inc, Blink };

auto timer = timer_create_default(); 
Timer<>::Task screenOffTask;

int batteryLevel = 97;
uint8_t blinkCount  = 0;

// -------------------- Serial helpers --------------------
static inline void serialPrepareForSleep() {
  Serial.flush();
  Serial.end();
  pinMode(TX_PIN, OUTPUT);
  digitalWrite(TX_PIN, HIGH); // keep TX idle-high during sleep
}

static inline void serialReinit() {
  Serial.begin(SERIAL_BAUD);
  delay(20);
}

// -------------------- Screen-off timer --------------------
bool screenOffCb(void*) {
  oledClear();
  oledOff();
  screenIsOn = false;
  return false; // one-shot
}

void scheduleScreenOff(uint16_t ms) {
  if (screenOffTask) { timer.cancel(screenOffTask); screenOffTask = {}; }
  screenOffTask = timer.in(ms, screenOffCb);
}

inline void userActivity() {
  scheduleScreenOff(OLED_SHOW_MS);
}

// -------------------- Buttons & target --------------------
void isrDec() { wakeDec = true; }
void isrInc() { wakeInc = true; }

static inline void clampTarget() {
  if (targetTemperature < TARGET_MIN) targetTemperature = TARGET_MIN;
  if (targetTemperature > TARGET_MAX) targetTemperature = TARGET_MAX;
}

// -------------------- Sleep slices --------------------
static WakeReason sleepOrButtons(uint8_t seconds) {
  wakeDec = wakeInc = false;

  while (seconds > 0 && !wakeDec && !wakeInc) {
    if (seconds >= 8)      { LowPower.powerDown(SLEEP_8S,  ADC_OFF, BOD_OFF); seconds -= 8; }
    else if (seconds >= 4) { LowPower.powerDown(SLEEP_4S,  ADC_OFF, BOD_OFF); seconds -= 4; }
    else if (seconds >= 2) { LowPower.powerDown(SLEEP_2S,  ADC_OFF, BOD_OFF); seconds -= 2; }
    else                   { LowPower.powerDown(SLEEP_1S,  ADC_OFF, BOD_OFF); seconds -= 1; }
  }

  if (!wakeDec && !wakeInc) {
    blinkCount++;
    if (blinkCount * seconds >= TEMP_READ_TIMEOUT) {
      blinkCount = 0;
      return WakeReason::TemperatureRead;
    }
    return WakeReason::Blink;
  }
  blinkCount = 0;
  return wakeDec ? WakeReason::Dec : WakeReason::Inc;
}

// -------------------- Led --------------------
void blink() {
  digitalWrite(LED_PIN, HIGH);
  delay(200);  
  digitalWrite(LED_PIN, LOW);
}

// -------------------- Setup --------------------
void setup() {

  pinMode(PIN_BUTTON_DEC, INPUT_PULLUP);
  pinMode(PIN_BUTTON_INC, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON_DEC), isrDec, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON_INC), isrInc, RISING);

  Serial.begin(SERIAL_BAUD);
  delay(150);

  tempSensorBegin();

  if (!oledBegin()) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  screenBegin();

  // First measurement (blocking on boot is fine), initial screen
  lastMeasuredTemp = readTemperature();
  heatingIsOn = (lastMeasuredTemp < targetTemperature);
  logger("Boot", lastMeasuredTemp, targetTemperature, batteryLevel);

  drawStarting();
  blink();
  delay(1000);
  blink();
  delay(1000);
  blink();
  delay(1000);
  // screenIsOn = true;
  // userActivity(); // starts inactivity countdown
  oledClear(); 
  oledOff();
  serialPrepareForSleep();
  blinkCount = 0;
}

// -------------------- Loop --------------------
void loop() {
  // Sleep until blink or a button press
  WakeReason reason = sleepOrButtons(BLINK_TIMEOUT_S);
  // Wake peripherals (UART reinit etc.)
  serialReinit();

  if (reason == WakeReason::TemperatureRead) {
    lastMeasuredTemp = readTemperature();
    heatingIsOn = (lastMeasuredTemp < targetTemperature);
    logger("Temperature read", lastMeasuredTemp, targetTemperature, batteryLevel);
  } else if (reason == WakeReason::Blink) {
    if (heatingIsOn) {
      blink();
    }
  } else {
    drawScreenQuick(lastMeasuredTemp, targetTemperature, batteryLevel);
    screenIsOn = true;
    userActivity(); // starts inactivity countdown
  }

  // --- ACTIVE UI PHASE ---
  // Keep running while the screen is on. No blocking delays.
  while (screenIsOn) {
    // Service the non-blocking timers (calls screenOffCb when time is up)
    timer.tick();

    // Handle keypresses that occur while the screen is on
    if (wakeDec || wakeInc) {
      if (wakeDec) { targetTemperature -= TEMP_STEP; wakeDec = false; }
      if (wakeInc) { targetTemperature += TEMP_STEP; wakeInc = false; }
      clampTarget();
      heatingIsOn = (lastMeasuredTemp < targetTemperature);
      logger((reason == WakeReason::Dec) ? "Dec" : "Inc",
        lastMeasuredTemp, targetTemperature, batteryLevel);
      updateTargetTempTopLeft(targetTemperature, lastMeasuredTemp);
      userActivity();                 // extend visibility after interaction

      // Optional: also refresh current temp on every press
      // float t2 = readTemperatureFast();
      // lastMeasuredTemp = t2;
      // updateCurrentTemp(t2);
    }

    // Tiny pause to avoid a tight spin; INC/DEC stay very snappy
    delay(2);
  }

  // --- Screen is now off (callback ran) ---
  serialPrepareForSleep();
  while (digitalRead(PIN_BUTTON_DEC) == LOW || digitalRead(PIN_BUTTON_INC) == LOW) delay(5);
}

