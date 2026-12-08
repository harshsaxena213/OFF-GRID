#include "web_handlers.h"
#include "types.h"
#include "state.h"
#include "json_writer.h"
#include "json_sections.h"
#include "web_server.h"
#include "web_http.h"
#include "web_auth.h"
#include "web_pages.h"
#include <WiFi.h>

static void apiSection(JsonWriter fn, const char* wrapKey) {
  cHttpReq++;
  if (!apiAuth()) return;
  cApiReq++;
  String o;
  o.reserve(6000);
  if (wrapKey) {
    oOpen(o, nullptr);
    fn(o, wrapKey);
    jEnd(o, '}');
  } else {
    fn(o, nullptr);
  }
  trimComma(o);
  sendJson(200, o, true);
}

static void apiAll() {
  cHttpReq++;
  if (!apiAuth()) return;
  cApiReq++;
  String o;
  o.reserve(9000);
  jAll(o);
  sendJson(200, o, true);
}

static void hDash() {
  cHttpReq++;
  if (!DASHBOARD_PUBLIC && !adminOK()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", PAGE_DASH);
}

static void hCss() {
  cHttpReq++;
  server.sendHeader("Cache-Control", "max-age=3600");
  server.send_P(200, "text/css", PAGE_CSS);
}

static void hUiAll() {
  cHttpReq++;
  if (!DASHBOARD_PUBLIC && !adminOK()) return;
  String o;
  o.reserve(9000);
  jAll(o);
  sendJson(200, o, false);
}

static void hAdminPage() {
  cHttpReq++;
  if (!adminOK()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", PAGE_ADMIN);
}

static void hAdminInfo() {
  cHttpReq++;
  if (!adminOK()) return;
  String o = "{\"ssid\":";
  jEsc(o, apSsid.c_str());
  o += ",\"ip\":";
  jEsc(o, WiFi.softAPIP().toString().c_str());
  o += '}';
  sendJson(200, o, false);
}

static void hKeysList() {
  cHttpReq++;
  if (!adminOK()) return;
  uint32_t nowS = millis() / 1000;
  String o = "{\"keys\":[";
  for (int i = 0; i < MAX_KEYS; i++) {
    if (!keys[i].key[0]) continue;
    oOpen(o, nullptr);
    fU(o, "id", i);
    fS(o, "label", keys[i].label);
    fS(o, "key", keys[i].key);
    fU(o, "requests", keyReqs[i]);
    if (keyLast[i]) fU(o, "last_used_s", nowS - keyLast[i]); else fN(o, "last_used_s");
    jEnd(o, '}');
  }
  trimComma(o);
  o += "]}";
  sendJson(200, o, false);
}

static void hKeyCreate() {
  cHttpReq++;
  if (!postOK()) return;
  String label = server.arg("label");
  label.trim();
  if (!label.length()) label = "key";
  int slot = -1;
  for (int i = 0; i < MAX_KEYS; i++) {
    if (!keys[i].key[0]) { slot = i; break; }
  }
  if (slot < 0) { jsonErr(400, "All 8 key slots are used. Delete one first."); return; }

  memset(&keys[slot], 0, sizeof(StoredKey));
  snprintf(keys[slot].key, sizeof(keys[slot].key), "mk_%08x%08x%08x%08x",
           (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random());
  strncpy(keys[slot].label, label.c_str(), sizeof(keys[slot].label) - 1);
  for (char* c = keys[slot].label; *c; c++) {
    if ((uint8_t)*c < 0x20) *c = ' ';
  }
  keyReqs[slot] = 0;
  keyLast[slot] = 0;
  saveKeys();

  String o = "{\"ok\":true,\"id\":";
  o += slot;
  o += ",\"key\":";
  jEsc(o, keys[slot].key);
  o += '}';
  sendJson(200, o, false);
}

static void hKeyDelete() {
  cHttpReq++;
  if (!postOK()) return;
  int id = server.arg("id").toInt();
  if (id < 0 || id >= MAX_KEYS) { jsonErr(400, "bad id"); return; }
  memset(&keys[id], 0, sizeof(StoredKey));
  keyReqs[id] = 0;
  keyLast[id] = 0;
  saveKeys();
  jsonOk("deleted");
}

static void hPassword() {
  cHttpReq++;
  if (!postOK()) return;
  String np = server.arg("np");
  if (np.length() < 8 || np.length() > 40) { jsonErr(400, "Password must be 8-40 characters"); return; }
  prefs.putString("apass", np);
  adminPass = np;
  jsonOk("password changed");
}

static void hWifiSet() {
  cHttpReq++;
  if (!postOK()) return;
  String s = server.arg("ssid"), p = server.arg("pass");
  s.trim();
  if (s.length() < 1 || s.length() > 32) { jsonErr(400, "SSID must be 1-32 characters"); return; }
  if (p.length() < 8 || p.length() > 63) { jsonErr(400, "Wi-Fi password must be 8-63 characters"); return; }
  prefs.putString("ssid", s);
  prefs.putString("wpass", p);
  jsonOk("saved, reboot to apply");
}

static void hReboot() {
  cHttpReq++;
  if (!postOK()) return;
  jsonOk("rebooting");
  delay(300);
  ESP.restart();
}

static void hNotFound() {
  if (server.method() == HTTP_OPTIONS) {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Headers", "X-API-Key");
    server.sendHeader("Access-Control-Allow-Methods", "GET");
    server.send(204);
    return;
  }
  jsonErr(404, "not found");
}

void registerRoutes() {
  server.on("/", HTTP_GET, hDash);
  server.on("/s.css", HTTP_GET, hCss);
  server.on("/ui/all", HTTP_GET, hUiAll);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });

  server.on("/admin", HTTP_GET, hAdminPage);
  server.on("/admin/info", HTTP_GET, hAdminInfo);
  server.on("/admin/keys", HTTP_GET, hKeysList);
  server.on("/admin/key/create", HTTP_POST, hKeyCreate);
  server.on("/admin/key/delete", HTTP_POST, hKeyDelete);
  server.on("/admin/password", HTTP_POST, hPassword);
  server.on("/admin/wifi", HTTP_POST, hWifiSet);
  server.on("/admin/reboot", HTTP_POST, hReboot);

  server.on("/api/v1/all", HTTP_GET, apiAll);
  server.on("/api/v1/system", HTTP_GET, []() { apiSection(jSystem, nullptr); });
  server.on("/api/v1/sensors", HTTP_GET, []() { apiSection(jSensors, nullptr); });
  server.on("/api/v1/wifi", HTTP_GET, []() { apiSection(jWifi, nullptr); });
  server.on("/api/v1/ble", HTTP_GET, []() { apiSection(jBle, nullptr); });
  server.on("/api/v1/mesh", HTTP_GET, []() { apiSection(jMesh, nullptr); });
  server.on("/api/v1/messages", HTTP_GET, []() { apiSection(jMessages, "messages"); });
  server.onNotFound(hNotFound);
}
