#pragma once
#include <Arduino.h>
#include "CommunicationProtocol.h"

struct RoomNodeState {
  uint8_t id = 0;
  bool heating = false;
  bool inUse = false;
  bool bootRegistered = false;
};

void initRoomTracker();
void upsertRoomNode(uint8_t nodeId, bool heating, EventKind event);
bool anyRoomHeating();
