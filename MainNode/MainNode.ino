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
#include "RoomTracker.h"
#include "CommunicationProtocol.h"
#include <printf.h>   // from RF24 library (utility)

Relay relay;
Radio radio;
bool radioOk = false;

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println(F("\n--- Main Node Boot ---"));

  relay.begin(PIN_RELAY, RELAY_ACTIVE_LOW);
  relay.off(); // safety default
  initRoomTracker();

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
    RoomStatusMsg msg;
    if (radio.radioRead(msg)) {
      float temp   = msg.temp_c_x100    / 100.0f;
      float target = msg.target_c_x100  / 100.0f;
      bool roomHeatingIsOn = isRoomHeating(msg);
      const EventKind event = (msg.event == static_cast<uint8_t>(EventKind::Boot))
                                ? EventKind::Boot
                                : EventKind::Update;

      Serial.print(F("RX node "));
      Serial.print(msg.nodeId);
      Serial.print(F(" temp="));   Serial.print(temp);
      Serial.print(F(" target=")); Serial.print(target);
      Serial.print(F(" batt="));   Serial.print(msg.batteryPct);
      Serial.print(F(" heat="));   Serial.print(roomHeatingIsOn ? F("ON") : F("OFF"));
      Serial.print(F(" ev="));
      Serial.println(event == EventKind::Boot ? F("Boot") : F("Update"));

      upsertRoomNode(msg.nodeId, roomHeatingIsOn, event);

      const bool heatingDemand = anyRoomHeating();
      const bool relayWasOn = relay.state();
      if (heatingDemand && !relayWasOn) {
        relay.on();
        Serial.println(F("Relay ON (rooms requesting heat)"));
      } else if (!heatingDemand && relayWasOn) {
        relay.off();
        Serial.println(F("Relay OFF (no room requests)"));
      }
    }
  }
}
