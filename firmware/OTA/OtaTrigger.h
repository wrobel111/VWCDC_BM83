#pragma once
#include <stdint.h>

// Single owner, monotonic milliseconds modulo 2^32.
// Only detects a service request. The main application owns authentication and updates.
class OtaTrigger {
public:
    enum class Request { None, Radio, Button };
    static constexpr uint32_t sequenceMs = 5000;
    static constexpr uint32_t buttonMs = 5000;
    static constexpr uint32_t debounceMs = 30;

    // Call once per distinct disc-select press while in CDC mode.
    // The CDC decoder must filter repeat packets and status messages.
    Request selectDisc(uint32_t now, uint8_t disc) {
        if (disc != 6 && disc != 1) {
            cancelRadio();
            return Request::None;
        }
        if (used == 5) discardFirst();
        times[used] = now;
        digits[used++] = disc;
        while (used && uint32_t(now - times[0]) > sequenceMs) discardFirst();
        if (used == 5 && digits[0] == 6 && digits[1] == 1 && digits[2] == 6 &&
            digits[3] == 1 && digits[4] == 6) {
            cancelRadio();
            return Request::Radio;
        }
        return Request::None;
    }

    // Call on exit from CDC mode, another command or lost radio session.
    void cancelRadio() { used = 0; }

    // Call regularly with pressed = (digitalRead(0) == LOW) after application start.
    // Require one stable release before arming, including after a reset.
    Request pollButton(uint32_t now, bool pressed) {
        if (!sampled || pressed != raw) {
            sampled = true;
            raw = pressed;
            changedAt = now;
        }
        if (uint32_t(now - changedAt) >= debounceMs) {
            if (!raw) {
                armed = true;
                holding = false;
            } else if (armed && !holding) {
                holding = true;
                since = changedAt;
            }
        }
        if (pressed && armed && holding && uint32_t(now - since) >= buttonMs) {
            armed = false;
            holding = false;
            cancelRadio();
            return Request::Button;
        }
        return Request::None;
    }

private:
    uint32_t times[5] = {};
    uint8_t digits[5] = {};
    uint8_t used = 0;
    uint32_t since = 0, changedAt = 0;
    bool raw = false, sampled = false, armed = false, holding = false;
    void discardFirst() {
        for (uint8_t i = 1; i < used; ++i) {
            times[i-1] = times[i];
            digits[i-1] = digits[i];
        }
        --used;
    }
};
