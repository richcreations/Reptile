#pragma once
#include <stdint.h>
#include "OneWire.h"

#define DEVICE_DISCONNECTED_C  -127.0f

class DallasTemperature {
public:
    DallasTemperature(OneWire*) {}
    void    begin()                          {}
    void    setWaitForConversion(bool)       {}
    void    setResolution(uint8_t)           {}
    void    requestTemperatures()            {}
    uint8_t getDeviceCount()                 { return 8; }

    // Address-based API used by ds18b20.cpp
    bool    getAddress(uint8_t* addr, uint8_t idx) {
        memset(addr, 0, 8);
        addr[0] = 0x28;
        addr[7] = idx + 1;   // unique per sensor
        return true;
    }
    float   getTempC(const uint8_t*)         { return 25.0f; }
};
