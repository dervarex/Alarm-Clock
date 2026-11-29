#pragma once
#include <time.h>
#include "alarms.h"
#include "outputs.h"

enum class ClockState : uint8_t { Idle, Sunrise, Ringing, Snoozed };
const char* stateName(ClockState s);

// The alarm state machine: schedules the next alarm, runs the sunrise
// ramp before it, rings, snoozes, and keeps the light on after waking.
class Engine {
public:
  void begin(Config& cfg, SunriseLight& light, Sounder& sound);
  void reschedule();  // call after config or time changes
  void tick();        // call often from loop()

  // User actions (buttons / web app)
  void snooze();
  void stop();         // ringing/snoozed: stop. During sunrise: skip this alarm.
  void toggleLight();
  void testRing();

  ClockState state() const { return state_; }
  time_t nextTime() const { return nextTime_; }
  int nextIndex() const { return nextIdx_; }
  time_t snoozeUntil() const { return snoozeUntil_; }
  float lightLevel() const { return lightLevel_; }

private:
  void scheduleFrom(time_t after);
  void consumeNext(time_t now);  // the scheduled alarm came due: handle one-shot, schedule the following
  void startRinging(time_t now);
  void keepLightOn(time_t now);

  Config* cfg_ = nullptr;
  SunriseLight* light_ = nullptr;
  Sounder* sound_ = nullptr;

  ClockState state_ = ClockState::Idle;
  time_t nextTime_ = 0;
  int nextIdx_ = -1;
  time_t ringStarted_ = 0;
  time_t snoozeUntil_ = 0;
  bool manualLight_ = false;
  time_t lightOffAt_ = 0;
  bool sunriseSuppressed_ = false;
  bool skipNext_ = false;
  bool timeWasValid_ = false;
  float lightLevel_ = 0;
};
