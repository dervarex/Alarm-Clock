#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// Pins: prototype on the ESP32-WROOM-32D devkit.
// Chosen to avoid strapping pins (0/2/5/12/15), flash pins (6-11),
// input-only pins (34-39) and ADC2 conflicts with WiFi.
// "Stand-in" = temporary part until the real hardware arrives.
// ---------------------------------------------------------------------------
constexpr uint8_t PIN_BTN_SNOOZE   = 32;  // button to GND (internal pull-up)
constexpr uint8_t PIN_BTN_ALARMOFF = 4;   // button to GND (internal pull-up)
constexpr uint8_t PIN_BTN_LIGHT    = 13;  // button to GND (internal pull-up)

constexpr uint8_t PIN_DISPLAY_DATA = 18;  // WS2812B chain, via 74AHCT125 (3.3V -> 5V)
constexpr uint8_t PIN_SUNRISE_LED  = 19;  // stand-in: plain LED, PWM-faded (later: RGBW strip data line)
constexpr uint8_t PIN_PIEZO        = 25;  // stand-in for the speaker (later: I2S LRC)

// LEDC (PWM) channels. Channels 0/1 share a timer, 2/3 share the next one,
// so sunrise (fixed freq) and piezo (changing freq) must not share a pair.
constexpr uint8_t LEDC_CH_SUNRISE  = 0;
constexpr uint8_t LEDC_CH_PIEZO    = 2;

// ---------------------------------------------------------------------------
// Display: test digit = 7 WS2812B, chained a,b,c,d,e,f,g
// ---------------------------------------------------------------------------
constexpr uint16_t DISPLAY_LEDS = 7;
// Hard cap (of 255). Powered from the devkit's USB: 7 LEDs full white at 150
// draw ~250 mA, leaving headroom for the ESP32 on a 500 mA USB port.
constexpr uint8_t MAX_BRIGHTNESS = 150;

// ---------------------------------------------------------------------------
// Network / time
// ---------------------------------------------------------------------------
constexpr const char* HOSTNAME     = "alarmclock";      // -> http://alarmclock.local
constexpr const char* AP_SSID      = "AlarmClock-Setup";
constexpr const char* AP_PASS      = "alarmclock";       // min. 8 chars
constexpr const char* NTP_SERVER_1 = "pool.ntp.org";
constexpr const char* NTP_SERVER_2 = "time.cloudflare.com";

// POSIX TZ string, editable in the web app. Default: Central European Time.
constexpr const char* DEFAULT_TZ   = "CET-1CEST,M3.5.0,M10.5.0/3";

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
