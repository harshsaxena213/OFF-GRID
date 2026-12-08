#include "mesh_nodes.h"
#include "state.h"

Node nodes[MAX_NODES];

uint8_t countOnline() {
  uint32_t now = millis();
  uint8_t c = 0;
  for (auto& n : nodes) {
    if (n.used && now - n.last < NODE_TIMEOUT_MS) c++;
  }
  return c;
}

const char* quality(float rssi) {
  if (rssi >= -65) return "strong";
  if (rssi >= -80) return "good";
  if (rssi >= -90) return "weak";
  return "edge of range";
}

void handleBeacon(const Packet& p) {
  if (p.len < 9) return;
  uint32_t id = ((uint32_t)p.data[1] << 16) | ((uint32_t)p.data[2] << 8) | p.data[3];
  if (id == nodeId) return;
  uint16_t seq = ((uint16_t)p.data[4] << 8) | p.data[5];
  uint32_t now = millis();

  size_t nl = p.len - 9;
  if (nl > MAX_NAME) nl = MAX_NAME;
  char nm[MAX_NAME + 1];
  memcpy(nm, &p.data[9], nl);
  nm[nl] = 0;

  bool isNew = false;
  int r = p.rssi;

  portENTER_CRITICAL(&dataMux);
  Node* n = nullptr;
  for (auto& x : nodes) {
    if (x.used && x.id == id) { n = &x; break; }
  }
  if (!n) {
    for (auto& x : nodes) {
      if (!x.used) { n = &x; break; }
    }
    if (!n) {
      n = &nodes[0];
      for (auto& x : nodes) {
        if (x.last < n->last) n = &x;
      }
    }
    memset(n, 0, sizeof(*n));
    n->used    = true;
    n->id      = id;
    n->lastSeq = -1;
    n->rssiMin = 0;
    n->rssiMax = -127;
    n->first   = now;
    isNew = true;
  }

  n->kind = p.data[6];
  n->nb   = p.data[7];
  n->q    = p.data[8];
  memcpy(n->name, nm, nl + 1);
  n->last = now;
  n->raw++;

  n->rssiLast = r;
  n->rssiAvg  = (n->raw == 1) ? (float)r : 0.8f * n->rssiAvg + 0.2f * r;
  if (r < n->rssiMin) n->rssiMin = r;
  if (r > n->rssiMax) n->rssiMax = r;

  if ((int32_t)seq != n->lastSeq) {
    if (n->lastSeq >= 0) {
      uint16_t gap = (uint16_t)(seq - (uint16_t)n->lastSeq);
      if (gap >= 2 && gap <= 200) n->lost += gap - 1;
    }
    n->uniq++;
    n->lastSeq = seq;
  }
  portEXIT_CRITICAL(&dataMux);

  if (isNew) {
    Serial.printf("* found %s #%06X at %d dBm\n", nm, (unsigned)id, r);
  }
}
