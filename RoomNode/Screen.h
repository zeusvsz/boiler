#pragma once
#include <Arduino.h>

void screenBegin();
void screenControllerInit();
void screenShowStatus(float currentTemp, float targetTemp, int batteryPercent);
void screenUpdateTargetDisplay(float targetTemp, float currentTemp);
void screenTick();
bool screenIsActive();
void screenShutdown();
void screenBootAnimation(void (*blinkFn)());
