#include "timer.h"

Timer::Timer() : active(false) {}

void Timer::start() {
    start_time = std::chrono::steady_clock::now();
    active = true;
}

void Timer::stop() {
    active = false;
}

bool Timer::isExpired(int timeout_ms) const {
    if (!active) return false;
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - start_time).count();
    return elapsed >= timeout_ms;
}