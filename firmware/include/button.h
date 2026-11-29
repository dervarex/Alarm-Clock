#pragma once
#include <Arduino.h>

enum class ButtonEvent : uint8_t { None, Short, Long };

// Debounced active-low button with short/long press detection.
// A long press fires once while still held; releasing afterwards fires nothing.
class Button {
public:
  explicit Button(uint8_t pin, uint32_t longMs = 1500) : pin_(pin), longMs_(longMs) {}

  void begin() { pinMode(pin_, INPUT_PULLUP); }

  ButtonEvent update() {
    const bool raw = digitalRead(pin_) == LOW;
    const uint32_t now = millis();
    if (raw != lastRaw_) {
      lastRaw_ = raw;
      changedAt_ = now;
    }
    if (now - changedAt_ < DEBOUNCE_MS) return ButtonEvent::None;

    if (raw != pressed_) {
      pressed_ = raw;
      if (pressed_) {
        pressedAt_ = now;
        longFired_ = false;
      } else if (!longFired_) {
        return ButtonEvent::Short;
      }
    } else if (pressed_ && !longFired_ && now - pressedAt_ >= longMs_) {
      longFired_ = true;
      return ButtonEvent::Long;
    }
    return ButtonEvent::None;
  }

private:
  static constexpr uint32_t DEBOUNCE_MS = 30;
  uint8_t pin_;
  uint32_t longMs_;
  bool lastRaw_ = false, pressed_ = false, longFired_ = false;
  uint32_t changedAt_ = 0, pressedAt_ = 0;
};
