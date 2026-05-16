#pragma once
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "../config.h"

#define DS18B20_ERR  -127.0f   // returned when a read fails

class DS18B20Manager {
public:
    void begin();

    // Non-blocking conversion flow — call requestConversion(), then
    // check conversionReady() before calling readAll().
    void    requestConversion();
    bool    conversionReady() const;
    void    readAll();

    // Print all found addresses to Serial in config.h paste format.
    // Call once at startup to identify and label sensors.
    void    printAddresses();

    float   temp(uint8_t zone) const { return _temps[zone]; }
    bool    valid(uint8_t zone) const { return _temps[zone] > -100.0f; }
    uint8_t foundCount()       const { return _found; }

private:
    OneWire          _ow{ PIN_ONE_WIRE };
    DallasTemperature _dt{ &_ow };
    float            _temps[DS18B20_COUNT];
    uint8_t          _found = 0;
    uint32_t         _convStartMs = 0;
};
