#pragma once

#include "types.h"

extern Node nodes[MAX_NODES];

uint8_t countOnline();
const char* quality(float rssi);
void handleBeacon(const Packet& p);
