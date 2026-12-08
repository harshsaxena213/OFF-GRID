#pragma once

#include "types.h"

extern bool advOn;

void bleBegin();
void bleKeepScanning();
void txTick();
void queueBeacon();
