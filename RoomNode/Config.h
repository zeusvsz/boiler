#pragma once
#include <Arduino.h>

// --- Pins ---
constexpr uint8_t PIN_BUTTON_DEC  = 2;  // existing
constexpr uint8_t PIN_BUTTON_INC  = 3;  // new
  // Serial
constexpr uint8_t TX_PIN          = 1;
  // Temperature
constexpr uint8_t ONE_WIRE_BUS    = 5;
constexpr uint8_t DS18B20_POWER   = 6;
  // LED
constexpr uint8_t LED_PIN         = 7;


// --- Display ---
constexpr uint8_t  SCREEN_WIDTH   = 128;
constexpr uint8_t  SCREEN_HEIGHT  = 32;
constexpr uint8_t  OLED_ADDR      = 0x3C;
constexpr uint16_t OLED_SHOW_MS   = 5000; // ms on after wake

// --- App ---
constexpr float   DEFAULT_TARGET_TEMP = 22.0;
constexpr float   TEMP_STEP           = 0.5;
constexpr float   TARGET_MIN          = 5.0;
constexpr float   TARGET_MAX          = 30.0;
constexpr uint8_t LOOP_TIMEOUT        = 20.0;
constexpr uint8_t BLINK_TIMEOUT_MS    = 3000; //ms
constexpr int     SERIAL_BAUD         = 9600;


// --- Sensor performance ---
// 9-bit  ≈ 94 ms, 10-bit ≈ 188 ms, 11-bit ≈ 375 ms, 12-bit ≈ 750 ms
constexpr uint8_t DS_RESOLUTION_BITS = 12;   // choose 9 for snappier wake
