#include "CommunicationProtocol.h"

bool isRoomHeating(const RoomStatusMsg& msg) {
  return (msg.flags & ROOM_STATUS_FLAG_HEATING) != 0;
}

void setRoomHeating(RoomStatusMsg& msg, bool heating) {
  if (heating) {
    msg.flags |= ROOM_STATUS_FLAG_HEATING;
  } else {
    msg.flags &= ~ROOM_STATUS_FLAG_HEATING;
  }
}

RoomStatusMsg makeRoomStatusMsg(uint8_t nodeId,
                                uint8_t batteryPct,
                                bool heatingOn,
                                float currentTempC,
                                float targetTempC,
                                uint32_t uptimeSeconds,
                                EventKind ev) {
  RoomStatusMsg msg{};
  msg.ver = ROOM_STATUS_MSG_VERSION;
  msg.nodeId = nodeId;
  msg.batteryPct = batteryPct;
  msg.flags = 0;
  setRoomHeating(msg, heatingOn);
  msg.temp_c_x100 = (int16_t)(currentTempC * 100);
  msg.target_c_x100 = (int16_t)(targetTempC * 100);
  msg.uptime_s = uptimeSeconds;
  msg.event = static_cast<uint8_t>(ev);
  return msg;
}
