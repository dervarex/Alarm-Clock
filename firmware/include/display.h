#pragma once
#include <Adafruit_NeoPixel.h>

// Segment bits: bit0 = a (top) ... bit6 = g (middle).
// LED index = segment index (chain order a,b,c,d,e,f,g).
constexpr uint8_t SEG_G = 1 << 6;
uint8_t digitMask(int digit);  // 0..9, anything else = blank

class Display {
public:
  void begin(uint8_t pin, uint16_t count);
  void setColor(uint32_t rgb) { color_ = rgb; }
  void setBrightness(uint8_t b) { brightness_ = b; }
  void showSegments(uint8_t mask);  // sends on change, and refreshes once a second

  // -1 = normal clock, 0..9 = show this digit permanently (look test)
  void setTestDigit(int d) { testDigit_ = d; }
  int testDigit() const { return testDigit_; }

private:
  Adafruit_NeoPixel strip_{0, 0, NEO_GRB + NEO_KHZ800};
  uint32_t color_ = 0xFFFFFF;
  uint8_t brightness_ = 60;
  int testDigit_ = -1;
  uint8_t lastMask_ = 0xFF;
  uint32_t lastColor_ = 0xFFFFFFFF;
  uint8_t lastBrightness_ = 0;
  uint32_t lastSentMs_ = 0;
};
