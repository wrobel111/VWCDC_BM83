#pragma once
#include <stdint.h>

// Inputs are time in ms and voltage in mV at GPIO32 after the 47k / 10k divider.
class AccTimer {
public:
    enum class State { Run, Shutdown, Release };
    static constexpr uint32_t offMv = 1200;  // 6.84 V ACC
    static constexpr uint32_t onMv  = 1500;  // 8.55 V ACC
    static constexpr uint32_t filterMs = 80;
    static constexpr uint32_t holdMs = 10000; // from the first low sample
    State update(uint32_t now, uint32_t mv) {
        if (mv >= onMv) {
            timing = false;
            return State::Run;
        }
        if (!timing && mv <= offMv) {
            timing = true;
            start = now;
        }
        if (!timing) return State::Run;
        const uint32_t age = now - start; // modulo 2^32 arithmetic
        if (age >= holdMs) return State::Release;
        if (age >= filterMs) return State::Shutdown;
        return State::Run;
    }
private:
    uint32_t start = 0;
    bool timing = false;
};
