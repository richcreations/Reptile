#include "ds18b20.h"

void DS18B20Manager::begin() {
    _dt.begin();
    _dt.setWaitForConversion(false);
    _dt.setResolution(DS18B20_RESOLUTION);
    _found = _dt.getDeviceCount();
    for (uint8_t i = 0; i < DS18B20_COUNT; i++) _temps[i] = DS18B20_ERR;
}

void DS18B20Manager::requestConversion() {
    _dt.requestTemperatures();
    _convStartMs = millis();
}

bool DS18B20Manager::conversionReady() const {
    return (millis() - _convStartMs) >= DS18B20_CONV_MS;
}

void DS18B20Manager::readAll() {
    for (uint8_t i = 0; i < DS18B20_COUNT; i++) {
        if (!addrConfigured(ZONE_ADDRS[i])) {
            _temps[i] = DS18B20_ERR;
            continue;
        }
        float t = _dt.getTempC(ZONE_ADDRS[i]);
        _temps[i] = (t == DEVICE_DISCONNECTED_C) ? DS18B20_ERR : t;
    }
}

void DS18B20Manager::printAddresses() {
    Serial.print(F("DS18B20 sensors found: "));
    Serial.println(_found);
    Serial.println(F("Copy into ZONE_ADDRS in config.h (then assign to zones):"));

    for (uint8_t i = 0; i < _found; i++) {
        uint8_t addr[8];
        if (!_dt.getAddress(addr, i)) continue;

        Serial.print(F("  { "));
        for (uint8_t b = 0; b < 8; b++) {
            Serial.print(F("0x"));
            if (addr[b] < 0x10) Serial.print('0');
            Serial.print(addr[b], HEX);
            if (b < 7) Serial.print(F(", "));
        }
        Serial.print(F(" },  // sensor "));
        Serial.println(i);
    }
}
