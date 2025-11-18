// =============================================================
// File: MainNode.ino
// Target: Arduino Nano 5V (ATmega328P)
// Hardware: nRF24L01+ (PA+LNA), 74HC4050 level shifter, 5V relay
// Pins: CE=D7, CSN=D10, SPI (MOSI=D11, MISO=D12, SCK=D13), RELAY=D6
// Notes: Button skipped for now. Serial commands control the relay.
//        '1' = ON, '0' = OFF, 't' = toggle, 'p' = ping, 'r' = radio details
// =============================================================

#include <Arduino.h>
#include "Config.h"
#include "Relay.h"
#include "Radio.h"
#include <printf.h>   // from RF24 library (utility)

Relay relay;
Radio radio;

static unsigned long lastStatus = 0;
static const unsigned long STATUS_EVERY = 5000; // ms
bool radioOk = false;

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println(F("\n--- Main Node Boot ---"));

  relay.begin(PIN_RELAY, RELAY_ACTIVE_LOW);
  relay.off(); // safety default

  // Enable RF24 printf backend for printDetails()
  printf_begin();

  radioOk = radio.begin();
  Serial.println(radioOk ? F("RF24: chip connected (init ok)")
                    : F("RF24: NOT responding! Check CE/CSN/SPI & 3.3V rail"));

  radio.printDetails();

  Serial.println(F("Commands: 1=relay on, 0=relay off, t=toggle, p=ping, r=radio details"));
}

void loop() {
  // ---- Handle serial commands ----
  while (Serial.available()) {
    const char c = (char)Serial.read();
    switch (c) {
      case '1': relay.on();  Serial.println(F("Relay ON"));  break;
      case '0': relay.off(); Serial.println(F("Relay OFF")); break;
      case 't': relay.toggle(); Serial.print(F("Relay "));
                Serial.println(relay.state() ? F("ON") : F("OFF")); break;
      case 'p': {
        const bool ack = radio.sendPing();
        Serial.println(ack ? F("Ping ACKed") : F("Ping sent, no ACK (peer likely offline)"));
        break;
      }
      case 'r': radio.printDetails(); break;
      case 'q': {
        radioOk = radio.begin();
        Serial.println(radioOk ? F("RF24: chip connected (init ok)")
                          : F("RF24: NOT responding! Check CE/CSN/SPI & 3.3V rail"));
      }
      default: break;
    }
  }

  if (radioOk) {
    //---- Radio receive (non-blocking) ----
    uint8_t buf[32];
    while (radio.available()) {
      const size_t n = radio.read(buf, sizeof(buf));
      Serial.print(F("RX [")); Serial.print(n); Serial.print(F("]: "));
      for (size_t i = 0; i < n; ++i) { if (buf[i] < 16) Serial.print('0'); Serial.print(buf[i], HEX); Serial.print(' '); }
      Serial.println();
    }
  }

  // // ---- Periodic status ----
  // const unsigned long now = millis();
  // if (now - lastStatus >= STATUS_EVERY) {
  //   lastStatus = now;
  //   Serial.print(F("[Status] Relay="));
  //   Serial.println(relay.state() ? F("ON") : F("OFF"));
  // }
}

