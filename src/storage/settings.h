#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "../config.h"
#include "../control/zone_manager.h"

struct ZoneConfig {
    float setpoint;
    float kp, ki, kd;
    float alarmLow, alarmHigh;
};

struct SettingsData {
    uint8_t    magic;
    ZoneConfig zones[ZONE_COUNT];
};

class SettingsManager {
public:
    void load(ZoneManager& zm);
    void save(const ZoneManager& zm);
};
