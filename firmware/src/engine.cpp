#include "engine.h"

// An alarm that came due more than this long ago (e.g. clock was off, or the
// time just jumped after NTP sync) is skipped instead of rung.
static constexpr time_t MISSED_GRACE_S = 120;

const char* stateName(ClockState s) {
  switch (s) {
    case ClockState::Idle:    return "idle";
    case ClockState::Sunrise: return "sunrise";
    case ClockState::Ringing: return "ringing";
    case ClockState::Snoozed: return "snoozed";
  }
  return "?";
}

void Engine::begin(Config& cfg, SunriseLight& light, Sounder& sound) {
  cfg_ = &cfg;
  light_ = &light;
  sound_ = &sound;
  reschedule();
}

void Engine::scheduleFrom(time_t after) {
  nextTime_ = 0;
  nextIdx_ = -1;
  for (size_t i = 0; i < cfg_->alarms.size(); ++i) {
    const Alarm& a = cfg_->alarms[i];
    if (!a.enabled) continue;
    const time_t t = nextFire(a, after);
    if (t && (nextTime_ == 0 || t < nextTime_)) {
      nextTime_ = t;
      nextIdx_ = (int)i;
    }
  }
  sunriseSuppressed_ = false;
  skipNext_ = false;
}

void Engine::reschedule() {
  const time_t now = time(nullptr);
  if (!timeIsValid(now)) {
    nextTime_ = 0;
    nextIdx_ = -1;
    return;
  }
  scheduleFrom(now);
}

void Engine::consumeNext(time_t now) {
  if (nextIdx_ >= 0 && nextIdx_ < (int)cfg_->alarms.size() && cfg_->alarms[nextIdx_].days == 0) {
    cfg_->alarms[nextIdx_].enabled = false;  // one-time alarm is done
    cfg_->save();
  }
  scheduleFrom(now);
}

void Engine::startRinging(time_t now) {
  ringStarted_ = now;
  state_ = ClockState::Ringing;
  sound_->start();
}

void Engine::keepLightOn(time_t now) {
  const uint8_t mins = cfg_->settings.lightAutoOffMin;
  manualLight_ = mins > 0;
  lightOffAt_ = (manualLight_ && timeIsValid(now)) ? now + mins * 60 : 0;
}

void Engine::tick() {
  const time_t now = time(nullptr);
  const bool valid = timeIsValid(now);
  if (valid && !timeWasValid_) reschedule();  // first NTP sync / time set
  timeWasValid_ = valid;

  float sunriseLevel = 0;

  switch (state_) {
    case ClockState::Idle:
    case ClockState::Sunrise: {
      state_ = ClockState::Idle;
      if (!valid || !nextTime_) break;
      if (now >= nextTime_) {
        const bool missed = now - nextTime_ > MISSED_GRACE_S;
        const bool skip = skipNext_;
        consumeNext(now);
        if (!missed && !skip) startRinging(now);
      } else if (nextIdx_ >= 0 && !sunriseSuppressed_) {
        const time_t window = cfg_->alarms[nextIdx_].sunriseMin * 60;
        const time_t left = nextTime_ - now;
        if (window > 0 && left <= window) {
          state_ = ClockState::Sunrise;
          sunriseLevel = 1.0f - float(left) / float(window);
        }
      }
      break;
    }
    case ClockState::Ringing:
      if (now - ringStarted_ >= (time_t)cfg_->settings.ringTimeoutMin * 60) stop();
      break;
    case ClockState::Snoozed:
      if (now >= snoozeUntil_) startRinging(now);
      break;
  }

  // Alarms that come due while already ringing/snoozed are swallowed.
  if ((state_ == ClockState::Ringing || state_ == ClockState::Snoozed) &&
      valid && nextTime_ && now >= nextTime_) {
    consumeNext(now);
  }

  if (manualLight_ && lightOffAt_ && now >= lightOffAt_) manualLight_ = false;

  float level = manualLight_ ? 1.0f : 0.0f;
  if (state_ == ClockState::Ringing || state_ == ClockState::Snoozed) level = 1.0f;
  else if (state_ == ClockState::Sunrise) level = max(level, sunriseLevel);
  lightLevel_ = level;
  light_->setLevel(level);
}

void Engine::snooze() {
  if (state_ != ClockState::Ringing) return;
  sound_->stop();
  state_ = ClockState::Snoozed;
  snoozeUntil_ = time(nullptr) + (time_t)cfg_->settings.snoozeMin * 60;
}

void Engine::stop() {
  const time_t now = time(nullptr);
  if (state_ == ClockState::Ringing || state_ == ClockState::Snoozed) {
    sound_->stop();
    state_ = ClockState::Idle;
    keepLightOn(now);
  } else if (state_ == ClockState::Sunrise) {
    // Woke up before the alarm: skip this one, keep the light on.
    skipNext_ = true;
    sunriseSuppressed_ = true;
    state_ = ClockState::Idle;
    keepLightOn(now);
  }
}

void Engine::toggleLight() {
  if (state_ == ClockState::Ringing || state_ == ClockState::Snoozed) return;  // forced on
  if (state_ == ClockState::Sunrise) {
    // Light off during sunrise = no sunrise this time (alarm still rings).
    sunriseSuppressed_ = true;
    manualLight_ = false;
    return;
  }
  const time_t now = time(nullptr);
  manualLight_ = !manualLight_;
  const uint8_t mins = cfg_->settings.lightAutoOffMin;
  lightOffAt_ = (manualLight_ && mins > 0 && timeIsValid(now)) ? now + mins * 60 : 0;
}

void Engine::testRing() {
  if (state_ == ClockState::Ringing || state_ == ClockState::Snoozed) return;
  startRinging(time(nullptr));
}
