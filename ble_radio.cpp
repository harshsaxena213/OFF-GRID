#include "ble_radio.h"
#include "state.h"
#include "tx_queue.h"
#include "ble_devices.h"
#include "mesh_nodes.h"
#include <NimBLEDevice.h>
#include <string>

bool advOn = false;
static uint32_t advStart = 0;
static uint32_t curAdvMs = CHAT_ADV_MS;

class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    cAllAdverts++;

    std::string md;
    bool haveMd = dev->haveManufacturerData();
    if (haveMd) md = dev->getManufacturerData();

    trackBleDevice(dev, haveMd ? &md : nullptr);

    if (!haveMd) return;
    if (md.size() < 2 + 1) return;
    if ((uint8_t)md[0] != 0xFF || (uint8_t)md[1] != 0xFF) return;

    size_t n = md.size() - 2;
    if (n > MAX_PAYLOAD) return;

    Packet p;
    p.len    = (uint8_t)n;
    p.rssi   = (int8_t)dev->getRSSI();
    p.beacon = false;
    memcpy(p.data, md.data() + 2, n);
    xQueueSend(rxQueue, &p, 0);
  }
};
static ScanCB scanCb;

void bleBegin() {
  NimBLEDevice::init(NODE_NAME);
  NimBLEDevice::setPower(9);

  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&scanCb, true);
  scan->setActiveScan(false);
  scan->setInterval(SCAN_INTERVAL_MS);
  scan->setWindow(SCAN_WINDOW_MS);
  scan->setMaxResults(0);
  scan->start(0, false);
}

void bleKeepScanning() {
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan->isScanning()) scan->start(0, false);
}

static void startAdv(const Packet& p) {
  std::string s;
  s.push_back((char)0xFF);
  s.push_back((char)0xFF);
  s.append((const char*)p.data, p.len);

  NimBLEAdvertisementData ad;
  ad.setManufacturerData(s);

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->setConnectableMode(BLE_GAP_CONN_MODE_NON);
  adv->setMinInterval(160);
  adv->setMaxInterval(160);
  adv->setAdvertisementData(ad);
  adv->start();
}

void txTick() {
  uint32_t now = millis();

  if (advOn) {
    if (now - advStart >= curAdvMs) {
      NimBLEDevice::getAdvertising()->stop();
      advOn    = false;
      advStart = now;
    }
    return;
  }

  if (now - advStart < 30) return;

  Packet p;
  if (!txPop(p)) return;
  curAdvMs = p.beacon ? BEACON_ADV_MS : CHAT_ADV_MS;
  cTxStarted++;
  startAdv(p);
  advOn    = true;
  advStart = now;
}

void queueBeacon() {
  for (uint8_t i = 0; i < txCount; i++) {
    if (txq[(txHead + i) % TX_QUEUE_SIZE].beacon) return;
  }

  size_t nl = strlen(NODE_NAME);
  if (nl > MAX_NAME) nl = MAX_NAME;

  Packet p;
  p.rssi   = 0;
  p.beacon = true;
  p.data[0] = VER_BEACON;
  p.data[1] = (nodeId >> 16) & 0xFF;
  p.data[2] = (nodeId >> 8) & 0xFF;
  p.data[3] = nodeId & 0xFF;
  p.data[4] = beaconSeq >> 8;
  p.data[5] = beaconSeq & 0xFF;
  p.data[6] = 0;
  p.data[7] = countOnline();
  p.data[8] = txCount;
  memcpy(&p.data[9], NODE_NAME, nl);
  p.len = 9 + nl;
  beaconSeq++;

  txPushFront(p);
}
