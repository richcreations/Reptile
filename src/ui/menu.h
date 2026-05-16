#pragma once
#include <Arduino.h>
#include "buttons.h"
#include "display.h"
#include "../control/zone_manager.h"
#include "../control/autotune.h"
#include "../sensors/dht22.h"
#include "../storage/settings.h"

enum class MenuState : uint8_t {
    Home,
    ZoneSelect,    // _selectedZone: 0-7 = zone, ZONE_COUNT = Tune All entry
    ZoneAction,    // Edit Temps / Edit PID / Start Autotune
    ZoneEdit,      // _editFirstField–_editLastField determine which group
    ZoneAutotune,  // single-zone relay feedback test
    TuneAll        // all 8 zones simultaneously
};

class Menu {
public:
    void begin(ZoneManager* zm, DHT22Manager* dht,
               Display* disp, SettingsManager* settings);

    void tick();
    void handleEvent(BtnEvent evt);

    // State accessors for testing
    MenuState     state()          const { return _state; }
    HomeScreen    homeScreen()     const { return _homeScreen; }
    uint8_t       selectedZone()   const { return _selectedZone; }
    EditField     editField()      const { return _editField; }
    float         editSp()         const { return _editSp; }
    AutotuneState autotuneState()  const { return _autotune[_selectedZone].state(); }

private:
    void handleHome(BtnEvent evt);
    void handleZoneSelect(BtnEvent evt);
    void handleZoneAction(BtnEvent evt);
    void handleZoneEdit(BtnEvent evt);
    void handleZoneAutotune(BtnEvent evt);
    void handleTuneAll(BtnEvent evt);

    void redraw();
    void enterState(MenuState s);
    // first/last define which field group is being edited
    void enterZoneEdit(EditField first, EditField last);
    void startTuneAll();
    void acceptTuneAllResults();
    bool tuneAllFinished() const;

    // Number of home screens currently in rotation (excludes Alarm when none active)
    uint8_t homeScreenCount() const;
    bool    hasActiveAlarms()  const;

    ZoneManager*     _zm       = nullptr;
    DHT22Manager*    _dht      = nullptr;
    Display*         _disp     = nullptr;
    SettingsManager* _settings = nullptr;

    MenuState  _state        = MenuState::Home;
    HomeScreen _homeScreen   = HomeScreen::Lamps;

    uint8_t    _selectedZone    = 0;
    uint8_t    _actionChoice    = 0;
    EditField  _editField       = EditField::Setpoint;
    EditField  _editFirstField  = EditField::Setpoint;
    EditField  _editLastField   = EditField::AlarmHigh;

    float _editSp       = 0.0f;
    float _editAlarmLow = 0.0f;
    float _editAlarmHigh= 0.0f;
    float _editKp       = 0.0f;
    float _editKi       = 0.0f;
    float _editKd       = 0.0f;

    AutotuneRunner _autotune[ZONE_COUNT];

    Buttons  _buttons;
    bool     _dirty         = true;
    uint32_t _lastRefreshMs = 0;

    bool     _autoCycle   = true;
    uint32_t _autoCycleMs = 0;

    static constexpr float STEP_SP = TEMP_UNIT_F ? 1.0f : 0.5f;
    static constexpr float STEP_K  = 0.05f;
    static constexpr float STEP_ALARM = TEMP_UNIT_F ? 1.0f : 0.5f;
};
