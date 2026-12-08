#include "ble_devices.h"
#include "state.h"

BleDev bleDevs[MAX_BLE_DEVS];

void trackBleDevice(const NimBLEAdvertisedDevice* dev, const std::string* md) {
  NimBLEAddress a = dev->getAddress();
  int rssi = dev->getRSSI();

  uint16_t company = 0;
  if (md && md->size() >= 2) company = (uint8_t)(*md)[0] | ((uint16_t)(uint8_t)(*md)[1] << 8);

  char nm[21];
  nm[0] = 0;
  if (dev->haveName()) {
    std::string n = dev->getName();
    strncpy(nm, n.c_str(), 20);
    nm[20] = 0;
  }
  uint32_t now = millis();

  portENTER_CRITICAL(&dataMux);
  BleDev* d = nullptr;
  for (auto& x : bleDevs) {
    if (x.used && x.addr == a) { d = &x; break; }
  }
  if (!d) {
    for (auto& x : bleDevs) {
      if (!x.used) { d = &x; break; }
    }
    if (!d) {
      d = &bleDevs[0];
      for (auto& x : bleDevs) {
        if (x.last < d->last) d = &x;
      }
    }
    d->used    = true;
    d->addr    = a;
    d->name[0] = 0;
    d->company = 0;
    d->count   = 0;
    d->rssiMax = -127;
  }
  d->rssi = (int8_t)rssi;
  if (rssi > d->rssiMax) d->rssiMax = (int8_t)rssi;
  d->count++;
  d->last = now;
  if (company) d->company = company;
  if (nm[0]) memcpy(d->name, nm, sizeof(nm));
  portEXIT_CRITICAL(&dataMux);
}
