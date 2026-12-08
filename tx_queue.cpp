#include "tx_queue.h"

Packet  txq[TX_QUEUE_SIZE];
uint8_t txHead  = 0;
uint8_t txCount = 0;

bool txPush(const Packet& p) {
  if (txCount >= TX_QUEUE_SIZE) return false;
  txq[(txHead + txCount) % TX_QUEUE_SIZE] = p;
  txCount++;
  return true;
}

bool txPushFront(const Packet& p) {
  if (txCount >= TX_QUEUE_SIZE) return false;
  txHead = (txHead + TX_QUEUE_SIZE - 1) % TX_QUEUE_SIZE;
  txq[txHead] = p;
  txCount++;
  return true;
}

bool txPop(Packet& p) {
  if (txCount == 0) return false;
  p = txq[txHead];
  txHead = (txHead + 1) % TX_QUEUE_SIZE;
  txCount--;
  return true;
}
