#pragma once

#include "types.h"

extern MsgEntry msgRing[MSG_RING];
extern uint32_t msgCount;

void pushMsg(const uint8_t* name, size_t nl, const uint8_t* text, size_t tl,
             int hops, int rssi, bool mine);
void assemble(uint32_t msgId, uint8_t idx, uint8_t total,
              const uint8_t* chunk, uint8_t clen, int hops, int rssi);
void sendText(const String& text);
bool latestMessage(MsgEntry& out, uint32_t& count);
