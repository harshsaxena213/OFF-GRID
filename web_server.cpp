#include "web_server.h"
#include "state.h"
#include "web_auth.h"
#include "web_handlers.h"
#include <WiFi.h>

WebServer   server(80);
Preferences prefs;
String      apSsid;
String      adminPass;

static void webTask(void*) {
  for (;;) {
    server.handleClient();
    delay(2);
  }
}

void setupWifiAndWeb() {
  prefs.begin("meshweb", false);

  uint8_t m[6];
  esp_read_mac(m, ESP_MAC_WIFI_SOFTAP);
  char def[24];
  snprintf(def, sizeof(def), "MeshNode-%02X%02X", m[4], m[5]);

  apSsid    = prefs.getString("ssid", def);
  String wp = prefs.getString("wpass", DEFAULT_WIFI_PASS);
  adminPass = prefs.getString("apass", DEFAULT_ADMIN_PASS);
  if (wp.length() < 8) wp = DEFAULT_WIFI_PASS;
  loadKeys();

  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(apSsid.c_str(), wp.c_str(), WIFI_CHANNEL, 0, WIFI_MAX_CLIENTS);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  const char* hdrs[] = {"X-API-Key", "X-Requested-With"};
  server.collectHeaders(hdrs, 2);

  registerRoutes();
  server.begin();

  xTaskCreate(webTask, "web", 10240, NULL, 1, NULL);

  Serial.println();
  Serial.println(ok ? "Wi-Fi access point is up." : "Wi-Fi access point FAILED to start.");
  Serial.printf("  SSID     : %s\n", apSsid.c_str());
  Serial.printf("  Password : %s\n", wp.c_str());
  Serial.printf("  Website  : http://%s\n", WiFi.softAPIP().toString().c_str());
  Serial.printf("  Admin    : http://%s/admin   user '%s'   password '%s'\n",
                WiFi.softAPIP().toString().c_str(), ADMIN_USER, adminPass.c_str());
}
