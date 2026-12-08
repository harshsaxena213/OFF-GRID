#include "messages.h"
#include "state.h"
#include "tx_queue.h"
#include "seen_cache.h"

MsgEntry msgRing[MSG_RING];
uint32_t msgCount = 0;

static Assembly asmSlots[ASM_SLOTS];

void pushMsg(const uint8_t* name, size_t nl, const uint8_t* text, size_t tl,
             int hops, int rssi, bool mine) {
  char buf[96];
  size_t k = 0;
  for (size_t i = 0; i < nl && k < 30; i++) buf[k++] = (char)name[i];
  buf[k++] = ':';
  buf[k++] = ' ';
  for (size_t i = 0; i < tl && k < 95; i++) buf[k++] = (char)text[i];
  buf[k] = 0;

  portENTER_CRITICAL(&dataMux);
  MsgEntry& e = msgRing[msgCount % MSG_RING];
  memcpy(e.text, buf, k + 1);
  e.t    = millis();
  e.rssi = (int8_t)rssi;
  e.hops = (uint8_t)hops;
  e.mine = mine;
  msgCount++;
  portEXIT_CRITICAL(&dataMux);
}

static void printMessage(const uint8_t* body, size_t n, int hops, int rssi) {
  if (n < 1) return;
  size_t nameLen = body[0];
  if (nameLen > n - 1) return;
  cMsgRecv++;
  Serial.print("[");
  Serial.write(body + 1, nameLen);
  Serial.print("] ");
  Serial.write(body + 1 + nameLen, n - 1 - nameLen);
  Serial.printf("   (%d hop%s, %d dBm)\n", hops, hops == 1 ? "" : "s", rssi);
  pushMsg(body + 1, nameLen, body + 1 + nameLen, n - 1 - nameLen, hops, rssi, false);
}

void assemble(uint32_t msgId, uint8_t idx, uint8_t total,
              const uint8_t* chunk, uint8_t clen, int hops, int rssi) {
  uint32_t now = millis();

  for (auto& s : asmSlots) {
    if (s.used && now - s.started > ASM_TIMEOUT_MS) s.used = false;
  }

  Assembly* a = nullptr;
  for (auto& s : asmSlots) {
    if (s.used && s.msgId == msgId) { a = &s; break; }
  }
  if (!a) {
    for (auto& s : asmSlots) {
      if (!s.used) { a = &s; break; }
    }
  }
  if (!a) {
    a = &asmSlots[0];
    for (auto& s : asmSlots) {
      if (s.started < a->started) a = &s;
    }
  }
  if (!(a->used && a->msgId == msgId)) {
    memset(a, 0, sizeof(*a));
    a->used    = true;
    a->msgId   = msgId;
    a->total   = total;
    a->started = now;
  }
  if (a->total != total) return;

  if (!(a->got & (1 << idx))) {
    memcpy(a->chunk[idx], chunk, clen);
    a->clen[idx] = clen;
    a->got |= (1 << idx);
  }

  if (a->got == (uint8_t)((1 << total) - 1)) {
    uint8_t body[MAX_BODY];
    size_t n = 0;
    for (uint8_t i = 0; i < total; i++) {
      memcpy(body + n, a->chunk[i], a->clen[i]);
      n += a->clen[i];
    }
    a->used = false;
    printMessage(body, n, hops, rssi);
  }
}

void sendText(const String& text) {
  const char* name = NODE_NAME;
  size_t nl = strlen(name);
  size_t tl = text.length();

  if (1 + nl + tl > MAX_BODY) {
    Serial.printf("Too long. Max %u bytes of text.\n", (unsigned)(MAX_BODY - 1 - nl));
    return;
  }

  uint8_t body[MAX_BODY];
  body[0] = (uint8_t)nl;
  memcpy(body + 1, name, nl);
  memcpy(body + 1 + nl, text.c_str(), tl);
  size_t n = 1 + nl + tl;

  uint8_t  total = (n + MAX_CHUNK - 1) / MAX_CHUNK;
  uint32_t msgId = esp_random() & 0xFFFFFF;

  Packet pk[MAX_FRAGS];
  for (uint8_t idx = 0; idx < total; idx++) {
    size_t off  = (size_t)idx * MAX_CHUNK;
    size_t clen = min((size_t)MAX_CHUNK, n - off);

    Packet& p = pk[idx];
    p.rssi    = 0;
    p.beacon  = false;
    p.data[0] = (START_TTL << 4) | VER_CHAT;
    p.data[1] = (msgId >> 16) & 0xFF;
    p.data[2] = (msgId >> 8) & 0xFF;
    p.data[3] = msgId & 0xFF;
    p.data[4] = (idx << 4) | total;
    memcpy(&p.data[5], body + off, clen);
    p.len = 5 + clen;

    seenCheckAndAdd(((uint32_t)msgId << 4) | idx);
  }
  for (int i = total - 1; i >= 0; i--) txPushFront(pk[i]);

  cMsgSent++;
  pushMsg((const uint8_t*)name, nl, (const uint8_t*)text.c_str(), tl, 0, 0, true);
  Serial.print("[");
  Serial.print(NODE_NAME);
  Serial.print("] ");
  Serial.println(text);
}

bool latestMessage(MsgEntry& out, uint32_t& count) {
  portENTER_CRITICAL(&dataMux);
  count = msgCount;
  if (count) out = msgRing[(count - 1) % MSG_RING];
  portEXIT_CRITICAL(&dataMux);
  return count > 0;
}
