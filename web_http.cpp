#include "web_http.h"
#include "json_writer.h"
#include "web_server.h"

void sendJson(int code, const String& body, bool cors) {
  server.sendHeader("Cache-Control", "no-store");
  if (cors) server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(code, "application/json", body);
}

void jsonErr(int code, const char* msg) {
  String o = "{\"error\":";
  jEsc(o, msg);
  o += '}';
  sendJson(code, o, false);
}

void jsonOk(const char* msg) {
  String o = "{\"ok\":true,\"msg\":";
  jEsc(o, msg);
  o += '}';
  sendJson(200, o, false);
}
