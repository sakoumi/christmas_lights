#include "Timer.h"

Timer::Timer(unsigned long interval)
    : interval_(interval)
{
    tick_time_ = millis();
}

void Timer::reset()
{
    tick_time_ = millis();
}

void Timer::setInterval(unsigned long interval)
{
    interval_ = interval;
}

bool Timer::isTick()
{
    if ((millis() - tick_time_) > interval_)
    {
        tick_time_ = millis();
        return true;
    }

    return false;
}
