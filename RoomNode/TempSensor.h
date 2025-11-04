#pragma once
#include <Arduino.h>

void tempSensorBegin();
float readTemperature();   // powers sensor,  convert (9–10 bit), returns °C

// Start a conversion (non-blocking). Returns the required wait time in ms.
uint16_t dsStartConversion(uint8_t resolutionBits);

// Fetch the last conversion (blocking only a few µs). Returns NAN on error.
float dsFetchC();

// Helper: clamp weird reads (85 or -55) -> NAN
bool dsValid(float tC);
