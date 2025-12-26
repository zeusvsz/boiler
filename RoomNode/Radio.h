#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "CommunicationProtocol.h"

// ---- Configure here (or move to Config.h) ----


bool radioBegin();
void radioSleep();    // power down radio
void radioWake();     // power up radio quickly
bool radioSendStatus(const RoomStatusMsg& m);
