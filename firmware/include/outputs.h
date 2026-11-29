#pragma once
#include <Arduino.h>

// Sunrise light. Prototype: one plain LED faded with 13-bit PWM.
// Later replaced by the SK6812 RGBW strip (same interface: level 0..1).
class SunriseLight {
public:
  void begin(uint8_t pin, uint8_t channel);
  void setLevel(float level);  // 0..1, perceptual (gamma corrected)
private:
  uint8_t ch_ = 0;
  uint32_t lastDuty_ = UINT32_MAX;
};

// Alarm sound. Prototype: piezo beeping in an escalating pattern.
// Later replaced by I2S amp + speaker playing sound files with volume ramp.
class Sounder {
public:
  void begin(uint8_t pin, uint8_t channel);
  void start();
  void stop();
  void update();  // call often
  bool active() const { return active_; }
private:
  uint8_t ch_ = 0;
  bool active_ = false;
  bool toneOn_ = false;
  uint32_t startedMs_ = 0;
};
