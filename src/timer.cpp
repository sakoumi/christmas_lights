#include "timer.h"

Timer::Timer(uint32_t interval) {
    _interval = interval;
    _tick_time = millis();
}

void Timer::reset() {
    _tick_time = millis();
}

void Timer::setInterval(uint32_t interval) {
    _interval = interval;
}

bool Timer::isTick() {
    if ((millis() -_tick_time) > _interval) {
        _tick_time = millis();
        return true;
    }

    return false;
}
