#include "Config.h"
#include "TempSensor.h"
#include "Oled.h"
#include "Screen.h"
#include "Logger.h"
#include <LowPower.h>
#include <arduino-timer.h>

int batteryLevel = 97;

// -------------------- State --------------------
volatile bool wakeDec = false;
volatile bool wakeInc = false;

float targetTemperature = DEFAULT_TARGET_TEMP;
float lastMeasuredTemp  = NAN;     // cached value for instant draw

enum class WakeReason : uint8_t { Timeout, Dec, Inc };

// -------------------- Soft clock for timers (millis() stops in POWER_DOWN) --------------------
static unsigned long soft_ms = 0;
static unsigned long last_real_ms = 0;
static unsigned long soft_millis() { return soft_ms; }

using TimerT = Timer<16, soft_millis>;
// TimerT timer;

// TimerT::Task screenOffTask{};
// TimerT::Task ledBlinkTask{};
// TimerT::Task tempFetchTask{};

auto timer = timer_create_default(); 
Timer<>::Task screenOffTask;
Timer<>::Task ledBlinkTask;
Timer<>::Task tempFetchTask;

volatile bool screenIsOn = false;
volatile bool heatingIsOn = false;
volatile bool ledIsBlinking = false;

static inline void softTimeInit()  { last_real_ms = millis(); }
static inline void softTimeSync()  { unsigned long now = millis(); soft_ms += (now - last_real_ms); last_real_ms = now; }
static inline void softTimeAdvance(unsigned long ms) { soft_ms += ms; }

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

// -------------------- LED blink timer (200 ms ON every 2000 ms) --------------------
bool ledOffCb(void*) {
  digitalWrite(LED_PIN, LOW);
  return false;                 // one-shot
}

bool ledOnCb(void*) {
  digitalWrite(LED_PIN, HIGH);
  timer.in(200, ledOffCb);      // turn off after 200 ms
  return true;                  // re-run again at the next period
}

void stopLedTimer() {
  if (ledBlinkTask) {
    timer.cancel(ledBlinkTask);
    ledBlinkTask = {};
  }
  digitalWrite(LED_PIN, LOW);
}

void handleLedTimer(bool on) {
    // return false;
  if (on) {
    if (!ledIsBlinking) {
      ledIsBlinking = true;
      if (ledBlinkTask) { timer.cancel(ledBlinkTask); ledBlinkTask = {}; }
      // repeat every 2 seconds
      ledBlinkTask = timer.every(1000, ledOnCb);
    }
  } else {
    ledIsBlinking = false;
    stopLedTimer();
  }
}

// -------------------- Buttons & target --------------------
void isrDec() { wakeDec = true; }
void isrInc() { wakeInc = true; }

static inline void clampTarget() {
  if (targetTemperature < TARGET_MIN) targetTemperature = TARGET_MIN;
  if (targetTemperature > TARGET_MAX) targetTemperature = TARGET_MAX;
}

// -------------------- Async temperature fetch (non-blocking while screen is on) --------------------
static void scheduleTempFetch(uint16_t wait_ms) {
  if (tempFetchTask) { timer.cancel(tempFetchTask); tempFetchTask = {}; }
  tempFetchTask = timer.in(wait_ms, [](void*) -> bool {
    float t = dsFetchC();           // get last conversion result
    if (dsValid(t)) {
      lastMeasuredTemp = t;
      heatingIsOn = (lastMeasuredTemp < targetTemperature);
      handleLedTimer(heatingIsOn);
      if (screenIsOn) {
        updateCurrentTemp(lastMeasuredTemp, targetTemperature); // partial fast repaint
      }
    }
    return false; // one-shot
  });
}

// -------------------- Sleep slices with timer advancement --------------------
static WakeReason sleepOrButtons(uint8_t seconds) {
  wakeDec = wakeInc = false;

  while (seconds > 0 && !wakeDec && !wakeInc) {
    LowPower.powerDown(SLEEP_1S, ADC_OFF, BOD_OFF);
    seconds--;

    // millis() is paused, so advance our soft clock manually and tick timers
    // softTimeAdvance(1000);
    timer.tick();
  }

  if (!wakeDec && !wakeInc) return WakeReason::Timeout;
  return wakeDec ? WakeReason::Dec : WakeReason::Inc;
}

// -------------------- Setup --------------------
void setup() {
  softTimeInit();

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

  drawScreenQuick(lastMeasuredTemp, targetTemperature, batteryLevel);
  // screenIsOn = true;
  // userActivity(); // starts inactivity countdown
  oledClear(); 
  oledOff();

  handleLedTimer(heatingIsOn);     // start/stop LED based on heating state
  serialPrepareForSleep();
}

