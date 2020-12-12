#include <Arduino.h>

class Timer {
    private:
        uint32_t _tick_time = 0;
        uint32_t _interval = 0;
    
    public:
        Timer(uint32_t interval);
        void reset();
        void setInterval(uint32_t interval);
        bool isTick();
};
