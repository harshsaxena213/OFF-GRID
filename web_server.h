#pragma once

#include "types.h"
#include <WebServer.h>
#include <Preferences.h>

extern WebServer   server;
extern Preferences prefs;
extern String      apSsid;
extern String      adminPass;

void setupWifiAndWeb();
