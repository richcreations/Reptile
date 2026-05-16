#include "settings.h"

static void applyDefaults(SettingsData& s) {
    s.magic = EEPROM_MAGIC;
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        s.zones[i] = {
            DEFAULT_SETPOINT,
            DEFAULT_KP, DEFAULT_KI, DEFAULT_KD,
            DEFAULT_ALARM_LOW, DEFAULT_ALARM_HIGH
        };
    }
}

void SettingsManager::load(ZoneManager& zm) {
    SettingsData s;
    EEPROM.get(EEPROM_ADDR_START, s);

    if (s.magic != EEPROM_MAGIC) {
        applyDefaults(s);
        EEPROM.put(EEPROM_ADDR_START, s);
    }

    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        zm.setSetpoint(i, s.zones[i].setpoint);
        zm.setTunings(i, s.zones[i].kp, s.zones[i].ki, s.zones[i].kd);
        zm.setAlarmLow(i,  s.zones[i].alarmLow);
        zm.setAlarmHigh(i, s.zones[i].alarmHigh);
    }
}

void SettingsManager::save(const ZoneManager& zm) {
    SettingsData s;
    s.magic = EEPROM_MAGIC;
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        const Zone& z = zm.zone(i);
        s.zones[i] = {
            z.pid.setpoint(),
            z.pid.kp(), z.pid.ki(), z.pid.kd(),
            z.alarmLow, z.alarmHigh
        };
    }
    EEPROM.put(EEPROM_ADDR_START, s);
}
