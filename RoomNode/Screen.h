#pragma once
#include <Arduino.h>

void screenBegin();

// Full screen, no delay, no power-off
void drawScreenQuick(float currentTemp, float targetTemp, int batteryPercent);

// Update only the bottom current temperature (keeps layout stable)
void updateCurrentTemp(float currentTemp, float targetTemp);

void updateTargetTempTopLeft(float targetTemp, float currentTemp);

void drawStarting();
