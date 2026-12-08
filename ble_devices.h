#pragma once

#include "types.h"
#include <string>

extern BleDev bleDevs[MAX_BLE_DEVS];

void trackBleDevice(const NimBLEAdvertisedDevice* dev, const std::string* md);
