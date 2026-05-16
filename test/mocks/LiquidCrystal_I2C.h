#pragma once
#include <stdint.h>

class LiquidCrystal_I2C {
public:
    LiquidCrystal_I2C(uint8_t, uint8_t, uint8_t) {}
    void init()                          {}
    void backlight()                     {}
    void clear()                         {}
    void setCursor(uint8_t, uint8_t)     {}
    template<typename T> void print(T)   {}
};
