#pragma once

#include "types.h"

void sendJson(int code, const String& body, bool cors);
void jsonErr(int code, const char* msg);
void jsonOk(const char* msg);
