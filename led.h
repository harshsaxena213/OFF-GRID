#pragma once

#include "config.h"

void ledBegin();
void ledSet(bool on);
void ledNotify(uint8_t blinks, uint16_t onMs, uint16_t offMs);
void ledTick();
