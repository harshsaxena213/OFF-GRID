#include "seen_cache.h"

static uint32_t seen[SEEN_SIZE];
static uint16_t seenPos = 0;

void seenInit() {
  memset(seen, 0xFF, sizeof(seen));
}

bool seenCheckAndAdd(uint32_t key) {
  for (uint16_t i = 0; i < SEEN_SIZE; i++) {
    if (seen[i] == key) return true;
  }
  seen[seenPos] = key;
  seenPos = (seenPos + 1) % SEEN_SIZE;
  return false;
}
