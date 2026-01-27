/**
AMS 1117
NANO 5V →  10µF(+) → 220nF(ceramic) → VIN(AMS 1117)
NANO GND → 10µF(-) → 220nF(ceramic) → GND(AMS 1117)
VOUT → 10µF(+) → 220nF(ceramic) → VCC (74HC4050) 
               →                → Common GND
     → 10µF(+) → 220nF(ceramic) → 3V3 (Radio) 
               →                → Common GND
               
*/


/**
  Radio Pins
  Pins (left)              Antenna (right)
  GND    → GND             3V3     → 3v3 From AMS 1117 VOUT
  CE(Y)  → 3Y → 3A →  7    CSN(G)  → 4Y → 4A → 10
  SCK(O) → 1Y → 1A → 13    MOSI(B) → 2Y → 2A → 11 
  MISO(P)   → 12           IRQ     → 3 or 4 (optional)

  220nF(ceramic) between 3V3 and GND
  47uF black     between 3V3 and GND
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
220nF(ceramic) between VCC and GND


Inputs (A): 3, 5, 7, 9, 11, 14
Outputs (Y): 2, 4, 6, 10, 12, 15
NC (no connect): 13, 16
*/

/**
Relay
VCC → 5V
GND → GND
IN  → 6(Nano)   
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
constexpr const byte ADDR_MAIN[5] = {'M','A','I','N','0'};; // this node (listening pipe), Check if string works
// extern const byte ADDR_ROOM[6]; // peer node (writing pipe)

// --- RF settings ---
// Must match the room node settings
constexpr uint8_t           RF_CHANNEL = 90;            // same as room node
constexpr rf24_datarate_e   RF_RATE    = RF24_1MBPS;    // <<< CHANGED: match room node
constexpr rf24_pa_dbm_e     RF_POWER   = RF24_PA_MAX;   // can stay MAX for the PA+LNA module

