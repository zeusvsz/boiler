#include "Radio.h"
#include "Config.h"
#include <SPI.h>
#include <RF24.h>

static RF24 rf(RF_CE_PIN, RF_CSN_PIN);

bool radioBegin() {
  if (!rf.begin()) return false;

  rf.setChannel(RF_CHANNEL);
  rf.setDataRate(RF24_1MBPS);     // balance range/current
  rf.setPALevel(RF24_PA_MIN);     // start low to save power
  rf.setAutoAck(true);
  rf.setRetries(5, 15);           // 5x retry, 15*250µs delay
  rf.setCRCLength(RF24_CRC_16);
  rf.enableDynamicPayloads();

  rf.openWritingPipe(ADDR_MAIN);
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

