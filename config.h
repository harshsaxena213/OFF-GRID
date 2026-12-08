#pragma once

#include <Arduino.h>
#include <esp_wifi.h>
#include <esp_system.h>
#if __has_include(<esp_chip_info.h>)
#include <esp_chip_info.h>
#endif
#if __has_include(<esp_mac.h>)
#include <esp_mac.h>
#endif
#if __has_include("esp_arduino_version.h")
#include "esp_arduino_version.h"
#endif

#define NODE_NAME       "ESP32"
#define VER_CHAT        1
#define VER_BEACON      2
#define START_TTL       8
#define MAX_CHUNK       22
#define MAX_FRAGS       4
#define MAX_BODY        (MAX_CHUNK * MAX_FRAGS)
#define MAX_PAYLOAD     (5 + MAX_CHUNK)
#define MAX_NAME        12

#define CHAT_ADV_MS      1000
#define BEACON_ADV_MS    400
#define BEACON_MS        5000
#define STATS_PRINT_MS   30000
#define NODE_TIMEOUT_MS  30000
#define SEEN_SIZE        256
#define TX_QUEUE_SIZE    32
#define ASM_SLOTS        4
#define ASM_TIMEOUT_MS   60000
#define MAX_NODES        16
#define MAX_BLE_DEVS     24
#define MSG_RING         10
#define SCAN_INTERVAL_MS 100
#define SCAN_WINDOW_MS   90

#define DEFAULT_WIFI_PASS   "p@ssw0rd"
#define DEFAULT_ADMIN_PASS  "admin@123"
#define ADMIN_USER          "admin"
#define WIFI_CHANNEL        11
#define WIFI_MAX_CLIENTS    4
#define DASHBOARD_PUBLIC    1
#define MAX_KEYS            8

#if defined(CONFIG_IDF_TARGET_ESP32)
  #define ADC_PIN 34
#else
  #define ADC_PIN 1
#endif
#define ADC_RATIO 1.0f

#if defined(CONFIG_IDF_TARGET_ESP32) && defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR < 3)
  #define HAS_HALL 1
#else
  #define HAS_HALL 0
#endif

#define OLED_ENABLED      1
#define OLED_SDA          21
#define OLED_SCL          22
#define OLED_ADDR         0x3C
#define OLED_SH1106       0
#define OLED_FLIP         0
#define OLED_CLOCK_HZ     400000
#define OLED_FRAME_MS     300
#define OLED_PAGE_MS      2500
#define OLED_SPLASH_MS    2500
#define OLED_COLS         21

#define LED_PIN              2
#define LED_ACTIVE_HIGH      1
#define LED_HEARTBEAT_MS     2000
#define LED_HEARTBEAT_ON_MS  40
