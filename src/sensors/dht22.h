#pragma once
#include <Arduino.h>
#include <DHT.h>
#include "../config.h"

struct DHTReading {
    float    temp;
    float    humidity;
    bool     valid;
};

class DHT22Manager {
public:
    void begin();
    void tick();   // call every loop — reads one sensor per poll interval

    const DHTReading& reading(uint8_t idx) const { return _readings[idx]; }

private:
    DHT _sensors[2] = {
        DHT(PIN_DHT_LEFT,  DHT22),
        DHT(PIN_DHT_RIGHT, DHT22)
    };
    DHTReading _readings[2]  = {};
    uint32_t   _lastReadMs   = 0;
    uint8_t    _nextIdx      = 0;
};
