#pragma once
#include <Arduino.h>

// ── 1-Wire bus ────────────────────────────────────────────────
#define PIN_ONE_WIRE        2

// ── DHT22 sensors ────────────────────────────────────────────
#define PIN_DHT_LEFT        3
#define PIN_DHT_RIGHT       4

// ── Buttons (active LOW via INPUT_PULLUP) ─────────────────────
#define PIN_BTN_UP          5
#define PIN_BTN_DOWN        6
#define PIN_BTN_SELECT      7
#define PIN_BTN_BACK        8

// ── Relay pins ────────────────────────────────────────────────
// Zones 0-3: lamps (above), Zones 4-7: mats (below)
// Set RELAY_ACTIVE_HIGH false if your relay board is active-LOW
#define RELAY_ACTIVE_HIGH   false
constexpr uint8_t RELAY_PINS[8] = { 22, 23, 24, 25, 26, 27, 28, 29 };

// ── Alarm output ──────────────────────────────────────────────
// Driven HIGH (or LOW when false) whenever any zone has an active alarm.
#define PIN_ALARM           30
#define ALARM_ACTIVE_HIGH   true

// ── Zone labels ───────────────────────────────────────────────
constexpr const char* ZONE_LABELS[8] = {
    "L1", "L2", "L3", "L4",
    "M1", "M2", "M3", "M4"
};
constexpr const char* DHT_LABELS[2] = { "Left ", "Right" };

// ── I2C LCD ───────────────────────────────────────────────────
#define LCD_I2C_ADDR        0x27
#define LCD_COLS            20
#define LCD_ROWS            4

// ── DS18B20 ───────────────────────────────────────────────────
#define DS18B20_COUNT       8
#define DS18B20_RESOLUTION  12          // bits — 750 ms conversion time
#define DS18B20_CONV_MS     750UL
#define DS18B20_POLL_MS     2000UL      // how often to kick off a new conversion
#define SENSOR_AVG_SAMPLES  4           // readings to average before feeding PID (1 = no averaging)

// Sensor addresses — one row per zone, in order: L1 L2 L3 L4 M1 M2 M3 M4
// Leave a row all-zeros if that sensor is not yet identified.
// Flash the firmware, open Serial at 115200 and copy the printed addresses here.
constexpr uint8_t ZONE_ADDRS[DS18B20_COUNT][8] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // L1
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // L2
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // L3
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // L4
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // M1
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // M2
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // M3
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // M4
};

inline bool addrConfigured(const uint8_t addr[8]) {
    for (uint8_t i = 0; i < 8; i++) if (addr[i]) return true;
    return false;
}

// ── DHT22 ────────────────────────────────────────────────────
// Set to 0 to disable DHT22 sensors entirely.
// The INFO home screen is removed from navigation when disabled.
#define ENABLE_DHT22        1
#define DHT_COUNT           2
#define DHT_POLL_MS         2000UL

// ── PID / control ────────────────────────────────────────────
#define PID_WINDOW_MS       30000UL     // time-proportional relay window
#define MIN_RELAY_MS        1000UL      // minimum time relay stays in any state (on or off)
#define ALARM_BLINK_MS      500UL       // alarm pin half-period (500 ms on, 500 ms off = 1 Hz)
#define AUTOTUNE_CYCLES     5           // oscillation cycles to average for autotune
#define AUTOTUNE_NOISEBAND  0.5f        // ±°C relay hysteresis during autotune

// ── Default zone settings ────────────────────────────────────
#define DEFAULT_SETPOINT    28.0f
#define DEFAULT_KP          2.0f
#define DEFAULT_KI          0.5f
#define DEFAULT_KD          0.1f
// Alarm defaults — set outside realistic reptile range so they don't fire
// until the user configures them.  Units are °C (converted for display).
#define DEFAULT_ALARM_LOW   10.0f
#define DEFAULT_ALARM_HIGH  45.0f

// ── EEPROM ────────────────────────────────────────────────────
// Bump this value whenever ZoneConfig layout changes to force re-initialisation.
#define EEPROM_MAGIC        0xAC
#define EEPROM_ADDR_START   0

// ── Temperature units ─────────────────────────────────────────
// 0 = Celsius, 1 = Fahrenheit
// All internal values (PID, EEPROM) remain in °C — conversion is display-only.
#define TEMP_UNIT_F         0

inline float toDisplay(float celsius) {
    return TEMP_UNIT_F ? celsius * 9.0f / 5.0f + 32.0f : celsius;
}
inline float fromDisplay(float display) {
    return TEMP_UNIT_F ? (display - 32.0f) * 5.0f / 9.0f : display;
}
inline const char* unitStr() { return TEMP_UNIT_F ? "F" : "C"; }

// ── UI timing ────────────────────────────────────────────────
#define DISPLAY_REFRESH_MS  500UL
#define HOME_CYCLE_MS       1000UL  // auto-cycle between LAMPS and MATS on home screen
#define BTN_DEBOUNCE_MS     20
#define BTN_REPEAT_DELAY_MS 500
#define BTN_REPEAT_MS       150
