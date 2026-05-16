#include "zone_manager.h"

void ZoneManager::begin() {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        _zones[i].relayPin        = RELAY_PINS[i];
        _zones[i].pid.setSetpoint(DEFAULT_SETPOINT);
        _zones[i].pid.setTunings(DEFAULT_KP, DEFAULT_KI, DEFAULT_KD);
        _zones[i].pid.reset();
        _zones[i].alarmLow        = DEFAULT_ALARM_LOW;
        _zones[i].alarmHigh       = DEFAULT_ALARM_HIGH;
        _zones[i].currentTemp     = 0.0f;
        _zones[i].pidOutput       = 0.0f;
        _zones[i].windowStart     = millis();
        _zones[i].lastSwitchMs    = 0;
        _zones[i].relayOn         = false;
        _zones[i].historyIdx      = 0;
        _zones[i].historyCount    = 0;
        _zones[i].alarmLowActive  = false;
        _zones[i].alarmHighActive = false;
        _zones[i].sensorFail      = false;
        _zones[i].alarmCount      = 0;
        _autotunePerZone[i]       = nullptr;
        pinMode(RELAY_PINS[i], OUTPUT);
        digitalWrite(RELAY_PINS[i], _relayLevel(false));
    }
    pinMode(PIN_ALARM, OUTPUT);
    digitalWrite(PIN_ALARM, _alarmLevel(false));  // start with alarm off
}

// ── relay / alarm pin levels ─────────────────────────────────────────────────

uint8_t ZoneManager::_relayLevel(bool on) const {
#if RELAY_ACTIVE_HIGH
    return on ? HIGH : LOW;
#else
    return on ? LOW : HIGH;
#endif
}

uint8_t ZoneManager::_alarmLevel(bool on) const {
#if ALARM_ACTIVE_HIGH
    return on ? HIGH : LOW;
#else
    return on ? LOW : HIGH;
#endif
}


// ── autotune ─────────────────────────────────────────────────────────────────

void ZoneManager::setAutotune(uint8_t zoneIdx, AutotuneRunner* runner) {
    _autotunePerZone[zoneIdx] = runner;
}

void ZoneManager::clearAutotune(uint8_t zoneIdx) {
    _autotunePerZone[zoneIdx] = nullptr;
}

void ZoneManager::clearAllAutotunes() {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) _autotunePerZone[i] = nullptr;
}

bool ZoneManager::isAutotuning(uint8_t idx) const {
    return _autotunePerZone[idx] != nullptr
        && _autotunePerZone[idx]->state() == AutotuneState::Running;
}

// ── alarms ───────────────────────────────────────────────────────────────────

bool ZoneManager::hasActiveAlarms() const {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        const Zone& z = _zones[i];
        if (z.alarmLowActive || z.alarmHighActive || z.sensorFail) return true;
    }
    return false;
}

uint32_t ZoneManager::totalAlarmCount() const {
    uint32_t total = 0;
    for (uint8_t i = 0; i < ZONE_COUNT; i++) total += _zones[i].alarmCount;
    return total;
}

void ZoneManager::checkAlarms(uint8_t idx, float temp) {
    Zone& z = _zones[idx];

    // Low alarm — triggers on descent, clears when temp recovers
    if (temp < z.alarmLow) {
        if (!z.alarmLowActive) {
            z.alarmLowActive = true;
            if (z.alarmCount < UINT16_MAX) z.alarmCount++;
        }
    } else {
        z.alarmLowActive = false;
    }

    // High alarm — triggers on ascent, clears when temp recovers
    if (temp > z.alarmHigh) {
        if (!z.alarmHighActive) {
            z.alarmHighActive = true;
            if (z.alarmCount < UINT16_MAX) z.alarmCount++;
        }
    } else {
        z.alarmHighActive = false;
    }
}

// ── main update / tick ───────────────────────────────────────────────────────

void ZoneManager::updateTemps(const float temps[ZONE_COUNT]) {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        Zone& z = _zones[i];

        if (temps[i] <= -100.0f) {
            // Sensor error — shut zone down safely
            if (!z.sensorFail) {
                z.sensorFail     = true;
                z.historyIdx     = 0;    // discard stale history on first fail
                z.historyCount   = 0;
                z.pid.reset();
                if (z.alarmCount < UINT16_MAX) z.alarmCount++;
            }
            z.pidOutput = 0.0f;   // relay will be forced off in tick()

            // Also abort any running autotune — relay safety takes priority
            if (_autotunePerZone[i]
                    && _autotunePerZone[i]->state() == AutotuneState::Running) {
                _autotunePerZone[i]->cancel();   // turns relay off, state → Idle
                _autotunePerZone[i] = nullptr;
            }
            continue;
        }

        z.sensorFail = false;

        // ── running average ───────────────────────────────────────
        z.tempHistory[z.historyIdx] = temps[i];
        z.historyIdx = (z.historyIdx + 1) % SENSOR_AVG_SAMPLES;
        if (z.historyCount < SENSOR_AVG_SAMPLES) z.historyCount++;

        float sum = 0.0f;
        for (uint8_t j = 0; j < z.historyCount; j++) sum += z.tempHistory[j];
        float avgTemp = sum / z.historyCount;

        z.currentTemp = avgTemp;   // display and alarms use the smoothed value

        if (isAutotuning(i)) {
            _autotunePerZone[i]->update(avgTemp);
        } else {
            z.pidOutput = z.pid.compute(avgTemp);
            checkAlarms(i, avgTemp);
        }
    }
    // Alarm pin blink is handled in tick().
}

void ZoneManager::tick() {
    uint32_t now = millis();

    // ── alarm pin blink at 1 Hz ──────────────────────────────────
    if (hasActiveAlarms()) {
        if (now - _alarmBlinkMs >= ALARM_BLINK_MS) {
            _alarmBlinkMs    = now;
            _alarmBlinkState = !_alarmBlinkState;
            digitalWrite(PIN_ALARM, _alarmLevel(_alarmBlinkState));
        }
    } else if (_alarmBlinkState) {
        _alarmBlinkState = false;
        _alarmBlinkMs    = 0;
        digitalWrite(PIN_ALARM, _alarmLevel(false));
    }

    // ── relay drive with minimum on/off time ─────────────────────
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        if (isAutotuning(i)) continue;

        Zone& z = _zones[i];

        // Sensor fail or zero output: force relay off immediately
        if (z.pidOutput == 0.0f) {
            if (z.relayOn) {
                z.relayOn      = false;
                z.lastSwitchMs = now;
            }
            digitalWrite(z.relayPin, _relayLevel(false));
            continue;
        }

        uint32_t elapsed = now - z.windowStart;
        if (elapsed >= PID_WINDOW_MS) {
            z.windowStart = now;
            elapsed       = 0;
        }

        bool desired = (elapsed < (uint32_t)(z.pidOutput * PID_WINDOW_MS));

        if (desired != z.relayOn && (now - z.lastSwitchMs) >= MIN_RELAY_MS) {
            z.relayOn      = desired;
            z.lastSwitchMs = now;
        }

        digitalWrite(z.relayPin, _relayLevel(z.relayOn));
    }
}
