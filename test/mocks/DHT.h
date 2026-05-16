#pragma once
#include <stdint.h>
#include <math.h>   // NAN

#define DHT22 22

class DHT {
public:
    DHT(uint8_t, uint8_t) {}
    void  begin()              {}
    float readTemperature()    { return NAN; }
    float readHumidity()       { return NAN; }
};
