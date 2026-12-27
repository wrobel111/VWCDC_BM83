// HW 0.1 bench test. Disconnect USB, adapters and radio. Open JP6 and JP7, close JP8.
// Supply 12 V at X1.16 and switch ACC on X1.14, both relative to X1.8.
// Back up the application firmware before flashing your only board.
#include <Arduino.h>
#include "AccTimer.h"

constexpr uint8_t holdPin = 12, accPin = 32;
AccTimer timer;
AccTimer::State previous = AccTimer::State::Run;

void setup() {
    pinMode(holdPin, OUTPUT);
    digitalWrite(holdPin, HIGH);  // before initializing other peripherals
    pinMode(accPin, INPUT);
    analogSetPinAttenuation(accPin, ADC_11db);
    Serial.begin(115200);
    Serial.println("HOLD=1");
}

void loop() {
    static uint32_t last = 0;
    const uint32_t now = millis();
    if (uint32_t(now - last) < 10) return;
    last = now;
    const auto state = timer.update(now, analogReadMilliVolts(accPin));
    if (state == previous) return;
    previous = state;
    switch (state) {
        case AccTimer::State::Shutdown:
            // In the emulator, mute audio and start closing the BM83 session.
            Serial.println("ACC OFF - preparing to shut down");
            break;
        case AccTimer::State::Run:
            digitalWrite(holdPin, HIGH);
            // Restore the BM83 session and audio if shutdown has started.
            Serial.println("ACC ON - shutdown canceled");
            break;
        case AccTimer::State::Release:
            // Complete BM83 shutdown before reaching this point.
            digitalWrite(holdPin, LOW);
            break;
    }
}
