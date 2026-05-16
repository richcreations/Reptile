#include <unity.h>
#include <Arduino.h>            // mock
#include <LiquidCrystal_I2C.h>  // mock
#include <OneWire.h>            // mock
#include <DallasTemperature.h>  // mock
#include <DHT.h>                // mock
#include <EEPROM.h>             // mock

// Pull in all source units in dependency order
#include "../../src/config.h"
#include "../../src/control/pid.cpp"
#include "../../src/control/autotune.cpp"
#include "../../src/control/zone_manager.cpp"
#include "../../src/sensors/ds18b20.cpp"
#include "../../src/sensors/dht22.cpp"
#include "../../src/storage/settings.cpp"
#include "../../src/ui/display.cpp"
#include "../../src/ui/buttons.cpp"
#include "../../src/ui/menu.cpp"

// ── fixture ───────────────────────────────────────────────────

static ZoneManager     zm;
static DHT22Manager    dht;
static Display         disp;
static SettingsManager stg;
static Menu            menu;

void setUp() {
    resetMillis();
    zm.begin();
    stg.load(zm);
    disp.begin();
    menu.begin(&zm, &dht, &disp, &stg);
}

void tearDown() {}

// ── home screen cycling ───────────────────────────────────────

void test_initial_state_is_home_lamps() {
    TEST_ASSERT_EQUAL(MenuState::Home,        menu.state());
    TEST_ASSERT_EQUAL(HomeScreen::Lamps,      menu.homeScreen());
}

void test_down_cycles_home_lamps_to_mats() {
    menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_EQUAL(HomeScreen::Mats,       menu.homeScreen());
}

void test_down_cycles_home_mats_to_info() {
    menu.handleEvent(BtnEvent::Down);
    menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_EQUAL(HomeScreen::Info,       menu.homeScreen());
}

void test_home_screen_wraps_around() {
    // Info → Down → Lamps
    menu.handleEvent(BtnEvent::Down);
    menu.handleEvent(BtnEvent::Down);
    menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_EQUAL(HomeScreen::Lamps,      menu.homeScreen());
}

void test_up_cycles_home_lamps_to_info() {
    menu.handleEvent(BtnEvent::Up);
    TEST_ASSERT_EQUAL(HomeScreen::Info,       menu.homeScreen());
}

// ── select enters zone-select ─────────────────────────────────

void test_select_from_home_enters_zone_select() {
    menu.handleEvent(BtnEvent::Select);
    TEST_ASSERT_EQUAL(MenuState::ZoneSelect,  menu.state());
    TEST_ASSERT_EQUAL(0,                      menu.selectedZone());
}

// ── back from zone-select returns home ───────────────────────

void test_back_from_zone_select_returns_home() {
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Back);
    TEST_ASSERT_EQUAL(MenuState::Home,        menu.state());
}

// ── zone navigation ───────────────────────────────────────────

void test_zone_select_down_increments_zone() {
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_EQUAL(1, menu.selectedZone());
}

void test_zone_select_up_from_zone0_wraps_to_tune_all() {
    // "Tune All" is the item above zone 0 — UP wraps there
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Up);
    TEST_ASSERT_EQUAL(ZONE_COUNT, menu.selectedZone());
}

void test_zone_select_down_from_tune_all_wraps_to_zone0() {
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Up);                          // → Tune All
    menu.handleEvent(BtnEvent::Down);                        // → zone 0
    TEST_ASSERT_EQUAL(0, menu.selectedZone());
}

void test_zone_select_down_stops_at_tune_all() {
    // 8 DOWN presses from zone 0 reaches the Tune All item (position ZONE_COUNT)
    menu.handleEvent(BtnEvent::Select);
    for (int i = 0; i < 8; i++) menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_EQUAL(ZONE_COUNT, menu.selectedZone());
}

void test_select_tune_all_enters_tune_all_state() {
    menu.handleEvent(BtnEvent::Select);   // → ZoneSelect
    menu.handleEvent(BtnEvent::Up);       // → Tune All item
    menu.handleEvent(BtnEvent::Select);   // → TuneAll
    TEST_ASSERT_EQUAL(MenuState::TuneAll, menu.state());
}

void test_back_cancels_tune_all_returns_zone_select() {
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Up);
    menu.handleEvent(BtnEvent::Select);   // start TuneAll
    menu.handleEvent(BtnEvent::Back);     // cancel
    TEST_ASSERT_EQUAL(MenuState::ZoneSelect, menu.state());
}

// ── zone edit ─────────────────────────────────────────────────

// Helper: navigate Home → ZoneSelect → ZoneAction → ZoneEdit for zone 0
static void enterEdit() {
    menu.handleEvent(BtnEvent::Select);  // → ZoneSelect
    menu.handleEvent(BtnEvent::Select);  // → ZoneAction
    menu.handleEvent(BtnEvent::Select);  // → ZoneEdit  (action 0 = Edit Params)
}

void test_select_zone_enters_zone_action() {
    menu.handleEvent(BtnEvent::Select);  // → ZoneSelect
    menu.handleEvent(BtnEvent::Select);  // → ZoneAction
    TEST_ASSERT_EQUAL(MenuState::ZoneAction, menu.state());
}

void test_zone_action_edit_enters_zone_edit() {
    enterEdit();
    TEST_ASSERT_EQUAL(MenuState::ZoneEdit,   menu.state());
    TEST_ASSERT_EQUAL(EditField::Setpoint,   menu.editField());
}

void test_back_from_zone_edit_returns_zone_action() {
    enterEdit();
    menu.handleEvent(BtnEvent::Back);
    TEST_ASSERT_EQUAL(MenuState::ZoneAction, menu.state());
}

