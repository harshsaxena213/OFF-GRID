#include "json_sections.h"
#include "json_writer.h"
#include "state.h"
#include "tx_queue.h"
#include "mesh_nodes.h"
#include "ble_devices.h"
#include "ble_radio.h"
#include "messages.h"
#include "web_server.h"
#include <WiFi.h>
#include <NimBLEDevice.h>

static void macFmt(const uint8_t* m, char* out) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

static const char* resetReasonStr() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_EXT:       return "EXT_PIN";
    case ESP_RST_SW:        return "SOFTWARE";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT (low supply voltage)";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "OTHER";
  }
}

static const char* flashModeStr(int m) {
  switch (m) {
    case 0: return "QIO";
    case 1: return "QOUT";
    case 2: return "DIO";
    case 3: return "DOUT";
    default: return "other";
  }
}

void jSystem(String& o, const char* key) {
  oOpen(o, key);
  esp_chip_info_t ci;
  esp_chip_info(&ci);

  fS(o, "chip", ESP.getChipModel());
  fU(o, "revision", ESP.getChipRevision());
  fU(o, "cores", ESP.getChipCores());
  fU(o, "cpu_mhz", ESP.getCpuFreqMHz());
  fU(o, "xtal_mhz", getXtalFrequencyMhz());
  fU(o, "apb_mhz", getApbFrequency() / 1000000);
  fS(o, "sdk", ESP.getSdkVersion());
  fS(o, "reset_reason", resetReasonStr());
  fU(o, "uptime_s", millis() / 1000);

  char b[24];
  snprintf(b, sizeof(b), "%06X", (unsigned)nodeId);
  fS(o, "node_id", b);

  uint8_t m[6];
  esp_read_mac(m, ESP_MAC_WIFI_STA);     macFmt(m, b); fS(o, "mac_wifi_sta", b);
  esp_read_mac(m, ESP_MAC_WIFI_SOFTAP);  macFmt(m, b); fS(o, "mac_wifi_ap", b);
  esp_read_mac(m, ESP_MAC_BT);           macFmt(m, b); fS(o, "mac_bt", b);

  aOpen(o, "features");
  if (ci.features & CHIP_FEATURE_WIFI_BGN) sItem(o, "WiFi");
  if (ci.features & CHIP_FEATURE_BLE)      sItem(o, "BLE");
  if (ci.features & CHIP_FEATURE_BT)       sItem(o, "BT classic");
  if (ci.features & CHIP_FEATURE_EMB_FLASH) sItem(o, "embedded flash");
#ifdef CHIP_FEATURE_EMB_PSRAM
  if (ci.features & CHIP_FEATURE_EMB_PSRAM) sItem(o, "embedded PSRAM");
#endif
#ifdef CHIP_FEATURE_IEEE802154
  if (ci.features & CHIP_FEATURE_IEEE802154) sItem(o, "802.15.4 (Zigbee/Thread)");
#endif
  jEnd(o, ']');

  oOpen(o, "heap");
  fU(o, "total", ESP.getHeapSize());
  fU(o, "free", ESP.getFreeHeap());
  fU(o, "min_free", ESP.getMinFreeHeap());
  fU(o, "max_block", ESP.getMaxAllocHeap());
  jEnd(o, '}');

  oOpen(o, "psram");
  fU(o, "total", ESP.getPsramSize());
  fU(o, "free", ESP.getFreePsram());
  jEnd(o, '}');

  oOpen(o, "flash");
  fU(o, "size", ESP.getFlashChipSize());
  fU(o, "speed_mhz", ESP.getFlashChipSpeed() / 1000000);
  fS(o, "mode", flashModeStr((int)ESP.getFlashChipMode()));
  jEnd(o, '}');

  oOpen(o, "sketch");
  fU(o, "size", sketchSize);
  fU(o, "free", sketchFree);
  jEnd(o, '}');

  fU(o, "tasks", uxTaskGetNumberOfTasks());
  fU(o, "loop_hz", loopHz);
  fU(o, "web_stack_free", uxTaskGetStackHighWaterMark(NULL));

  oOpen(o, "http");
  fU(o, "requests", cHttpReq);
  fU(o, "api_requests", cApiReq);
  fU(o, "auth_failures", cAuthFail);
  jEnd(o, '}');

  jEnd(o, '}');
}

