#include <unity.h>
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <EEPROM.h>

#include "../../src/config.h"
#include "../../src/control/pid.cpp"
#include "../../src/control/autotune.cpp"
#include "../../src/control/zone_manager.cpp"
#include "../../src/storage/settings.cpp"

static ZoneManager     zm;
static SettingsManager settings;

void setUp() {
    resetMillis();
    memset(_eeprom, 0, sizeof(_eeprom));   // blank EEPROM (bad magic) before each test
    zm.begin();
}

void tearDown() {}

// ── defaults on blank EEPROM ──────────────────────────────────

void test_defaults_written_when_eeprom_blank() {
    settings.load(zm);
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_SETPOINT,   zm.zone(0).pid.setpoint());
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_ALARM_LOW,  zm.zone(0).alarmLow);
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_ALARM_HIGH, zm.zone(0).alarmHigh);
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_KP,         zm.zone(0).pid.kp());
}

void test_defaults_applied_to_all_zones() {
    settings.load(zm);
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        TEST_ASSERT_EQUAL_FLOAT(DEFAULT_SETPOINT, zm.zone(i).pid.setpoint());
    }
}

// ── save / load round-trip ────────────────────────────────────

void test_setpoint_survives_save_load() {
    settings.load(zm);            // write defaults, establish magic
    zm.setSetpoint(0, 31.5f);
    settings.save(zm);

    ZoneManager zm2;
    zm2.begin();
    settings.load(zm2);
    TEST_ASSERT_EQUAL_FLOAT(31.5f, zm2.zone(0).pid.setpoint());
}

void test_alarm_thresholds_survive_save_load() {
    settings.load(zm);
    zm.setAlarmLow(0,  18.0f);
    zm.setAlarmHigh(0, 42.0f);
    settings.save(zm);

    ZoneManager zm2;
    zm2.begin();
    settings.load(zm2);
    TEST_ASSERT_EQUAL_FLOAT(18.0f, zm2.zone(0).alarmLow);
    TEST_ASSERT_EQUAL_FLOAT(42.0f, zm2.zone(0).alarmHigh);
}

void test_pid_tunings_survive_save_load() {
    settings.load(zm);
    zm.setTunings(3, 1.5f, 0.3f, 0.07f);
    settings.save(zm);

    ZoneManager zm2;
    zm2.begin();
    settings.load(zm2);
    TEST_ASSERT_EQUAL_FLOAT(1.5f,  zm2.zone(3).pid.kp());
    TEST_ASSERT_EQUAL_FLOAT(0.3f,  zm2.zone(3).pid.ki());
    TEST_ASSERT_EQUAL_FLOAT(0.07f, zm2.zone(3).pid.kd());
}

void test_all_zones_preserved_independently() {
    settings.load(zm);
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        zm.setSetpoint(i, 20.0f + i);   // 20, 21, 22 … 27
    }
    settings.save(zm);

    ZoneManager zm2;
    zm2.begin();
    settings.load(zm2);
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        TEST_ASSERT_EQUAL_FLOAT(20.0f + i, zm2.zone(i).pid.setpoint());
    }
}

void test_corrupt_magic_resets_to_defaults() {
    settings.load(zm);            // write valid data
    zm.setSetpoint(0, 99.0f);
    settings.save(zm);

    // Corrupt the magic byte
    _eeprom[EEPROM_ADDR_START] = ~EEPROM_MAGIC;

    ZoneManager zm2;
    zm2.begin();
    settings.load(zm2);           // should detect bad magic, write defaults
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_SETPOINT, zm2.zone(0).pid.setpoint());
}

// ─────────────────────────────────────────────────────────────

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_defaults_written_when_eeprom_blank);
    RUN_TEST(test_defaults_applied_to_all_zones);
    RUN_TEST(test_setpoint_survives_save_load);
    RUN_TEST(test_alarm_thresholds_survive_save_load);
    RUN_TEST(test_pid_tunings_survive_save_load);
    RUN_TEST(test_all_zones_preserved_independently);
    RUN_TEST(test_corrupt_magic_resets_to_defaults);

    return UNITY_END();
}
