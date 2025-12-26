// =============================================================
// File: Radio.h
// =============================================================
#pragma once
#include <Arduino.h>
#include <RF24.h>
#include "Config.h"
#include "CommunicationProtocol.h"

class Radio {
  public:
    bool begin();
    void printDetails();
    bool sendPing();
    bool available();
    size_t read(uint8_t* buf, size_t maxlen);
    bool radioRead(RoomStatusMsg& m);
  private:
    RF24 _rf{PIN_CE, PIN_CSN};
    bool _ok = false;
};
