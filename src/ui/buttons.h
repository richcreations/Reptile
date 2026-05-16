#pragma once
#include <Arduino.h>
#include "../config.h"

enum class BtnEvent : uint8_t { None, Up, Down, Select, Back };

class Buttons {
public:
    void     begin();
    BtnEvent poll();   // returns one event per call; handles debounce + auto-repeat

private:
    static constexpr uint8_t PINS[4] = {
        PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_SELECT, PIN_BTN_BACK
    };

    bool     _state[4]        = {};
    uint32_t _pressedMs[4]    = {};
    uint32_t _lastRepeatMs[4] = {};
    bool     _repeating[4]    = {};
};
