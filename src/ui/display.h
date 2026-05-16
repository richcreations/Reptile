#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "../config.h"
#include "../control/zone_manager.h"
#include "../control/autotune.h"
#include "../sensors/dht22.h"

enum class HomeScreen : uint8_t { Lamps, Mats, Info, Alarm, COUNT };

// EditField is split into two groups for the zone edit menu:
//   Temps group: Setpoint, AlarmLow, AlarmHigh
//   PID   group: Kp, Ki, Kd
enum class EditField : uint8_t { Setpoint, AlarmLow, AlarmHigh, Kp, Ki, Kd, COUNT };

class Display {
public:
    void begin();

    // Home screens
    void showLamps(const ZoneManager& zm);
    void showMats(const ZoneManager& zm);
    void showInfo(const DHT22Manager* dht);
    void showAlarms(const ZoneManager& zm);

    // Zone select / action
    void showZoneSelect(uint8_t selectedItem);
    void showZoneAction(uint8_t zoneIdx, uint8_t selectedAction);

    // Zone edit — two separate screens for the two field groups
    void showZoneEditTemps(uint8_t zoneIdx, EditField activeField,
                           float sp, float alarmLow, float alarmHigh);
    void showZoneEditPID(uint8_t zoneIdx, EditField activeField,
                         float kp, float ki, float kd);

    // Autotune screens
    void showAutotuneRunning(uint8_t zoneIdx, float currentTemp, float setpoint,
                             uint8_t cyclesDone, uint32_t elapsedMs);
    void showAutotuneDone(uint8_t zoneIdx, const AutotuneResult& r);
    void showAutotuneFailed(uint8_t zoneIdx);

    // Tune-all status grid
    void showTuneAll(const AutotuneRunner runners[ZONE_COUNT], bool finished);

private:
    LiquidCrystal_I2C _lcd{ LCD_I2C_ADDR, LCD_COLS, LCD_ROWS };

    void printTemp(float t);
    void printZoneRow(uint8_t row, uint8_t zoneIdx, const Zone& z);
};
