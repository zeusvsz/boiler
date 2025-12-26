#include "Config.h"
#include "TempSensor.h"
#include "Oled.h"
#include "Screen.h"
#include "Logger.h"
#include "Radio.h"
#include "SleepManager.h"


// -------------------- State --------------------
volatile bool wakeDec    = false;
volatile bool wakeInc    = false;
volatile bool heatingIsOn = false;

float targetTemperature = DEFAULT_TARGET_TEMP;
float lastMeasuredTemp  = NAN;     // cached value for instant draw

int batteryLevel = 97;
bool radioOk = false;
RoomCommState commState;

void blink();

// -------------------- Buttons & target --------------------
void isrDec() { wakeDec = true; }
void isrInc() { wakeInc = true; }

static inline void clampTarget() {
  if (targetTemperature < TARGET_MIN) targetTemperature = TARGET_MIN;
  if (targetTemperature > TARGET_MAX) targetTemperature = TARGET_MAX;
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
  screenControllerInit();
  sleepManagerInit();

  // First measurement (blocking on boot is fine), initial screen
  lastMeasuredTemp = readTemperature();
  heatingIsOn = (lastMeasuredTemp < targetTemperature);
  logger("Boot", lastMeasuredTemp, targetTemperature, batteryLevel);
  initRoomCommState(commState, lastMeasuredTemp, targetTemperature, heatingIsOn);

  // --- RADIO init + boot announce ---
  radioOk = radioBegin();
  if (!radioOk) {
    Serial.println(F("RF init failed"));
  } else {
    Serial.println(F("RF ok"));
    sendRoomState(commState,
                  EventKind::Boot,
                  NODE_ID,
                  (uint8_t)batteryLevel,
                  lastMeasuredTemp,
                  targetTemperature,
                  heatingIsOn);
    batteryLevel = 1;
  }
  screenBootAnimation(blink);

  // Screen auto-off timer starts when first shown
  screenShutdown();
  serialPrepareForSleep();
  sleepResetBlinkCounter();
}

// -------------------- Loop --------------------
void loop() {
  // Sleep until blink or a button press
  WakeReason reason = sleepOrButtons(BLINK_TIMEOUT_S, wakeDec, wakeInc);
  // Wake peripherals (UART reinit etc.)
  serialReinit();

  if (reason == WakeReason::TemperatureRead) {
    lastMeasuredTemp = readTemperature();
    heatingIsOn = (lastMeasuredTemp < targetTemperature);
    
    // Send radio message
    sendRoomUpdateIfNeeded(commState,
                           NODE_ID,
                           (uint8_t)batteryLevel,
                           lastMeasuredTemp,
                           targetTemperature,
                           heatingIsOn);
    
    logger("Temperature read", lastMeasuredTemp, targetTemperature, batteryLevel);
  } else if (reason == WakeReason::Blink) {
    if (heatingIsOn) {
      blink();
    }
  }
  
  if (wakeDec || wakeInc || reason == WakeReason::Dec || reason == WakeReason::Inc){
    screenShowStatus(lastMeasuredTemp, targetTemperature, batteryLevel);
  }

  // --- ACTIVE UI PHASE ---
  // Keep running while the screen is on. No blocking delays.
  while (screenIsActive()) {
    // Service the non-blocking timers (calls screenOffCb when time is up)
    screenTick();

    // Handle keypresses that occur while the screen is on
    if (wakeDec || wakeInc) {
      if (wakeDec) { targetTemperature -= TEMP_STEP; }
      if (wakeInc) { targetTemperature += TEMP_STEP; }
      clampTarget();
      logger(wakeDec? "Dec" : "Inc", lastMeasuredTemp, targetTemperature, batteryLevel);
      wakeDec = false;
      wakeInc = false;
      heatingIsOn = (lastMeasuredTemp < targetTemperature);
      
      screenUpdateTargetDisplay(targetTemperature, lastMeasuredTemp);

      // Optional: also refresh current temp on every press
      // float t2 = readTemperatureFast();
      // lastMeasuredTemp = t2;
      // updateCurrentTemp(t2);

      sendRoomUpdateIfNeeded(commState,
                             NODE_ID,
                             (uint8_t)batteryLevel,
                             lastMeasuredTemp,
                             targetTemperature,
                             heatingIsOn);
    }

    // Tiny pause to avoid a tight spin; INC/DEC stay very snappy
    delay(2);
  }

  // --- Screen is now off (callback ran) ---
  screenShutdown();
  serialPrepareForSleep();
  while (digitalRead(PIN_BUTTON_DEC) == LOW || digitalRead(PIN_BUTTON_INC) == LOW) delay(5);
}