void jSensors(String& o, const char* key) {
  oOpen(o, key);
  fF(o, "temp_c", temperatureRead(), 1);

#if HAS_HALL
  fI(o, "hall", hallRead());
#else
  fN(o, "hall");
#endif

  oOpen(o, "touch");
#if defined(CONFIG_IDF_TARGET_ESP32)
  static const uint8_t touchPins[] = {4, 15, 13, 12, 14, 27, 33, 32};
  for (uint8_t i = 0; i < sizeof(touchPins); i++) {
    char k[12];
    snprintf(k, sizeof(k), "gpio%u", touchPins[i]);
    fI(o, k, (int32_t)touchRead(touchPins[i]));
  }
#endif
  jEnd(o, '}');

  oOpen(o, "adc");
  uint32_t mv = analogReadMilliVolts(ADC_PIN);
  fU(o, "pin", ADC_PIN);
  fU(o, "raw", analogRead(ADC_PIN));
  fU(o, "mv", mv);
  fF(o, "ratio", ADC_RATIO, 2);
  fF(o, "scaled_v", mv * ADC_RATIO / 1000.0, 3);
  jEnd(o, '}');

  jEnd(o, '}');
}

void jWifi(String& o, const char* key) {
  oOpen(o, key);
  fS(o, "mode", "AP");
  fS(o, "ssid", apSsid.c_str());
  fU(o, "channel", WiFi.channel());
  fS(o, "ip", WiFi.softAPIP().toString().c_str());
  fS(o, "mac", WiFi.softAPmacAddress().c_str());
  fF(o, "tx_power_dbm", (int)WiFi.getTxPower() / 4.0, 1);
  fU(o, "max_clients", WIFI_MAX_CLIENTS);

  aOpen(o, "clients");
  wifi_sta_list_t sl;
  memset(&sl, 0, sizeof(sl));
  if (esp_wifi_ap_get_sta_list(&sl) == ESP_OK) {
    for (int i = 0; i < sl.num; i++) {
      char mac[18];
      macFmt(sl.sta[i].mac, mac);
      oOpen(o, nullptr);
      fS(o, "mac", mac);
      fI(o, "rssi", sl.sta[i].rssi);
      jEnd(o, '}');
    }
  }
  jEnd(o, ']');

  jEnd(o, '}');
}

static BleDev   snapBle[MAX_BLE_DEVS];
static Node     snapNodes[MAX_NODES];
static MsgEntry snapMsgs[MSG_RING];

void jBle(String& o, const char* key) {
  uint32_t now = millis();

  portENTER_CRITICAL(&dataMux);
  for (int i = 0; i < MAX_BLE_DEVS; i++) snapBle[i] = bleDevs[i];
  portEXIT_CRITICAL(&dataMux);

  oOpen(o, key);
  fS(o, "address", NimBLEDevice::getAddress().toString().c_str());
  fI(o, "tx_power_dbm", 9);
  fB(o, "scanning", NimBLEDevice::getScan()->isScanning());
  fU(o, "scan_interval_ms", SCAN_INTERVAL_MS);
  fU(o, "scan_window_ms", SCAN_WINDOW_MS);
  fB(o, "advertising", advOn);
  fU(o, "adverts_total", cAllAdverts);
  fU(o, "mesh_adverts", cRxAdverts);
  fU(o, "adverts_sent", cTxStarted);

  aOpen(o, "nearby");
  for (int i = 0; i < MAX_BLE_DEVS; i++) {
    const BleDev& d = snapBle[i];
    if (!d.used) continue;
    oOpen(o, nullptr);
    fS(o, "mac", d.addr.toString().c_str());
    fS(o, "name", d.name);
    fI(o, "rssi", d.rssi);
    fI(o, "rssi_max", d.rssiMax);
    fU(o, "company", d.company);
    fU(o, "count", d.count);
    fU(o, "age_s", (now - d.last) / 1000);
    jEnd(o, '}');
  }
  jEnd(o, ']');

  jEnd(o, '}');
}

