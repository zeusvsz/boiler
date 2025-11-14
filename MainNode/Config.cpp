// =============================================================
// File: Config.cpp
// =============================================================
#include "Config.h"


// 5-byte ASCII addresses (null-terminated for convenience)
const byte ADDR_MAIN[6] = "MAIN1"; // this node listens here
const byte ADDR_ROOM[6] = "ROOM1"; // we write to the room node here