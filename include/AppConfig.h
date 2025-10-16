#pragma once
#include <Arduino.h>
// ===== Pins (ESP32-C3 Mini) =====
static const int PIN_SERVO = 3;  // IO4
static const int PIN_LED_A = 5;  // IO5
static const int PIN_LED_B = 6;  // IO6

// ===== Defaults =====
static const int SERVO_CENTER = 90;   // center angle
static const int SERVO_SWING  = 30;   // +/- from center
static const int SERVO_STEP   = 1;    // deg per update
static const int SERVO_STEP_MS = 12;  // ms between steps
static const uint32_t DEFAULT_PERIOD_MS = 800;  // pause between passes

// Wi-Fi AP
#define AP_SSID     "SPIDER_SWEEP"
#define AP_PASS     "spooky123"   // can be "" if you want open AP