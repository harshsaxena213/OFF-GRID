#pragma once

#include "types.h"

extern StoredKey keys[MAX_KEYS];
extern uint32_t  keyReqs[MAX_KEYS];
extern uint32_t  keyLast[MAX_KEYS];

void loadKeys();
void saveKeys();
bool ctEq(const char* a, const char* b);
bool adminOK();
bool postOK();
bool apiAuth();
