/**
AMS 1117
NANO 5V →  10µF(+) → 220nF(ceramic) → VIN(AMS 1117)
NANO GND → 10µF(-) → 220nF(ceramic) → GND(AMS 1117)
VOUT → 10µF(+) → 220nF(ceramic) → VCC (74HC4050) 
*/


/**
  Radio Pins
  Pins (left)              Antenna (right)
  GND    → GND             3V3     → 3v3
  CE(Y)  → 3Y → 3A →  9    CSN(G)  → 4Y → 4A → 10
  SCK(O) → 1Y → 1A → 13    MOSI(B) → 2Y → 2A → 11 
  MISO(P)   → 12           IRQ     → 3 or 4 (optional)
// **/
// constexpr uint8_t RF_CE_PIN       = 9;
// constexpr uint8_t RF_CSN_PIN      = 10;
// constexpr uint8_t RF_CHANNEL      = 90;
// constexpr uint8_t NODE_ID         = 1;


/**
74HC4050 Shifter
            ┌─U─┐   (notch at top = pin 1 side)
 VCC   1 ───┤   ├── 16  NC
 1Y    2 ───┤   ├── 15  6Y
 1A    3 ───┤   ├── 14  6A
 2Y    4 ───┤   ├── 13  NC
 2A    5 ───┤   ├── 12  5Y
 3Y    6 ───┤   ├── 11  5A
 3A    7 ───┤   ├── 10  4Y
 GND   8 ───┤   ├──  9  4A
            └───┘
Pin 1 = VCC (power it at 3.3 V for level-shifting 5V→3.3V)
Pin 8 = GND

Inputs (A): 3, 5, 7, 9, 11, 14
Outputs (Y): 2, 4, 6, 10, 12, 15
NC (no connect): 13, 16

Example mapping for your Nano → nRF24L01 (down-shift 5V → 3.3V)
SCK (Nano D13) → 1A (pin 3); 1Y (pin 2) → nRF SCK
MOSI (Nano D11) → 2A (pin 5); 2Y (pin 4) → nRF MOSI
CE (e.g., Nano D9) → 3A (pin 7); 3Y (pin 6) → nRF CE
CSN (Nano D10) → 4A (pin 9); 4Y (pin 10) → nRF CSN
MISO from nRF (3.3 V) can go directly to the Nano (no shifter needed).
*/



// =============================================================
// File: Config.h
// =============================================================
#pragma once
#include <Arduino.h>
#include <RF24.h>

// --- Pins ---
constexpr uint8_t PIN_CE    = 7;   // nRF24 CE (through 74HC4050)
constexpr uint8_t PIN_CSN   = 10;  // nRF24 CSN (through 74HC4050)
constexpr uint8_t PIN_RELAY = 6;   // Relay IN (likely LOW-trigger)

// Active level for your relay board
constexpr bool RELAY_ACTIVE_LOW = true; // set to false if your board is HIGH-trigger

// --- RF24 addresses (5 bytes) ---
extern const byte ADDR_MAIN[6]; // this node (listening pipe)
extern const byte ADDR_ROOM[6]; // peer node (writing pipe)

// --- RF settings ---
constexpr uint8_t           RF_CHANNEL = 90;            // 0..125, avoid WiFi (2.4 GHz)
constexpr rf24_datarate_e   RF_RATE    = RF24_250KBPS;  // better range/stability
constexpr rf24_pa_dbm_e     RF_POWER   = RF24_PA_MAX;   // PA/LNA module: MAX
