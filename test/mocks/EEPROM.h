#pragma once
#include <stdint.h>
#include <string.h>

static uint8_t _eeprom[512] = {};

struct EEPROMClass {
    template<typename T>
    void get(int addr, T& val) {
        memcpy(&val, _eeprom + addr, sizeof(T));
    }
    template<typename T>
    void put(int addr, const T& val) {
        memcpy(_eeprom + addr, &val, sizeof(T));
    }
};
static EEPROMClass EEPROM;
