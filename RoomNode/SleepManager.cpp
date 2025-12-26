#include "SleepManager.h"
#include "Config.h"
#include <LowPower.h>

static uint8_t blinkCount = 0;

void sleepManagerInit() {
  blinkCount = 0;
}

void sleepResetBlinkCounter() {
  blinkCount = 0;
}

void serialPrepareForSleep() {
  Serial.flush();
  Serial.end();
  pinMode(TX_PIN, OUTPUT);
  digitalWrite(TX_PIN, HIGH); // keep TX idle-high during sleep
}

void serialReinit() {
  Serial.begin(SERIAL_BAUD);
  delay(20);
}

WakeReason sleepOrButtons(uint8_t seconds, volatile bool& wakeDec, volatile bool& wakeInc) {
  wakeDec = false;
  wakeInc = false;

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
