#pragma once
#include <Arduino.h>


// --- Pins ---
constexpr uint8_t PIN_BUTTON_DEC  = 2; 
constexpr uint8_t PIN_BUTTON_INC  = 3;  
// Serial Pin
constexpr uint8_t TX_PIN          = 1;
/**
  Temperature Pins
  Looking at flat part, pins down: 
  GND → GND, ONE_WIRE_BUS(DATA) → 5, PWR → 6
  4.7 kΩ resistor Between ONE_WIRE_BUS and PWR
**/
constexpr uint8_t ONE_WIRE_BUS    = 5;
constexpr uint8_t DS18B20_POWER   = 6;
/**
  LED Pins
  Long leg (Anode +) → Resistor → 7
  Short leg (Cathode -) → GND
**/
constexpr uint8_t LED_PIN         = 7;
/**
  Radio Pins
  Pins (left)   Antenna (right)
  GND       → GND   3V3  → 3v3
  CE(P)     → 9     CSN(Br)  → 10
  SCK(Gy)   → 13    MOSI(Bl) → 11 
  MISO(Gy)  → 12    IRQ(W)   → 3 or 4 (optional)
**/
constexpr uint8_t RF_CE_PIN       = 9;
constexpr uint8_t RF_CSN_PIN      = 10;
constexpr uint8_t RF_CHANNEL      = 90;
constexpr uint8_t NODE_ID         = 1;

// --- Display ---
constexpr uint8_t  SCREEN_WIDTH   = 128;
constexpr uint8_t  SCREEN_HEIGHT  = 32;
constexpr uint8_t  OLED_ADDR      = 0x3C;
constexpr uint16_t OLED_SHOW_MS   = 5000; // ms on after wake
// VCC → 3.3 V
// GND → GND
// SDA → A4
// SCL → A5

// --- App ---
constexpr float   DEFAULT_TARGET_TEMP = 22.0;
constexpr float   TEMP_STEP           = 0.5;
constexpr float   TARGET_MIN          = 5.0;
constexpr float   TARGET_MAX          = 30.0;
constexpr uint8_t TEMP_READ_TIMEOUT   = 20.0;
constexpr uint8_t BLINK_TIMEOUT_S     = 2;
constexpr int     SERIAL_BAUD         = 9600;


// --- Sensor performance ---
// 9-bit  ≈ 94 ms, 10-bit ≈ 188 ms, 11-bit ≈ 375 ms, 12-bit ≈ 750 ms
constexpr uint8_t DS_RESOLUTION_BITS = 12;   // choose 9 for snappier wake

// --- Main radio address
constexpr const byte ADDR_MAIN[5] = {'M','A','I','N','0'};; // this node (listening pipe), Check if string works
