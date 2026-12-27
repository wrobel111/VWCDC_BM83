// Test stołowy dla HW 0.1. Odłącz USB, adaptery i radio. JP7 otwarta, JP8 zwarta, JP6 otwarta. Użyj zasilacza 12 V na X1.16 i steruj ACC na X1.14 względem X1.8.
// Nie wgrywaj na jedyny egzemplarz bez zachowania docelowego firmware.
#include <Arduino.h>
#include "AccTimer.h"

constexpr uint8_t holdPin = 12, accPin = 32;
AccTimer timer;
AccTimer::State previous = AccTimer::State::Run;

void setup() {
    pinMode(holdPin, OUTPUT);
    digitalWrite(holdPin, HIGH);  // przed inicjalizacją pozostałych urządzeń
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
            // W emulatorze rozpocznij wyciszanie i zamknięcie sesji BM83.
            Serial.println("ACC OFF - przygotowanie do wylaczenia");
            break;
        case AccTimer::State::Run:
            digitalWrite(holdPin, HIGH);
            // W emulatorze przywróć sesję BM83 i audio, jeśli zamykanie się zaczęło.
            Serial.println("ACC ON - anulowano wylaczenie");
            break;
        case AccTimer::State::Release:
            // W emulatorze zakończ procedurę BM83 przed tą chwilą.
            digitalWrite(holdPin, LOW);
            break;
    }
}
