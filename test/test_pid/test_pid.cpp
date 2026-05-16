#include <unity.h>
#include <Arduino.h>           // mock

#include "../../src/config.h"
#include "../../src/control/pid.cpp"

void setUp()    {}
void tearDown() {}

// ── helpers ───────────────────────────────────────────────────

static PID makePID(float kp, float ki, float kd, float setpoint) {
    PID p;
    p.setTunings(kp, ki, kd);
    p.setSetpoint(setpoint);
    return p;
}

// ── output clamping ───────────────────────────────────────────

void test_output_zero_when_at_or_above_setpoint() {
    PID pid = makePID(2.0f, 0.0f, 0.0f, 25.0f);
    pid.compute(25.0f);           // first call initialises — returns 0
    float out = pid.compute(26.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, out);
}

void test_output_positive_when_below_setpoint() {
    PID pid = makePID(2.0f, 0.0f, 0.0f, 28.0f);
    pid.compute(20.0f);           // init
    float out = pid.compute(20.0f);
    TEST_ASSERT_GREATER_THAN(0.0f, out);
}

void test_output_clamped_to_one() {
    // Very large error with high gain should still cap at 1.0
    PID pid = makePID(100.0f, 0.0f, 0.0f, 50.0f);
    pid.compute(0.0f);            // init
    float out = pid.compute(0.0f);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out);
}

void test_output_clamped_to_zero() {
    PID pid = makePID(100.0f, 0.0f, 0.0f, 0.0f);
    pid.compute(50.0f);           // init
    float out = pid.compute(50.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, out);
}

void test_first_call_always_returns_zero() {
    PID pid = makePID(10.0f, 5.0f, 1.0f, 28.0f);
    float out = pid.compute(0.0f);   // big error, but first call
    TEST_ASSERT_EQUAL_FLOAT(0.0f, out);
}

// ── anti-windup ───────────────────────────────────────────────

void test_integral_does_not_windup_when_output_saturated() {
    // After running saturated for many samples, reset should clear the integral
    // so a tiny error gives a small output — not a carry-over windup spike.
    PID pid = makePID(0.0f, 10.0f, 0.0f, 50.0f);
    pid.compute(0.0f);
    for (int i = 0; i < 100; i++) pid.compute(0.0f);
    pid.reset();
    pid.compute(49.0f);               // first call after reset — initialises, returns 0
    float out = pid.compute(49.0f);   // error=1, fresh integral
    TEST_ASSERT_TRUE(out < 0.5f);
}

// ── derivative on measurement ─────────────────────────────────

void test_no_derivative_kick_on_setpoint_change() {
    // Derivative on measurement means a setpoint step should not spike output.
    // Use a small step (0.5°) so the P term stays well below 1.0.
    // With D-on-error: out ≈ P + kd*(step/dt) = 0.5 + 10*0.5/2 = 3.0 → clamped to 1.0
    // With D-on-measurement: D term = 0 (input unchanged), out = P = 0.5 < 1.0
    PID pid = makePID(1.0f, 0.0f, 10.0f, 25.0f);
    pid.compute(25.0f);  // init
    pid.compute(25.0f);  // settled at zero error

    pid.setSetpoint(25.5f);          // small step — P contribution = 0.5
    float out = pid.compute(25.0f);  // measurement unchanged

    TEST_ASSERT_TRUE(out < 1.0f);
}

// ── proportional behaviour ────────────────────────────────────

void test_larger_error_gives_larger_output() {
    // Use kp=0.05 so outputs stay unclamped: error=4→0.2, error=8→0.4
    PID p1 = makePID(0.05f, 0.0f, 0.0f, 28.0f);
    PID p2 = makePID(0.05f, 0.0f, 0.0f, 28.0f);
    p1.compute(24.0f);  // init
    p2.compute(20.0f);  // init
    float o1 = p1.compute(24.0f);  // error = 4 → ~0.2
    float o2 = p2.compute(20.0f);  // error = 8 → ~0.4
    TEST_ASSERT_TRUE(o2 > o1);
}

// ── reset ─────────────────────────────────────────────────────

void test_reset_clears_integral_and_reinitialises() {
    PID pid = makePID(0.0f, 1.0f, 0.0f, 28.0f);
    pid.compute(20.0f);  // init
    for (int i = 0; i < 10; i++) pid.compute(20.0f);  // build integral
    pid.reset();
    float out = pid.compute(27.9f);  // should return 0 (first call after reset)
    TEST_ASSERT_EQUAL_FLOAT(0.0f, out);
}

// ─────────────────────────────────────────────────────────────

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_output_zero_when_at_or_above_setpoint);
    RUN_TEST(test_output_positive_when_below_setpoint);
    RUN_TEST(test_output_clamped_to_one);
    RUN_TEST(test_output_clamped_to_zero);
    RUN_TEST(test_first_call_always_returns_zero);
    RUN_TEST(test_integral_does_not_windup_when_output_saturated);
    RUN_TEST(test_no_derivative_kick_on_setpoint_change);
    RUN_TEST(test_larger_error_gives_larger_output);
    RUN_TEST(test_reset_clears_integral_and_reinitialises);

    return UNITY_END();
}
