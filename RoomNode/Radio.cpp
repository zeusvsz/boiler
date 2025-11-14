#include "Radio.h"
#include "Config.h"
#include <SPI.h>
#include <RF24.h>

static RF24 rf(RF_CE_PIN, RF_CSN_PIN);

// Simple addressing: one writing pipe per gateway
// Five bytes required by nRF24; use fixed "PIPE0" and nodeId in payload.
static const uint8_t GATEWAY_ADDR[5] = {'G','A','T','E','0'};

bool radioBegin() {
  if (!rf.begin()) return false;

  rf.setChannel(RF_CHANNEL);
  rf.setDataRate(RF24_1MBPS);     // balance range/current
  rf.setPALevel(RF24_PA_MIN);     // start low to save power
  rf.setAutoAck(true);
  rf.setRetries(5, 15);           // 5x retry, 15*250µs delay
  rf.setCRCLength(RF24_CRC_16);
  rf.enableDynamicPayloads();

  rf.openWritingPipe(GATEWAY_ADDR);
  rf.stopListening();
  return true;
}

void radioSleep() {
  rf.powerDown(); // ~0.9µA on radio
}

void radioWake() {
  rf.powerUp();
  delay(3);       // tpd2stby ~1.5ms; 3ms is safe
}

bool radioSendStatus(const RoomStatusMsg& m) {
  return rf.write(&m, sizeof(m)); // returns true on ACK
}

