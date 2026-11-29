#include "outputs.h"
#include <math.h>

// ---------------- SunriseLight ----------------
static constexpr uint8_t SUNRISE_BITS = 13;
static constexpr uint32_t SUNRISE_MAX = (1u << SUNRISE_BITS) - 1;

void SunriseLight::begin(uint8_t pin, uint8_t channel) {
  ch_ = channel;
  ledcSetup(ch_, 5000, SUNRISE_BITS);
  ledcAttachPin(pin, ch_);
  setLevel(0);
}

void SunriseLight::setLevel(float level) {
  level = constrain(level, 0.0f, 1.0f);
  const uint32_t duty = lroundf(powf(level, 2.2f) * SUNRISE_MAX);
  if (duty == lastDuty_) return;
  lastDuty_ = duty;
  ledcWrite(ch_, duty);
}

// ---------------- Sounder ----------------
static constexpr uint32_t PIEZO_FREQ = 2700;  // typical piezo resonance

void Sounder::begin(uint8_t pin, uint8_t channel) {
  ch_ = channel;
  ledcSetup(ch_, PIEZO_FREQ, 10);
  ledcAttachPin(pin, ch_);
  ledcWrite(ch_, 0);
}

void Sounder::start() {
  active_ = true;
  startedMs_ = millis();
}

void Sounder::stop() {
  active_ = false;
  toneOn_ = false;
  ledcWriteTone(ch_, 0);
}

void Sounder::update() {
  if (!active_) return;
  const uint32_t t = millis() - startedMs_;

  // Escalate: 1 beep/s for 30 s, then 2 beeps/s, then fast triple beeps.
  uint32_t period = 1000, beeps = 1;
  if (t >= 60000)      { period = 600;  beeps = 3; }
  else if (t >= 30000) { period = 1000; beeps = 2; }

  const uint32_t p = t % period;
  bool on = false;
  for (uint32_t b = 0; b < beeps; ++b) {
    const uint32_t s = b * 180;
    if (p >= s && p < s + 100) on = true;
  }
  if (on != toneOn_) {
    toneOn_ = on;
    ledcWriteTone(ch_, on ? PIEZO_FREQ : 0);
  }
}
