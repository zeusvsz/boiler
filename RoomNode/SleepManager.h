#pragma once
#include <Arduino.h>

enum class WakeReason : uint8_t { TemperatureRead, Dec, Inc, Blink };

void sleepManagerInit();
void sleepResetBlinkCounter();
void serialPrepareForSleep();
void serialReinit();
WakeReason sleepOrButtons(uint8_t seconds, volatile bool& wakeDec, volatile bool& wakeInc);