void test_back_from_zone_edit_discards_changes() {
    float original = zm.zone(0).pid.setpoint();
    enterEdit();
    menu.handleEvent(BtnEvent::Up);      // bump setpoint
    menu.handleEvent(BtnEvent::Back);    // discard
    TEST_ASSERT_EQUAL_FLOAT(original, zm.zone(0).pid.setpoint());
}

void test_up_increases_setpoint_in_edit() {
    enterEdit();
    float before = menu.editSp();
    menu.handleEvent(BtnEvent::Up);
    TEST_ASSERT_TRUE(menu.editSp() > before);  // float compare — avoid integer truncation
}

void test_down_decreases_setpoint_in_edit() {
    enterEdit();
    float before = menu.editSp();
    menu.handleEvent(BtnEvent::Down);
    TEST_ASSERT_LESS_THAN(before, menu.editSp());
}

void test_select_advances_edit_field_through_temps_group() {
    // enterEdit() opens the Temps group: Setpoint → AlarmLow → AlarmHigh
    enterEdit();
    TEST_ASSERT_EQUAL(EditField::Setpoint,  menu.editField());
    menu.handleEvent(BtnEvent::Select);
    TEST_ASSERT_EQUAL(EditField::AlarmLow,  menu.editField());
    menu.handleEvent(BtnEvent::Select);
    TEST_ASSERT_EQUAL(EditField::AlarmHigh, menu.editField());
}

void test_select_on_last_field_commits_and_returns_zone_action() {
    enterEdit();
    menu.handleEvent(BtnEvent::Up);      // Setpoint +0.5
    menu.handleEvent(BtnEvent::Select);  // → AlarmLow
    menu.handleEvent(BtnEvent::Select);  // → AlarmHigh
    menu.handleEvent(BtnEvent::Select);  // commit → ZoneAction

    TEST_ASSERT_EQUAL(MenuState::ZoneAction, menu.state());
    TEST_ASSERT_EQUAL_FLOAT(DEFAULT_SETPOINT + 0.5f, zm.zone(0).pid.setpoint());
}

void test_zone_action_has_three_options() {
    menu.handleEvent(BtnEvent::Select);  // → ZoneSelect
    menu.handleEvent(BtnEvent::Select);  // → ZoneAction (choice 0 = Edit Temps)
    menu.handleEvent(BtnEvent::Down);    // choice 1 = Edit PID
    menu.handleEvent(BtnEvent::Down);    // choice 2 = Start Autotune
    menu.handleEvent(BtnEvent::Down);    // wraps back to choice 0
    TEST_ASSERT_EQUAL(MenuState::ZoneAction, menu.state());
}

void test_zone_action_autotune_enters_autotune_state() {
    menu.handleEvent(BtnEvent::Select);  // → ZoneSelect
    menu.handleEvent(BtnEvent::Select);  // → ZoneAction
    menu.handleEvent(BtnEvent::Down);    // choice 1 (Edit PID)
    menu.handleEvent(BtnEvent::Down);    // choice 2 (Start Autotune)
    menu.handleEvent(BtnEvent::Select);  // → ZoneAutotune
    TEST_ASSERT_EQUAL(MenuState::ZoneAutotune, menu.state());
    TEST_ASSERT_EQUAL(AutotuneState::Running,  menu.autotuneState());
}

void test_back_cancels_autotune_and_returns_zone_action() {
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Select);
    menu.handleEvent(BtnEvent::Down);
    menu.handleEvent(BtnEvent::Down);
    menu.handleEvent(BtnEvent::Select);  // start autotune
    menu.handleEvent(BtnEvent::Back);    // cancel
    TEST_ASSERT_EQUAL(MenuState::ZoneAction, menu.state());
    TEST_ASSERT_EQUAL(AutotuneState::Idle,   menu.autotuneState());
}

// ─────────────────────────────────────────────────────────────

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_initial_state_is_home_lamps);
    RUN_TEST(test_down_cycles_home_lamps_to_mats);
    RUN_TEST(test_down_cycles_home_mats_to_info);
    RUN_TEST(test_home_screen_wraps_around);
    RUN_TEST(test_up_cycles_home_lamps_to_info);
    RUN_TEST(test_select_from_home_enters_zone_select);
    RUN_TEST(test_back_from_zone_select_returns_home);
    RUN_TEST(test_zone_select_down_increments_zone);
    RUN_TEST(test_zone_select_up_from_zone0_wraps_to_tune_all);
    RUN_TEST(test_zone_select_down_from_tune_all_wraps_to_zone0);
    RUN_TEST(test_zone_select_down_stops_at_tune_all);
    RUN_TEST(test_select_tune_all_enters_tune_all_state);
    RUN_TEST(test_back_cancels_tune_all_returns_zone_select);
    RUN_TEST(test_select_zone_enters_zone_action);
    RUN_TEST(test_zone_action_edit_enters_zone_edit);
    RUN_TEST(test_back_from_zone_edit_returns_zone_action);
    RUN_TEST(test_back_from_zone_edit_discards_changes);
    RUN_TEST(test_up_increases_setpoint_in_edit);
    RUN_TEST(test_down_decreases_setpoint_in_edit);
    RUN_TEST(test_select_advances_edit_field_through_temps_group);
    RUN_TEST(test_select_on_last_field_commits_and_returns_zone_action);
    RUN_TEST(test_zone_action_has_three_options);
    RUN_TEST(test_zone_action_autotune_enters_autotune_state);
    RUN_TEST(test_back_cancels_autotune_and_returns_zone_action);

    return UNITY_END();
}
