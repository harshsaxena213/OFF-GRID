#include "config.h"
#include "types.h"
#include "state.h"
#include "seen_cache.h"
#include "tx_queue.h"
#include "mesh_nodes.h"
#include "mesh_protocol.h"
#include "messages.h"
#include "ble_radio.h"
#include "stats.h"
#include "web_server.h"
#include "led.h"
#include "display.h"

void setup() {
  Serial.begin(115200);
  delay(300);

  ledBegin();
  displayBegin();
  displayBootStep("Booting...", 12);

  rxQueue = xQueueCreate(64, sizeof(Packet));
  seenInit();

  nodeId = (uint32_t)((ESP.getEfuseMac() >> 24) & 0xFFFFFF);
  if (nodeId == 0) nodeId = 1;

  sketchSize = ESP.getSketchSize();
  sketchFree = ESP.getFreeSketchSpace();

  displayBootStep("Starting Wi-Fi", 40);
  setupWifiAndWeb();

  displayBootStep("Starting BLE", 75);
  bleBegin();

  displayBootStep("Mesh ready", 100);
  displayBootDone();

  Serial.println();
  Serial.printf("BLE mesh node #%06X ready.\n", (unsigned)nodeId);
  Serial.println("Type a line + Enter to broadcast it. Type /stats for the stats table.");
}

void loop() {
  static uint32_t loops = 0, lastHz = 0;
  loops++;

  Packet p;
  while (xQueueReceive(rxQueue, &p, 0) == pdTRUE) {
    cRxAdverts++;
    handlePacket(p);
  }

  static String line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (line.length() > 0) {
        if (line == "/stats") printStats();
        else sendText(line);
        line = "";
      }
    } else if (line.length() < 200) {
      line += c;
    }
  }

  static uint32_t lastMsgSeen = 0;
  if (msgCount != lastMsgSeen) {
    MsgEntry e;
    uint32_t c = 0;
    if (latestMessage(e, c)) {
      lastMsgSeen = c;
      if (e.mine) ledNotify(1, 150, 0);
      else        ledNotify(3, 70, 90);
    }
  }

  txTick();
  ledTick();
  displayTick();

  static uint32_t lastBeacon = 0, lastStats = 0, lastScanCheck = 0;
  uint32_t now = millis();
  if (now - lastBeacon >= BEACON_MS) {
    lastBeacon = now;
    queueBeacon();
  }
  if (now - lastStats >= STATS_PRINT_MS) {
    lastStats = now;
    printStats();
  }
  if (now - lastHz >= 1000) {
    loopHz = loops;
    loops = 0;
    lastHz = now;
  }

  if (now - lastScanCheck > 5000) {
    lastScanCheck = now;
    bleKeepScanning();
  }

  delay(2);
}
