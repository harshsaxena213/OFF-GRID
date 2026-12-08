#include "web_auth.h"
#include "state.h"
#include "web_server.h"
#include "web_http.h"

StoredKey keys[MAX_KEYS];
uint32_t  keyReqs[MAX_KEYS];
uint32_t  keyLast[MAX_KEYS];

void loadKeys() {
  memset(keys, 0, sizeof(keys));
  if (prefs.getBytesLength("keys") == sizeof(keys)) prefs.getBytes("keys", keys, sizeof(keys));
}

void saveKeys() { prefs.putBytes("keys", keys, sizeof(keys)); }

bool ctEq(const char* a, const char* b) {
  size_t la = strlen(a), lb = strlen(b);
  if (la != lb) return false;
  uint8_t d = 0;
  for (size_t i = 0; i < la; i++) d |= (uint8_t)(a[i] ^ b[i]);
  return d == 0;
}

bool adminOK() {
  if (server.authenticate(ADMIN_USER, adminPass.c_str())) return true;
  cAuthFail++;
  delay(400);
  server.requestAuthentication();
  return false;
}

bool postOK() {
  if (!adminOK()) return false;
  if (server.header("X-Requested-With") != "fetch") {
    jsonErr(403, "missing X-Requested-With header");
    return false;
  }
  return true;
}

bool apiAuth() {
  String k = server.header("X-API-Key");
  if (!k.length()) k = server.arg("key");
  if (k.length()) {
    for (int i = 0; i < MAX_KEYS; i++) {
      if (keys[i].key[0] && ctEq(keys[i].key, k.c_str())) {
        keyReqs[i]++;
        keyLast[i] = max((uint32_t)1, (uint32_t)(millis() / 1000));
        return true;
      }
    }
  }
  cAuthFail++;
  delay(200);
  String o = "{\"error\":\"invalid or missing API key\"}";
  sendJson(401, o, true);
  return false;
}
