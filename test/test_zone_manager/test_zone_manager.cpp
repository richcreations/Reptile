#include <unity.h>
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#include "../../src/config.h"
#include "../../src/control/pid.cpp"
#include "../../src/control/autotune.cpp"
#include "../../src/control/zone_manager.cpp"

static ZoneManager zm;

// Helper: build a temps array with a single meaningful zone, rest neutral
static void makeTemps(float temps[ZONE_COUNT], uint8_t zone, float value) {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) temps[i] = 25.0f;
    temps[zone] = value;
}

void setUp() {
    resetMillis();
    zm.begin();
    // Widen alarm windows so only explicitly tested zones alarm
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        zm.setAlarmLow(i,  -50.0f);
        zm.setAlarmHigh(i,  99.0f);
    }
}

void tearDown() {}

// ── running average ───────────────────────────────────────────

void test_avg_single_sample_equals_reading() {
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 26.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL_FLOAT(26.0f, zm.zone(0).currentTemp);
}

void test_avg_two_samples() {
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f); zm.updateTemps(temps);
    makeTemps(temps, 0, 30.0f); zm.updateTemps(temps);
    TEST_ASSERT_EQUAL_FLOAT(25.0f, zm.zone(0).currentTemp);
}

void test_avg_full_buffer() {
    float temps[ZONE_COUNT];
    float values[] = {20.0f, 22.0f, 24.0f, 26.0f};   // avg = 23.0
    // Feed exactly SENSOR_AVG_SAMPLES readings
    for (uint8_t i = 0; i < SENSOR_AVG_SAMPLES; i++) {
        makeTemps(temps, 0, values[i % 4]);
        zm.updateTemps(temps);
    }
    TEST_ASSERT_EQUAL_FLOAT(23.0f, zm.zone(0).currentTemp);
}

void test_avg_rolls_out_oldest() {
    float temps[ZONE_COUNT];
    // Fill with 20s
    for (uint8_t i = 0; i < SENSOR_AVG_SAMPLES; i++) {
        makeTemps(temps, 0, 20.0f);
        zm.updateTemps(temps);
    }
    // Next reading replaces oldest 20 with 24: avg = (20*(N-1) + 24) / N
    makeTemps(temps, 0, 24.0f);
    zm.updateTemps(temps);
    float expected = (20.0f * (SENSOR_AVG_SAMPLES - 1) + 24.0f) / SENSOR_AVG_SAMPLES;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, expected, zm.zone(0).currentTemp);
}

// ── sensor fail ───────────────────────────────────────────────

void test_sensor_fail_flag_set_on_error() {
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_TRUE(zm.zone(0).sensorFail);
}

void test_sensor_fail_forces_pid_output_zero() {
    zm.zone(0).pidOutput = 0.8f;
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, zm.zone(0).pidOutput);
}

void test_sensor_fail_clears_history() {
    float temps[ZONE_COUNT];
    // Build some history
    makeTemps(temps, 0, 25.0f);
    zm.updateTemps(temps);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL(2, zm.zone(0).historyCount);
    // Now fail
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL(0, zm.zone(0).historyCount);
}

void test_sensor_recovery_clears_fail_flag() {
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);
    makeTemps(temps, 0, 25.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_FALSE(zm.zone(0).sensorFail);
}

void test_sensor_recovery_restarts_average_fresh() {
    float temps[ZONE_COUNT];
    // Build history, fail, recover
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    zm.updateTemps(temps);
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);                    // fail: history cleared
    makeTemps(temps, 0, 28.0f);
    zm.updateTemps(temps);                    // recover: first fresh sample
    TEST_ASSERT_EQUAL_FLOAT(28.0f, zm.zone(0).currentTemp);
}

// ── alarms ────────────────────────────────────────────────────

void test_low_alarm_triggers_below_threshold() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_TRUE(zm.zone(0).alarmLowActive);
}

void test_low_alarm_clears_when_temp_recovers() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    // Feed enough above-threshold readings to pull average above alarmLow
    for (uint8_t i = 0; i < SENSOR_AVG_SAMPLES; i++) {
        makeTemps(temps, 0, 30.0f);
        zm.updateTemps(temps);
    }
    TEST_ASSERT_FALSE(zm.zone(0).alarmLowActive);
}

void test_high_alarm_triggers_above_threshold() {
    zm.setAlarmHigh(0, 35.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 40.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_TRUE(zm.zone(0).alarmHighActive);
}

void test_alarm_count_increments_on_first_trigger() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL(1, zm.zone(0).alarmCount);
}

void test_alarm_count_does_not_increment_while_sustained() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    zm.updateTemps(temps);
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL(1, zm.zone(0).alarmCount);
}

