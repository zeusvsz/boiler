#include "CommunicationProtocol.h"

// radioWake/radioSleep/radioSendStatus are implemented in Radio.cpp
extern void radioWake();
extern void radioSleep();
extern bool radioSendStatus(const RoomStatusMsg& m);

static inline uint32_t millis_to_s() {
  return (uint32_t)(millis() / 1000UL);
}

static inline void rememberState(RoomCommState& state,
                                 int16_t tempX100,
                                 int16_t targetX100,
                                 bool heatingOn) {
  state.lastTempX100 = tempX100;
  state.lastTargetX100 = targetX100;
  state.lastHeating = heatingOn;
  state.initialized = true;
}

static inline void sendMsg(const RoomStatusMsg& msg) {
  radioWake();
  bool ok = radioSendStatus(msg);
  Serial.print(F("RF send "));
  Serial.print((int)msg.event);
  Serial.println(ok ? F(" ok") : F(" fail"));
  radioSleep();
}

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

void initRoomCommState(RoomCommState& state,
                       float currentTempC,
                       float targetTempC,
                       bool heatingOn) {
  const int16_t tempX100 = (int16_t)(currentTempC * 100);
  const int16_t targetX100 = (int16_t)(targetTempC * 100);
  rememberState(state, tempX100, targetX100, heatingOn);
}

void sendRoomState(RoomCommState& state,
                   EventKind event,
                   uint8_t nodeId,
                   uint8_t batteryPct,
                   float currentTempC,
                   float targetTempC,
                   bool heatingOn) {
  const int16_t tempX100 = (int16_t)(currentTempC * 100);
  const int16_t targetX100 = (int16_t)(targetTempC * 100);
  RoomStatusMsg msg = makeRoomStatusMsg(nodeId,
                                        batteryPct,
                                        heatingOn,
                                        currentTempC,
                                        targetTempC,
                                        millis_to_s(),
                                        event);
  sendMsg(msg);
  rememberState(state, tempX100, targetX100, heatingOn);
}

void sendRoomUpdateIfNeeded(RoomCommState& state,
                            uint8_t nodeId,
                            uint8_t batteryPct,
                            float currentTempC,
                            float targetTempC,
                            bool heatingOn) {
  const int16_t tempX100 = (int16_t)(currentTempC * 100);
  const int16_t targetX100 = (int16_t)(targetTempC * 100);
  if (!state.initialized) {
    rememberState(state, tempX100, targetX100, heatingOn);
    return;
  }

  if (tempX100 != state.lastTempX100 ||
      targetX100 != state.lastTargetX100 ||
      heatingOn != state.lastHeating) {
    sendRoomState(state,
                  EventKind::Update,
                  nodeId,
                  batteryPct,
                  currentTempC,
                  targetTempC,
                  heatingOn);
  }
}
