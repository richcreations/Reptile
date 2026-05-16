#include "autotune.h"
#include "../config.h"

#ifndef M_PI
#define M_PI 3.14159265f
#endif

void AutotuneRunner::setRelay(bool on) {
#if RELAY_ACTIVE_HIGH
    digitalWrite(_relayPin, on ? HIGH : LOW);
#else
    digitalWrite(_relayPin, on ? LOW : HIGH);
#endif
}

void AutotuneRunner::start(uint8_t zoneIdx, uint8_t relayPin, float setpoint) {
    _zoneIdx       = zoneIdx;
    _relayPin      = relayPin;
    _setpoint      = setpoint;
    _phase         = Phase::Rising;
    _peakTemp      = -999.0f;
    _troughTemp    =  999.0f;
    _lastPeakTemp  = -999.0f;
    _halfPeriodRise = 0.0f;
    _sumPeriods    = 0.0f;
    _sumAmplitudes = 0.0f;
    _cycleCount    = 0;
    _result        = {};
    _startMs       = millis();
    _phaseStartMs  = _startMs;
    _state         = AutotuneState::Running;
    setRelay(true);  // start with relay ON, temp will rise to setpoint
}

void AutotuneRunner::update(float temp) {
    if (_state != AutotuneState::Running) return;

    uint32_t now = millis();

    if (now - _startMs > TIMEOUT_MS) {
        cancel();
        _state = AutotuneState::Failed;
        return;
    }

    switch (_phase) {
        case Phase::Rising:
            if (temp > _peakTemp) _peakTemp = temp;

            if (temp > _setpoint + NOISEBAND) {
                // Crossed upper band — switch relay off, start falling phase
                setRelay(false);
                _halfPeriodRise = (now - _phaseStartMs) / 1000.0f;
                _lastPeakTemp   = _peakTemp;
                _troughTemp     = temp;      // reset trough tracker
                _phaseStartMs   = now;
                _phase          = Phase::Falling;
            }
            break;

        case Phase::Falling:
            if (temp < _troughTemp) _troughTemp = temp;

            if (temp < _setpoint - NOISEBAND) {
                // Crossed lower band — complete cycle
                float halfPeriodFall = (now - _phaseStartMs) / 1000.0f;
                float period         = _halfPeriodRise + halfPeriodFall;
                float amplitude      = (_lastPeakTemp - _troughTemp) / 2.0f;

                if (amplitude > 0.1f && period > 0.0f) {
                    _sumPeriods    += period;
                    _sumAmplitudes += amplitude;
                    _cycleCount++;

                    if (_cycleCount >= N_CYCLES) {
                        finalize();
                        return;
                    }
                }

                // Start next rising phase
                setRelay(true);
                _peakTemp     = temp;    // reset peak tracker
                _phaseStartMs = now;
                _phase        = Phase::Rising;
            }
            break;
    }
}

void AutotuneRunner::finalize() {
    float avgTu = _sumPeriods    / _cycleCount;
    float avgA  = _sumAmplitudes / _cycleCount;

    // Ultimate gain from relay amplitude d=1 (full on/off)
    float Ku = 4.0f / (M_PI * avgA);

    _result.kp = 0.6f  * Ku;
    _result.ki = _result.kp / (avgTu / 2.0f);
    _result.kd = _result.kp *  (avgTu / 8.0f);

    setRelay(false);
    _state = AutotuneState::Done;
}

void AutotuneRunner::cancel() {
    setRelay(false);
    _state = AutotuneState::Idle;
}

uint32_t AutotuneRunner::elapsedMs() const {
    if (_state == AutotuneState::Idle) return 0;
    return millis() - _startMs;
}
