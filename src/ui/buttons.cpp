#include "buttons.h"

// Out-of-class definition required for ODR-use in C++14
constexpr uint8_t Buttons::PINS[4];

void Buttons::begin() {
    for (uint8_t i = 0; i < 4; i++) {
        pinMode(PINS[i], INPUT_PULLUP);
        _state[i] = HIGH;
    }
}

BtnEvent Buttons::poll() {
    uint32_t now = millis();

    for (uint8_t i = 0; i < 4; i++) {
        bool reading = (digitalRead(PINS[i]) == LOW);   // active LOW

        if (reading != _state[i]) {
            // Wait for debounce period before acting on state change
            if ((now - _pressedMs[i]) < BTN_DEBOUNCE_MS) continue;

            _state[i]     = reading;
            _pressedMs[i] = now;

            if (reading) {
                // Initial press edge
                _repeating[i] = false;
                return static_cast<BtnEvent>(i + 1);
            }
        } else if (reading) {
            // Button is held — handle auto-repeat for UP and DOWN only
            bool isUpDown = (i == 0 || i == 1);
            if (!isUpDown) continue;

            if (!_repeating[i] && (now - _pressedMs[i]) >= BTN_REPEAT_DELAY_MS) {
                _repeating[i]    = true;
                _lastRepeatMs[i] = now;
                return static_cast<BtnEvent>(i + 1);
            } else if (_repeating[i] && (now - _lastRepeatMs[i]) >= BTN_REPEAT_MS) {
                _lastRepeatMs[i] = now;
                return static_cast<BtnEvent>(i + 1);
            }
        }
    }

    return BtnEvent::None;
}
