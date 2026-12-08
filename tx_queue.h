#pragma once

#include "types.h"

extern Packet  txq[TX_QUEUE_SIZE];
extern uint8_t txHead;
extern uint8_t txCount;

bool txPush(const Packet& p);
bool txPushFront(const Packet& p);
bool txPop(Packet& p);
