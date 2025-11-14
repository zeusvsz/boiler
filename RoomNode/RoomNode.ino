#include "Config.h"
#include "TempSensor.h"
#include "Oled.h"
#include "Screen.h"
#include "Logger.h"
#include "Radio.h"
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

// -------------------- Radio payload helpers -------------------

static inline uint32_t millis_to_s() { return (uint32_t)(millis() / 1000UL); }

static inline RoomStatusMsg makeMsg(EventKind ev) {
  RoomStatusMsg m{};
  m.ver            = 1;
  m.nodeId         = NODE_ID;
  m.batteryPct     = (uint8_t)batteryLevel;
  m.flags          = (heatingIsOn ? 0x01 : 0x00);
  m.temp_c_x100    = (int16_t)(lastMeasuredTemp   * 100);
  m.target_c_x100  = (int16_t)(targetTemperature  * 100);
  m.uptime_s       = millis_to_s();
  m.event          = (uint8_t)ev;
  return m;
}

static inline void sendMsg(const RoomStatusMsg& m) {
  radioWake();
  bool ok = radioSendStatus(m);
  // Optional debug:
  // Serial.print(F("RF send ")); Serial.print((int)m.event); Serial.println(ok ? F(" ok") : F(" fail"));
  radioSleep();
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
    if (blinkCount * BLINK_TIMEOUT_S >= TEMP_READ_TIMEOUT) {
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

  // --- RADIO init + boot announce ---
  if (!radioBegin()) {
    Serial.println(F("RF init failed"));
  } else {
    Serial.println(F("RF ok"));
    sendMsg(makeMsg(EventKind::Boot));
  }

  // -- Boot animation ----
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
    
    // Send radio message
    RoomStatusMsg m{};
    m.ver = 1; m.nodeId = NODE_ID; m.batteryPct = (uint8_t)batteryLevel;
    m.flags = heatingIsOn ? 0x01 : 0x00;
    m.temp_c_x100 = (int16_t)(lastMeasuredTemp * 100);
    m.target_c_x100 = (int16_t)(targetTemperature * 100);
    m.uptime_s = millis_to_s();
    m.event = (uint8_t)EventKind::TempRead;

    radioWake();
    radioSendStatus(m);
    radioSleep();
    
    logger("Temperature read", lastMeasuredTemp, targetTemperature, batteryLevel);
  } else if (reason == WakeReason::Blink) {
    if (heatingIsOn) {
      blink();
    }
  }
  
  if (wakeDec || wakeInc || reason == WakeReason::Dec || reason == WakeReason::Inc){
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
      if (wakeDec) { targetTemperature -= TEMP_STEP; }
      if (wakeInc) { targetTemperature += TEMP_STEP; }
      clampTarget();
      logger(wakeDec? "Dec" : "Inc", lastMeasuredTemp, targetTemperature, batteryLevel);
      wakeDec = false;
      wakeInc = false;
      heatingIsOn = (lastMeasuredTemp < targetTemperature);
      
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
