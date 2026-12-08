#include "led.h"

static bool     ledOn      = false;
static uint8_t  blinksLeft = 0;
static uint16_t patOnMs    = 0;
static uint16_t patOffMs   = 0;
static uint32_t ledT       = 0;
static uint32_t lastBeat   = 0;

void ledSet(bool on) {
  ledOn = on;
  digitalWrite(LED_PIN, (on == (LED_ACTIVE_HIGH != 0)) ? HIGH : LOW);
}

void ledBegin() {
  pinMode(LED_PIN, OUTPUT);
  ledSet(false);
}

void ledNotify(uint8_t blinks, uint16_t onMs, uint16_t offMs) {
  blinksLeft = blinks;
  patOnMs    = onMs;
  patOffMs   = offMs;
  ledSet(false);
  ledT = millis() - offMs;
}

void ledTick() {
  uint32_t now = millis();

  if (blinksLeft) {
    if (ledOn) {
      if (now - ledT >= patOnMs) {
        ledSet(false);
        ledT = now;
        blinksLeft--;
      }
    } else if (now - ledT >= patOffMs) {
      ledSet(true);
      ledT = now;
    }
    return;
  }

  if (ledOn) {
    if (now - ledT >= LED_HEARTBEAT_ON_MS) {
      ledSet(false);
      ledT = now;
    }
  } else if (now - lastBeat >= LED_HEARTBEAT_MS) {
    ledSet(true);
    ledT = now;
    lastBeat = now;
  }
}
