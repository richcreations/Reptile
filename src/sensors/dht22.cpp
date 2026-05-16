#include "dht22.h"

void DHT22Manager::begin() {
    for (uint8_t i = 0; i < DHT_COUNT; i++) {
        _sensors[i].begin();
        _readings[i] = { 0.0f, 0.0f, false };
    }
}

void DHT22Manager::tick() {
    if (millis() - _lastReadMs < DHT_POLL_MS) return;
    _lastReadMs = millis();

    float h = _sensors[_nextIdx].readHumidity();
    float t = _sensors[_nextIdx].readTemperature();

    _readings[_nextIdx].valid = !isnan(h) && !isnan(t);
    if (_readings[_nextIdx].valid) {
        _readings[_nextIdx].temp     = t;
        _readings[_nextIdx].humidity = h;
    }

    _nextIdx = (_nextIdx + 1) % DHT_COUNT;
}
