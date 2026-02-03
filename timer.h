#ifndef TIMER_H
#define TIMER_H

#include <chrono>

struct Timer {
    std::chrono::steady_clock::time_point start_time;
    bool active;
    
    Timer();
    
    void start();
    void stop();
    bool isExpired(int timeout_ms) const;
};

#endif // TIMER_H