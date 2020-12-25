#ifndef TIMER_H
#define TIMER_H

#include <Arduino.h>

class Timer
{
private:
    unsigned long tick_time_ = 0;
    unsigned long interval_ = 0;

public:
    Timer(unsigned long interval);
    void reset();
    void setInterval(unsigned long interval);
    bool isTick();
};

#endif
