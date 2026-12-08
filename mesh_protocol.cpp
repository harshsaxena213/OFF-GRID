#include "mesh_protocol.h"
#include "state.h"
#include "tx_queue.h"
#include "seen_cache.h"
#include "messages.h"
#include "mesh_nodes.h"

void handleChat(const Packet& p) {
  if (p.len < 6 || p.len > MAX_PAYLOAD) return;

  uint8_t ttl = p.data[0] >> 4;
  uint32_t msgId = ((uint32_t)p.data[1] << 16) |
                   ((uint32_t)p.data[2] << 8)  |
                    (uint32_t)p.data[3];
  uint8_t idx   = p.data[4] >> 4;
  uint8_t total = p.data[4] & 0x0F;
  if (total == 0 || total > MAX_FRAGS || idx >= total) return;

  uint32_t key = (msgId << 4) | idx;
  if (seenCheckAndAdd(key)) { cDupFrags++; return; }
  cUniqFrags++;

  if (ttl > 0) {
    Packet r = p;
    r.beacon  = false;
    r.data[0] = ((ttl - 1) << 4) | VER_CHAT;
    if (txPush(r)) cRelayQueued++; else cRelayDropped++;
  }

  assemble(msgId, idx, total, &p.data[5], p.len - 5, START_TTL - ttl, p.rssi);
}

void handlePacket(const Packet& p) {
  if (p.len < 1) return;
  switch (p.data[0] & 0x0F) {
    case VER_CHAT:   handleChat(p);   break;
    case VER_BEACON: handleBeacon(p); break;
    default: break;
  }
}