// -------------------- Loop --------------------
void loop() {
  // Sleep until timeout (30s) or a button press
  WakeReason reason = sleepOrButtons(LOOP_TIMEOUT);

  // Wake peripherals (UART reinit etc.)
  serialReinit();

  // Apply target change immediately if buttons pressed
  // if (reason == WakeReason::Dec) targetTemperature -= TEMP_STEP;
  // if (reason == WakeReason::Inc) targetTemperature += TEMP_STEP;
  if (reason == WakeReason::Timeout) {
    lastMeasuredTemp = readTemperature();
    heatingIsOn = (lastMeasuredTemp < targetTemperature);
    logger("Auto loop", lastMeasuredTemp, targetTemperature, batteryLevel);
  } else {
    // clampTarget();
    drawScreenQuick(lastMeasuredTemp, targetTemperature, batteryLevel);
    screenIsOn = true;
    handleLedTimer(false);
    userActivity(); // starts inactivity countdown
    // logger((reason == WakeReason::Dec) ? "Dec" : "Inc", lastMeasuredTemp, targetTemperature, batteryLevel);
  }
  

  // Show instantly using cached temperature
  // float tempForInstant = isnan(lastMeasuredTemp) ? 0.0f : lastMeasuredTemp;
  

  // // Kick a quick fresh temperature and update only the bottom band
  // float t = readTemperature();
  // lastMeasuredTemp = t;
  // updateCurrentTemp(t, targetTemperature);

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
  handleLedTimer(heatingIsOn);
  // --- Screen is now off (callback ran) ---
  serialPrepareForSleep();
  while (digitalRead(PIN_BUTTON_DEC) == LOW || digitalRead(PIN_BUTTON_INC) == LOW) delay(5);
}

void loopOLd() {
  // Sleep until timeout or button
  WakeReason reason = sleepOrButtons(LOOP_TIMEOUT);

  // WAKE: bring UART up FIRST to avoid gibberish
  serialReinit();

  // Sync soft time to real millis() that passed while we were awake before
  // softTimeSync();
  timer.tick();

  // // Apply button changes
  // if (reason == WakeReason::Dec || reason == WakeReason::Both) targetTemperature -= TEMP_STEP;
  // if (reason == WakeReason::Inc || reason == WakeReason::Both) targetTemperature += TEMP_STEP;
  // if (reason != WakeReason::Timeout) clampTarget();

  // Update heating flag vs. last known temp, manage LED timer
  heatingIsOn = (lastMeasuredTemp < targetTemperature);
  handleLedTimer(heatingIsOn);

  switch (reason) {
    case WakeReason::Timeout: {
      // Periodic loop: take a fresh reading non-blocking (screen may be off)
      uint16_t wait = dsStartConversion(DS_RESOLUTION_BITS);   // 9 or 10 bits for speed
      scheduleTempFetch(wait);
      logger("Auto loop", lastMeasuredTemp, targetTemperature, batteryLevel);
      break;
    }
    case WakeReason::Dec:
    case WakeReason::Inc: {
      // Show instantly using cached temp & new target
      drawScreenQuick(lastMeasuredTemp, targetTemperature, batteryLevel);
      screenIsOn = true;
      userActivity(); // (re)start inactivity countdown

      // // Kick a non-blocking conversion; bottom value updates when ready
      // uint16_t wait = dsStartConversion(9);
      // scheduleTempFetch(wait);
      break;
    }
  }

  // ---------------- Active UI phase (non-blocking) ----------------
  while (screenIsOn) {
    // softTimeSync();
    timer.tick();

    if (wakeDec || wakeInc) {
      if (wakeDec) { targetTemperature -= TEMP_STEP; wakeDec = false; }
      if (wakeInc) { targetTemperature += TEMP_STEP; wakeInc = false; }
      clampTarget();

      updateTargetTempTopLeft(targetTemperature, lastMeasuredTemp);
      heatingIsOn = (lastMeasuredTemp < targetTemperature);
      handleLedTimer(heatingIsOn);
      userActivity(); // extend visibility
      logger((reason == WakeReason::Dec) ? "Dec" : "Inc", lastMeasuredTemp, targetTemperature, batteryLevel);
      // Optionally start another temp conversion on each press:
      // uint16_t wait = dsStartConversion(9);
      // scheduleTempFetch(wait);
    }

    delay(2); // keep it responsive, not busy-waiting
  }

  // Prepare for sleep
  serialPrepareForSleep();

  // // Debounce: wait until both buttons are released
  // while (digitalRead(PIN_BUTTON_DEC) == LOW || digitalRead(PIN_BUTTON_INC) == LOW) {
  //   delay(5);
  // }
}
