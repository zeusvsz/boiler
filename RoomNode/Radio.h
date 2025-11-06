#pragma once
#include <stdint.h>
#include <stdbool.h>

// ---- Configure here (or move to Config.h) ----


// What we send to the main node
enum class EventKind : uint8_t {
  Boot = 0,
  TempRead = 1,
  ButtonDec = 2,
  ButtonInc = 3,
};

struct __attribute__((packed)) RoomStatusMsg {
  uint8_t  ver;            // protocol version
  uint8_t  nodeId;         // sender
  uint8_t  batteryPct;     // 0..100
  uint8_t  flags;          // bit0 = heatingIsOn
  int16_t  temp_c_x100;    // e.g. 2134 => 21.34°C
  int16_t  target_c_x100;  // "
  uint32_t uptime_s;       // coarse time
  uint8_t  event;          // EventKind
};

bool radioBegin();
void radioSleep();    // power down radio
void radioWake();     // power up radio quickly
bool radioSendStatus(const RoomStatusMsg& m);
