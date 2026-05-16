#pragma once
#include <Arduino.h>
#include "../config.h"

struct AutotuneResult {
    float kp, ki, kd;
};

enum class AutotuneState : uint8_t { Idle, Running, Done, Failed };

// Relay feedback autotuner (Åström-Hägglund method).
// Forces the zone into bang-bang control, measures the natural oscillation,
// and derives Ziegler-Nichols PID parameters from the result.
//
// Usage:
//   runner.start(zoneIdx, relayPin, setpoint);
//   // each time a fresh temp reading arrives:
//   runner.update(temp);
//   // when runner.state() == Done, read runner.result()
class AutotuneRunner {
public:
    static constexpr uint8_t  N_CYCLES   = AUTOTUNE_CYCLES;
    static constexpr float    NOISEBAND  = AUTOTUNE_NOISEBAND;    // ±°C relay hysteresis
    static constexpr uint32_t TIMEOUT_MS = 1800000UL; // 30 min max

    void start(uint8_t zoneIdx, uint8_t relayPin, float setpoint);
    void update(float temp);   // call on each fresh DS18B20 reading
    void cancel();

    AutotuneState         state()      const { return _state; }
    uint8_t               zoneIdx()    const { return _zoneIdx; }
    uint8_t               cyclesDone() const { return _cycleCount; }
    uint32_t              elapsedMs()  const;
    const AutotuneResult& result()     const { return _result; }

private:
    enum class Phase : uint8_t { Rising, Falling };

    void setRelay(bool on);
    void finalize();

    AutotuneState  _state      = AutotuneState::Idle;
    Phase          _phase      = Phase::Rising;
    uint8_t        _zoneIdx    = 0;
    uint8_t        _relayPin   = 0;
    float          _setpoint   = 0.0f;

    float    _peakTemp         = -999.0f;
    float    _troughTemp       =  999.0f;
    float    _lastPeakTemp     = -999.0f;
    float    _halfPeriodRise   = 0.0f;   // seconds
    uint32_t _phaseStartMs     = 0;
    uint32_t _startMs          = 0;

    float   _sumPeriods        = 0.0f;
    float   _sumAmplitudes     = 0.0f;
    uint8_t _cycleCount        = 0;

    AutotuneResult _result     = {};
};
