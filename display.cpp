#include "display.h"
#include "led.h"

#if OLED_ENABLED

#include "state.h"
#include "types.h"
#include "mesh_nodes.h"
#include "messages.h"
#include "web_server.h"
#include <WiFi.h>
#include <Wire.h>
#include <U8g2lib.h>

#if OLED_SH1106
static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);
#else
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);
#endif

static bool     dispOk      = false;
static uint8_t  bootPct     = 0;
static uint8_t  bootPhase   = 0;
static char     bootText[24] = "";
static uint32_t splashUntil = 0;
static uint32_t lastDraw    = 0;
static uint32_t lastCount   = 0;
static uint32_t changedAt   = 0;

static void drawCentered(int y, const char* s) {
  int w = u8g2.getStrWidth(s);
  u8g2.drawStr((128 - w) / 2, y, s);
}

static void drawRight(int y, const char* s) {
  int w = u8g2.getStrWidth(s);
  u8g2.drawStr(128 - w, y, s);
}

static void ssidShort(char* out, size_t n) {
  size_t k = apSsid.length();
  if (k > n - 1) k = n - 1;
  memcpy(out, apSsid.c_str(), k);
  out[k] = 0;
}

static uint8_t wrapText(const char* s, char out[][OLED_COLS + 1], uint8_t maxLines) {
  size_t len = strlen(s);
  size_t i = 0;
  uint8_t n = 0;
  while (i < len && n < maxLines) {
    while (i < len && s[i] == ' ') i++;
    if (i >= len) break;
    size_t rem = len - i;
    size_t take;
    if (rem <= OLED_COLS) {
      take = rem;
    } else {
      take = OLED_COLS;
      size_t b = OLED_COLS;
      while (b > 0 && s[i + b] != ' ') b--;
      if (b > 0) take = b;
    }
    memcpy(out[n], s + i, take);
    while (take > 0 && out[n][take - 1] == ' ') take--;
    out[n][take] = 0;
    n++;
    i += (take == 0) ? 1 : take;
  }
  return n;
}

static void drawBoot() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x14B_tf);
  drawCentered(12, "BLE MESH NODE");

  const int cx = 64, cy = 36;
  u8g2.drawDisc(cx, cy, 2);
  uint8_t waves = (bootPhase / 3) % 4;
  for (uint8_t i = 0; i < waves; i++) {
    u8g2.drawCircle(cx, cy, 5 + i * 5, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  }

  u8g2.drawFrame(14, 44, 100, 8);
  u8g2.drawBox(16, 46, (96 * bootPct) / 100, 4);

  u8g2.setFont(u8g2_font_6x10_tf);
  drawCentered(63, bootText);
  u8g2.sendBuffer();
}

static void drawSplash() {
  char b[32];
  u8g2.setFont(u8g2_font_7x14B_tf);
  drawCentered(13, "MESH READY");
  u8g2.setFont(u8g2_font_6x10_tf);
  snprintf(b, sizeof(b), "ID #%06X", (unsigned)nodeId);
  drawCentered(29, b);
  char ss[OLED_COLS + 1];
  ssidShort(ss, sizeof(ss));
  drawCentered(43, ss);
  drawCentered(57, WiFi.softAPIP().toString().c_str());
}