void test_alarm_count_increments_on_re_trigger() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);  // trigger
    for (uint8_t i = 0; i < SENSOR_AVG_SAMPLES; i++) {
        makeTemps(temps, 0, 30.0f);
        zm.updateTemps(temps);  // clear
    }
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);  // re-trigger — average pulled back below threshold
    // After enough 20s to dominate the average
    for (uint8_t i = 0; i < SENSOR_AVG_SAMPLES; i++) {
        makeTemps(temps, 0, 20.0f);
        zm.updateTemps(temps);
    }
    TEST_ASSERT_EQUAL(2, zm.zone(0).alarmCount);
}

void test_has_active_alarms_false_initially() {
    TEST_ASSERT_FALSE(zm.hasActiveAlarms());
}

void test_has_active_alarms_true_on_low_alarm() {
    zm.setAlarmLow(0, 25.0f);
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, 20.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_TRUE(zm.hasActiveAlarms());
}

void test_has_active_alarms_true_on_sensor_fail() {
    float temps[ZONE_COUNT];
    makeTemps(temps, 0, -127.0f);
    zm.updateTemps(temps);
    TEST_ASSERT_TRUE(zm.hasActiveAlarms());
}

void test_total_alarm_count_sums_all_zones() {
    zm.setAlarmLow(0, 25.0f);
    zm.setAlarmLow(1, 25.0f);
    float temps[ZONE_COUNT];
    for (uint8_t i = 0; i < ZONE_COUNT; i++) temps[i] = 25.0f;
    temps[0] = 20.0f;
    temps[1] = 20.0f;
    zm.updateTemps(temps);
    TEST_ASSERT_EQUAL(2, zm.totalAlarmCount());
}

// ── relay minimum on/off time ─────────────────────────────────

void test_relay_does_not_switch_before_min_time() {
    zm.zone(0).pidOutput = 0.5f;
    // t=0: timeSinceSwitch = 0 < MIN_RELAY_MS → no switch
    zm.tick();
    TEST_ASSERT_FALSE(zm.zone(0).relayOn);
}

void test_relay_switches_on_after_min_time() {
    zm.zone(0).pidOutput = 0.5f;
    advanceMillis(MIN_RELAY_MS);
    zm.tick();
    TEST_ASSERT_TRUE(zm.zone(0).relayOn);
}

void test_relay_forced_off_immediately_on_zero_output() {
    // Simulate relay being on with a recent switch
    zm.zone(0).relayOn      = true;
    zm.zone(0).lastSwitchMs = millis();   // just switched
    zm.zone(0).pidOutput    = 0.0f;       // force off (sensor fail scenario)
    zm.tick();
    TEST_ASSERT_FALSE(zm.zone(0).relayOn);
}

void test_relay_does_not_switch_off_before_min_time() {
    // Place millis() well into a window so windowStart arithmetic is clean
    advanceMillis(20000);

    zm.zone(0).pidOutput    = 0.5f;
    zm.zone(0).relayOn      = true;
    zm.zone(0).lastSwitchMs = millis();         // just turned on
    zm.zone(0).windowStart  = millis() - (PID_WINDOW_MS / 2 + 1); // elapsed > 50% → desired=false

    zm.tick();  // desired=false but timeSinceSwitch=0 < MIN_RELAY_MS → stay ON
    TEST_ASSERT_TRUE(zm.zone(0).relayOn);

    advanceMillis(MIN_RELAY_MS);
    zm.tick();  // timeSinceSwitch=MIN_RELAY_MS → switch OFF
    TEST_ASSERT_FALSE(zm.zone(0).relayOn);
}

// ─────────────────────────────────────────────────────────────

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_avg_single_sample_equals_reading);
    RUN_TEST(test_avg_two_samples);
    RUN_TEST(test_avg_full_buffer);
    RUN_TEST(test_avg_rolls_out_oldest);

    RUN_TEST(test_sensor_fail_flag_set_on_error);
    RUN_TEST(test_sensor_fail_forces_pid_output_zero);
    RUN_TEST(test_sensor_fail_clears_history);
    RUN_TEST(test_sensor_recovery_clears_fail_flag);
    RUN_TEST(test_sensor_recovery_restarts_average_fresh);

    RUN_TEST(test_low_alarm_triggers_below_threshold);
    RUN_TEST(test_low_alarm_clears_when_temp_recovers);
    RUN_TEST(test_high_alarm_triggers_above_threshold);
    RUN_TEST(test_alarm_count_increments_on_first_trigger);
    RUN_TEST(test_alarm_count_does_not_increment_while_sustained);
    RUN_TEST(test_alarm_count_increments_on_re_trigger);
    RUN_TEST(test_has_active_alarms_false_initially);
    RUN_TEST(test_has_active_alarms_true_on_low_alarm);
    RUN_TEST(test_has_active_alarms_true_on_sensor_fail);
    RUN_TEST(test_total_alarm_count_sums_all_zones);

    RUN_TEST(test_relay_does_not_switch_before_min_time);
    RUN_TEST(test_relay_switches_on_after_min_time);
    RUN_TEST(test_relay_forced_off_immediately_on_zero_output);
    RUN_TEST(test_relay_does_not_switch_off_before_min_time);

    return UNITY_END();
}
