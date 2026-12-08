#pragma once

#include "config.h"
#include <NimBLEDevice.h>

typedef void (*JsonWriter)(String&, const char*);

struct Packet {
  uint8_t len;
  int8_t  rssi;
  bool    beacon;
  uint8_t data[MAX_PAYLOAD];
};

struct Node {
  bool     used;
  uint32_t id;
  char     name[MAX_NAME + 1];
  uint8_t  kind;
  int8_t   rssiLast, rssiMin, rssiMax;
  float    rssiAvg;
  uint32_t raw, uniq, lost;
  int32_t  lastSeq;
  uint8_t  nb, q;
  uint32_t first, last;
};

struct BleDev {
  bool          used;
  NimBLEAddress addr;
  char          name[21];
  int8_t        rssi, rssiMax;
  uint16_t      company;
  uint32_t      count, last;
};

struct MsgEntry {
  uint32_t t;
  int8_t   rssi;
  uint8_t  hops;
  bool     mine;
  char     text[96];
};

struct Assembly {
  bool     used;
  uint32_t msgId;
  uint8_t  total;
  uint8_t  got;
  uint8_t  clen[MAX_FRAGS];
  uint8_t  chunk[MAX_FRAGS][MAX_CHUNK];
  uint32_t started;
};

struct StoredKey {
  char key[40];
  char label[21];
};
