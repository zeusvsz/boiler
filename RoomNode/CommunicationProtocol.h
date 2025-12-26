#pragma once
#include <Arduino.h>

enum class EventKind : uint8_t {
  Boot   = 0,
  Update = 1,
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

constexpr uint8_t ROOM_STATUS_MSG_VERSION = 1;
constexpr uint8_t ROOM_STATUS_FLAG_HEATING = 0x01;

bool isRoomHeating(const RoomStatusMsg& msg);
void setRoomHeating(RoomStatusMsg& msg, bool heating);
RoomStatusMsg makeRoomStatusMsg(uint8_t nodeId,
                                uint8_t batteryPct,
                                bool heatingOn,
                                float currentTempC,
                                float targetTempC,
                                uint32_t uptimeSeconds,
                                EventKind ev);

struct RoomCommState {
  int16_t lastTempX100 = 0;
  int16_t lastTargetX100 = 0;
  bool lastHeating = false;
  bool initialized = false;
};

void initRoomCommState(RoomCommState& state,
                       float currentTempC,
                       float targetTempC,
                       bool heatingOn);

void sendRoomState(RoomCommState& state,
                   EventKind event,
                   uint8_t nodeId,
                   uint8_t batteryPct,
                   float currentTempC,
                   float targetTempC,
                   bool heatingOn);

void sendRoomUpdateIfNeeded(RoomCommState& state,
                            uint8_t nodeId,
                            uint8_t batteryPct,
                            float currentTempC,
                            float targetTempC,
                            bool heatingOn);
