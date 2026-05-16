#pragma once
#include <Arduino.h>
#include "zone.h"
#include "autotune.h"
#include "../config.h"

#define ZONE_COUNT 8

class ZoneManager {
public:
    void begin();

    // Called when fresh DS18B20 readings arrive — runs PID/autotune and checks alarms.
    void updateTemps(const float temps[ZONE_COUNT]);

    // Called every loop — drives relays from PID outputs, skips autotuning zones.
    void tick();

    Zone&       zone(uint8_t idx)       { return _zones[idx]; }
    const Zone& zone(uint8_t idx) const { return _zones[idx]; }

    void setSetpoint(uint8_t idx, float sp)                     { _zones[idx].pid.setSetpoint(sp); }
    void setTunings(uint8_t idx, float kp, float ki, float kd)  { _zones[idx].pid.setTunings(kp, ki, kd); }
    void setAlarmLow(uint8_t idx, float val)                    { _zones[idx].alarmLow  = val; }
    void setAlarmHigh(uint8_t idx, float val)                   { _zones[idx].alarmHigh = val; }

    bool     hasActiveAlarms()  const;
    uint32_t totalAlarmCount()  const;

    // Per-zone autotune registration
    void setAutotune(uint8_t zoneIdx, AutotuneRunner* runner);
    void clearAutotune(uint8_t zoneIdx);
    void clearAllAutotunes();
    bool isAutotuning(uint8_t idx) const;

private:
    Zone            _zones[ZONE_COUNT];
    AutotuneRunner* _autotunePerZone[ZONE_COUNT] = {};

    void    checkAlarms(uint8_t idx, float temp);
    uint8_t _relayLevel(bool on) const;
    uint8_t _alarmLevel(bool on) const;

    uint32_t _alarmBlinkMs    = 0;
    bool     _alarmBlinkState = false;
};
