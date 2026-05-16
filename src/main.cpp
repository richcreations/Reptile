#include <Arduino.h>
#include <avr/wdt.h>
#include "config.h"
#include "sensors/ds18b20.h"
#include "sensors/dht22.h"
#include "control/zone_manager.h"
#include "storage/settings.h"
#include "ui/display.h"
#include "ui/menu.h"

// ── module instances ──────────────────────────────────────────────────────────
static DS18B20Manager  ds18b20;
static ZoneManager     zones;
static SettingsManager settings;
static Display         display;
static Menu            menu;

#if ENABLE_DHT22
static DHT22Manager    dht22;
#endif

// ── DS18B20 conversion state machine ─────────────────────────────────────────
enum class TempState : uint8_t { Idle, Converting };
static TempState tempState    = TempState::Idle;
static uint32_t  tempTimerMs  = 0;

// ── setup ─────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);

    ds18b20.begin();
    zones.begin();
    settings.load(zones);

    display.begin();

#if ENABLE_DHT22
    dht22.begin();
    menu.begin(&zones, &dht22, &display, &settings);
#else
    menu.begin(&zones, nullptr, &display, &settings);
#endif

    ds18b20.printAddresses();

    wdt_enable(WDTO_8S);   // reset MCU if loop stalls for > 8 s (e.g. I2C lockup)
}

// ── loop ─────────────────────────────────────────────────────────────────────
void loop() {
    wdt_reset();
    uint32_t now = millis();

    // ── DS18B20 non-blocking conversion cycle ────────────────────────────────
    if (tempState == TempState::Idle) {
        if (now - tempTimerMs >= DS18B20_POLL_MS) {
            ds18b20.requestConversion();
            tempState   = TempState::Converting;
            tempTimerMs = now;
        }
    } else {
        if (ds18b20.conversionReady()) {
            ds18b20.readAll();
            tempState   = TempState::Idle;
            tempTimerMs = now;

            float temps[ZONE_COUNT];
            for (uint8_t i = 0; i < ZONE_COUNT; i++) temps[i] = ds18b20.temp(i);
            zones.updateTemps(temps);
        }
    }

    // ── DHT22 ────────────────────────────────────────────────────────────────
#if ENABLE_DHT22
    dht22.tick();
#endif

    // ── Relay drive ──────────────────────────────────────────────────────────
    zones.tick();

    // ── UI ───────────────────────────────────────────────────────────────────
    menu.tick();
}