void jMesh(String& o, const char* key) {
  uint32_t now = millis();

  portENTER_CRITICAL(&dataMux);
  memcpy(snapNodes, nodes, sizeof(nodes));
  portEXIT_CRITICAL(&dataMux);

  oOpen(o, key);
  char b[12];
  snprintf(b, sizeof(b), "%06X", (unsigned)nodeId);
  fS(o, "node_id", b);
  fU(o, "beacon_seq", beaconSeq);
  fU(o, "start_ttl", START_TTL);
  fU(o, "nodes_online", countOnline());
  fU(o, "fragments_new", cUniqFrags);
  fU(o, "fragments_dup", cDupFrags);
  fU(o, "relays_queued", cRelayQueued);
  fU(o, "relays_dropped", cRelayDropped);
  fU(o, "messages_sent", cMsgSent);
  fU(o, "messages_received", cMsgRecv);
  fU(o, "tx_queue", txCount);

  aOpen(o, "nodes");
  for (int i = 0; i < MAX_NODES; i++) {
    const Node& n = snapNodes[i];
    if (!n.used) continue;
    uint32_t tot = n.uniq + n.lost;
    char id[12];
    snprintf(id, sizeof(id), "%06X", (unsigned)n.id);
    oOpen(o, nullptr);
    fS(o, "id", id);
    fS(o, "name", n.name);
    fU(o, "kind", n.kind);
    fI(o, "rssi", n.rssiLast);
    fF(o, "rssi_avg", n.rssiAvg, 1);
    fI(o, "rssi_min", n.rssiMin);
    fI(o, "rssi_max", n.rssiMax);
    fU(o, "beacons", n.uniq);
    fU(o, "lost", n.lost);
    fU(o, "loss_pct", tot ? (n.lost * 100 / tot) : 0);
    fU(o, "hears", n.nb);
    fU(o, "queue", n.q);
    fU(o, "age_s", (now - n.last) / 1000);
    fB(o, "online", (now - n.last) < NODE_TIMEOUT_MS);
    fS(o, "quality", quality(n.rssiAvg));
    fF(o, "est_m", powf(10.0f, (-59.0f - n.rssiAvg) / 25.0f), 0);
    jEnd(o, '}');
  }
  jEnd(o, ']');

  jEnd(o, '}');
}

void jMessages(String& o, const char* key) {
  uint32_t now = millis();
  uint32_t cnt;

  portENTER_CRITICAL(&dataMux);
  memcpy(snapMsgs, msgRing, sizeof(msgRing));
  cnt = msgCount;
  portEXIT_CRITICAL(&dataMux);

  aOpen(o, key);
  uint32_t shown = cnt < MSG_RING ? cnt : MSG_RING;
  for (uint32_t i = 0; i < shown; i++) {
    const MsgEntry& e = snapMsgs[(cnt - 1 - i) % MSG_RING];
    oOpen(o, nullptr);
    fU(o, "age_s", (now - e.t) / 1000);
    fS(o, "text", e.text);
    fU(o, "hops", e.hops);
    fI(o, "rssi", e.rssi);
    fB(o, "mine", e.mine);
    jEnd(o, '}');
  }
  jEnd(o, ']');
}

void jAll(String& o) {
  oOpen(o, nullptr);
  fU(o, "api", 1);
  jSystem(o, "system");
  jSensors(o, "sensors");
  jWifi(o, "wifi");
  jBle(o, "ble");
  jMesh(o, "mesh");
  jMessages(o, "messages");
  jEnd(o, '}');
  trimComma(o);
}
