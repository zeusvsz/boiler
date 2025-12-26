#include "Radio.h"

bool Radio::begin() {
  if (!_rf.begin()) { _ok = false; return false; }

  _rf.setAddressWidth(5);
  _rf.setPALevel(RF_POWER);
  _rf.setDataRate(RF_RATE);
  _rf.setChannel(RF_CHANNEL);
  _rf.setCRCLength(RF24_CRC_16);
  _rf.setRetries(5, 15);         // delay=5 (1500 µs), count=15
  _rf.setAutoAck(true);
  _rf.enableDynamicPayloads();

  // Pipes
  _rf.openReadingPipe(1, ADDR_MAIN);  // listen here

  // _rf.openWritingPipe(ADDR_ROOM);     // write to peer

  // Clean any garbage in FIFOs before starting
  _rf.flush_rx();
  _rf.flush_tx();

  _rf.startListening();

  _ok = _rf.isChipConnected();
  return _ok;
}

void Radio::printDetails() {
  _rf.printDetails();  // printf_begin() is called in MainNode.ino
}

bool Radio::available() { return _rf.available(); }

size_t Radio::read(uint8_t* buf, size_t maxlen) {
  if (!_rf.available()) return 0;

  uint8_t len = _rf.getDynamicPayloadSize();
  // Guard against corruption/noise: valid payload is 1..
  if (len < 1) {
    _rf.flush_rx();
    return 0;
  }
  if (len > maxlen) len = maxlen;

  _rf.read(buf, len);
  return len;
}

bool Radio::sendPing() {
  static uint8_t seq = 0;
  struct { uint32_t ms; uint8_t id; char tag[4]; } payload;
  payload.ms = millis();
  payload.id = seq++;
  payload.tag[0] = 'P'; payload.tag[1] = 'I'; payload.tag[2] = 'N'; payload.tag[3] = 'G';

  _rf.stopListening();
  const bool ok = _rf.write(&payload, sizeof(payload)); // returns true if ACKed
  _rf.startListening();
  return ok;
}

bool Radio::radioRead(RoomStatusMsg& m) {
  if (!_rf.available()) return false;

  // If multiple packets queued, we read the latest one
  while (_rf.available()) {
    _rf.read(&m, sizeof(m));
  }
  return true;
}
