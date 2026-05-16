#pragma once
#include <Arduino.h>

// Discrete PID with derivative-on-measurement (avoids setpoint-change kick)
// and clamping anti-windup. Output is clamped to [0.0, 1.0].
class PID {
public:
    void   setTunings(float kp, float ki, float kd);
    void   setSetpoint(float sp) { _setpoint = sp; }
    float  setpoint() const      { return _setpoint; }
    float  kp()       const      { return _kp; }
    float  ki()       const      { return _ki; }
    float  kd()       const      { return _kd; }

    // Feed a new measurement and get the output [0.0-1.0].
    // Should only be called when a fresh sensor reading is available.
    float  compute(float measurement);
    void   reset();

private:
    float _kp       = 2.0f;
    float _ki       = 0.5f;
    float _kd       = 0.1f;
    float _setpoint = 0.0f;

    float _integral    = 0.0f;
    float _lastMeasure = 0.0f;
    bool  _firstRun    = true;
};
