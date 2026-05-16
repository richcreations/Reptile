#pragma once
#include <Arduino.h>
#include "../config.h"
#include "pid.h"

struct Zone {
    uint8_t  relayPin;
    PID      pid;

    float    currentTemp     = 0.0f;    // running average of last SENSOR_AVG_SAMPLES readings
    float    pidOutput       = 0.0f;    // 0.0–1.0: fraction of window to heat
    uint32_t windowStart     = 0;
    uint32_t lastSwitchMs    = 0;
    bool     relayOn         = false;

    // ── sensor averaging ─────────────────────────────────────────
    float   tempHistory[SENSOR_AVG_SAMPLES] = {};
    uint8_t historyIdx   = 0;
    uint8_t historyCount = 0;   // samples collected so far (≤ SENSOR_AVG_SAMPLES)

    // ── alarms ───────────────────────────────────────────────────
    float    alarmLow        = 10.0f;
    float    alarmHigh       = 45.0f;
    bool     alarmLowActive  = false;
    bool     alarmHighActive = false;
    bool     sensorFail      = false;
    uint16_t alarmCount      = 0;
};