static void drawMessages() {
  uint32_t now = millis();
  MsgEntry e;
  uint32_t cnt = 0;
  bool have = latestMessage(e, cnt);
  if (cnt != lastCount) {
    lastCount = cnt;
    changedAt = now;
  }

  char b[24];
  u8g2.setFont(u8g2_font_6x10_tf);
  snprintf(b, sizeof(b), "Nodes:%u", (unsigned)countOnline());
  u8g2.drawStr(0, 9, b);
  snprintf(b, sizeof(b), "Msgs:%lu", (unsigned long)cnt);
  drawRight(9, b);
  u8g2.drawHLine(0, 11, 128);

  if (!have) {
    drawCentered(26, "Waiting for");
    drawCentered(37, "messages...");
    char ss[OLED_COLS + 1];
    ssidShort(ss, sizeof(ss));
    drawCentered(52, ss);
    drawCentered(63, WiFi.softAPIP().toString().c_str());
    return;
  }

  char clean[96];
  size_t k = 0;
  for (; e.text[k] && k < sizeof(clean) - 1; k++) {
    uint8_t c = (uint8_t)e.text[k];
    clean[k] = (c < 32 || c > 126) ? '?' : (char)c;
  }
  clean[k] = 0;

  char lines[8][OLED_COLS + 1];
  uint8_t n = wrapText(clean, lines, 8);
  uint8_t pages = (n + 3) / 4;
  if (pages == 0) pages = 1;
  uint8_t page = (pages > 1) ? (uint8_t)(((now - changedAt) / OLED_PAGE_MS) % pages) : 0;

  for (uint8_t i = 0; i < 4; i++) {
    uint8_t li = page * 4 + i;
    if (li >= n) break;
    u8g2.drawStr(0, 22 + i * 10, lines[li]);
  }

  u8g2.drawHLine(0, 54, 128);

  if (e.mine) {
    snprintf(b, sizeof(b), "sent");
  } else {
    snprintf(b, sizeof(b), "%u hop%s %ddBm", (unsigned)e.hops, e.hops == 1 ? "" : "s", (int)e.rssi);
  }
  u8g2.drawStr(0, 63, b);

  uint32_t age = (now - e.t) / 1000;
  char ag[16];
  if (age < 60)        snprintf(ag, sizeof(ag), "%lus", (unsigned long)age);
  else if (age < 3600) snprintf(ag, sizeof(ag), "%lum", (unsigned long)(age / 60));
  else                 snprintf(ag, sizeof(ag), "%luh", (unsigned long)(age / 3600));
  if (pages > 1) {
    char pg[24];
    snprintf(pg, sizeof(pg), "%u/%u %s", (unsigned)(page + 1), (unsigned)pages, ag);
    drawRight(63, pg);
  } else {
    drawRight(63, ag);
  }
}

void displayBegin() {
  u8g2.setI2CAddress(OLED_ADDR << 1);
  u8g2.begin();
  u8g2.setBusClock(OLED_CLOCK_HZ);

  Wire.beginTransmission(OLED_ADDR);
  dispOk = (Wire.endTransmission() == 0);

  if (dispOk) {
    u8g2.setFlipMode(OLED_FLIP);
    u8g2.setContrast(255);
    Serial.printf("OLED found at 0x%02X (SDA %d, SCL %d)\n", OLED_ADDR, OLED_SDA, OLED_SCL);
  } else {
    Serial.printf("OLED not found at 0x%02X (SDA %d, SCL %d), display disabled\n", OLED_ADDR, OLED_SDA, OLED_SCL);
  }
}

void displayBootStep(const char* text, uint8_t pct) {
  strncpy(bootText, text, sizeof(bootText) - 1);
  bootText[sizeof(bootText) - 1] = 0;

  if (!dispOk) {
    bootPct = pct;
    ledSet(((pct / 10) % 2) == 0);
    delay(120);
    return;
  }

  do {
    bootPct = (uint8_t)min((int)pct, (int)bootPct + 4);
    bootPhase++;
    ledSet(((bootPhase / 2) % 2) == 0);
    drawBoot();
    delay(10);
  } while (bootPct < pct);
}

void displayBootDone() {
  delay(300);
  ledSet(false);
  splashUntil = millis() + OLED_SPLASH_MS;
  lastDraw = 0;
}

void displayTick() {
  if (!dispOk) return;
  uint32_t now = millis();
  if (now - lastDraw < OLED_FRAME_MS) return;
  lastDraw = now;

  u8g2.clearBuffer();
  if ((int32_t)(splashUntil - now) > 0) drawSplash();
  else drawMessages();
  u8g2.sendBuffer();
}

#else

void displayBegin() {}
void displayBootStep(const char* text, uint8_t pct) {
  (void)text;
  ledSet(((pct / 10) % 2) == 0);
  delay(120);
}
void displayBootDone() {
  ledSet(false);
}
void displayTick() {}

#endif
