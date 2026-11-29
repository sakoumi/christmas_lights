#ifndef TIMER_H
#define TIMER_H

#include <Arduino.h>

/// @brief Non-blocking software interval timer based on millis()
class Timer {
private:
  unsigned long tick_time_ = 0;
  unsigned long interval_ = 0;

public:
  /// @brief Construct a new Timer object and start counting
  /// @param interval Timer period in milliseconds
  explicit Timer(unsigned long interval);

  /// @brief Reset the reference timestamp to the current time
  void reset();

  /// @brief Set a new timer period
  /// @param interval Timer period in milliseconds
  void setInterval(unsigned long interval);

  /// @brief Check if the configured interval has elapsed and auto-reload
  /// @return true if the interval elapsed since the last tick, false otherwise
  bool isTick();
};

#endif
