#include "RoomTracker.h"

constexpr uint8_t MAX_ROOM_NODES = 10;
static RoomNodeState roomNodes[MAX_ROOM_NODES];

void initRoomTracker() {
  for (auto& room : roomNodes) {
    room = RoomNodeState{};
  }
}

void upsertRoomNode(uint8_t nodeId, bool heating, EventKind event) {
  const bool isBoot = (event == EventKind::Boot);
  for (auto& room : roomNodes) {
    if (room.inUse && room.id == nodeId) {
      room.heating = heating;
      if (isBoot && !room.bootRegistered) {
        room.bootRegistered = true;
        Serial.print(F("Room ")); Serial.print(nodeId); Serial.println(F(" boot registered"));
      }
      return;
    }
  }
  for (auto& room : roomNodes) {
    if (!room.inUse) {
      room.inUse = true;
      room.id = nodeId;
      room.heating = heating;
      room.bootRegistered = isBoot;
      Serial.print(F("Tracking new room node "));
      Serial.print(nodeId);
      Serial.println(isBoot ? F(" (boot)") : F(" (update)"));
      return;
    }
  }
  Serial.print(F("Room node table full, cannot track node ")); Serial.println(nodeId);
}

bool anyRoomHeating() {
  for (const auto& room : roomNodes) {
    if (room.inUse && room.heating) {
      return true;
    }
  }
  return false;
}
