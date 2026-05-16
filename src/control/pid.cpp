#include "pid.h"
#include "../config.h"

void PID::setTunings(float kp, float ki, float kd) {
    _kp = kp;
    _ki = ki;
    _kd = kd;
}

float PID::compute(float measurement) {
    if (_firstRun) {
        _lastMeasure = measurement;
        _firstRun    = false;
        return 0.0f;
    }

    // DS18B20 poll interval in seconds — PID samples match sensor cadence
    constexpr float dt = DS18B20_POLL_MS / 1000.0f;

    float error      = _setpoint - measurement;
    float derivative = (_lastMeasure - measurement) / dt;  // derivative on measurement

    // Provisional output before clamping
    float provisional = _kp * error
                      + _ki * (_integral + error * dt)
                      + _kd * derivative;

    // Clamping anti-windup: only integrate when output is not saturated
    if (provisional > 0.0f && provisional < 1.0f) {
        _integral += error * dt;
    }

    _lastMeasure = measurement;

    float output = _kp * error + _ki * _integral + _kd * derivative;
    return constrain(output, 0.0f, 1.0f);
}

void PID::reset() {
    _integral = 0.0f;
    _firstRun = true;
}
