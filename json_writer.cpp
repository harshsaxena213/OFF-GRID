#include "json_writer.h"
#include <stdarg.h>

void trimComma(String& o) {
  if (o.length() && o[o.length() - 1] == ',') o.remove(o.length() - 1);
}

void jf(String& o, const char* fmt, ...) {
  char b[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  o += b;
}

static int utf8Seq(const uint8_t* s) {
  uint8_t c = s[0];
  int n = (c >= 0xC2 && c <= 0xDF) ? 2 : (c >= 0xE0 && c <= 0xEF) ? 3 : (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
  if (!n) return 0;
  for (int i = 1; i < n; i++) {
    if ((s[i] & 0xC0) != 0x80) return 0;
  }
  return n;
}

void jEsc(String& o, const char* str) {
  const uint8_t* p = (const uint8_t*)str;
  o += '"';
  while (*p) {
    uint8_t c = *p;
    if (c == '"' || c == '\\') { o += '\\'; o += (char)c; p++; }
    else if (c < 0x20 || c == 0x7F) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; p++; }
    else if (c < 0x80) { o += (char)c; p++; }
    else {
      int n = utf8Seq(p);
      if (n) { for (int i = 0; i < n; i++) o += (char)p[i]; p += n; }
      else { o += '?'; p++; }
    }
  }
  o += '"';
}

void oOpen(String& o, const char* key) { if (key) { jf(o, "\"%s\":", key); } o += '{'; }
void aOpen(String& o, const char* key) { if (key) { jf(o, "\"%s\":", key); } o += '['; }
void jEnd(String& o, char c) { trimComma(o); o += c; o += ','; }
void fS(String& o, const char* k, const char* v) { jf(o, "\"%s\":", k); jEsc(o, v ? v : ""); o += ','; }
void fU(String& o, const char* k, uint32_t v) { jf(o, "\"%s\":%lu,", k, (unsigned long)v); }
void fI(String& o, const char* k, int32_t v) { jf(o, "\"%s\":%ld,", k, (long)v); }
void fB(String& o, const char* k, bool v) { jf(o, "\"%s\":%s,", k, v ? "true" : "false"); }
void fN(String& o, const char* k) { jf(o, "\"%s\":null,", k); }
void fF(String& o, const char* k, double v, int prec) {
  if (isnan(v) || isinf(v)) { fN(o, k); return; }
  jf(o, "\"%s\":%.*f,", k, prec, v);
}
void sItem(String& o, const char* v) { jEsc(o, v); o += ','; }
