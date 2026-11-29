#include "display.h"

static constexpr uint8_t DIGITS[10] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,
};

uint8_t digitMask(int digit) { return (digit >= 0 && digit <= 9) ? DIGITS[digit] : 0; }

void Display::begin(uint8_t pin, uint16_t count) {
  strip_.updateLength(count);
  strip_.setPin(pin);
  strip_.begin();
  strip_.clear();
  strip_.show();
}

void Display::showSegments(uint8_t mask) {
  // Resend at least once a second, so LEDs connected (or glitched) later catch up.
  const uint32_t now = millis();
  const bool same = mask == lastMask_ && color_ == lastColor_ && brightness_ == lastBrightness_;
  if (same && now - lastSentMs_ < 1000) return;
  lastSentMs_ = now;
  lastMask_ = mask;
  lastColor_ = color_;
  lastBrightness_ = brightness_;

  const uint8_t r = ((color_ >> 16) & 0xFF) * brightness_ / 255;
  const uint8_t g = ((color_ >> 8) & 0xFF) * brightness_ / 255;
  const uint8_t b = (color_ & 0xFF) * brightness_ / 255;
  const uint32_t on = strip_.Color(r, g, b);
  for (uint16_t i = 0; i < strip_.numPixels(); ++i) {
    strip_.setPixelColor(i, (mask & (1 << i)) ? on : 0);
  }
  strip_.show();
}
