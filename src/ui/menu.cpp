#include "menu.h"

void Menu::begin(ZoneManager* zm, DHT22Manager* dht,
                 Display* disp, SettingsManager* settings) {
    _zm       = zm;
    _dht      = dht;
    _disp     = disp;
    _settings = settings;
    _buttons.begin();

    _state          = MenuState::Home;
    _homeScreen     = HomeScreen::Lamps;
    _selectedZone   = 0;
    _actionChoice   = 0;
    _editField      = EditField::Setpoint;
    _editFirstField = EditField::Setpoint;
    _editLastField  = EditField::AlarmHigh;
    _editSp = _editAlarmLow = _editAlarmHigh = _editKp = _editKi = _editKd = 0.0f;
    _lastRefreshMs  = 0;
    _autoCycle      = true;
    _autoCycleMs    = 0;
    _dirty          = true;
}

// ── helpers ───────────────────────────────────────────────────────────────────

uint8_t Menu::homeScreenCount() const {
    uint8_t n = ENABLE_DHT22 ? 3 : 2;   // Lamps + Mats + optional Info
    if (hasActiveAlarms()) n++;           // + Alarm when any zone is in alarm
    return n;
}

bool Menu::hasActiveAlarms() const {
    return _zm && _zm->hasActiveAlarms();
}

// ── public tick ──────────────────────────────────────────────────────────────

void Menu::tick() {
    BtnEvent evt = _buttons.poll();

    if (_state == MenuState::Home && evt != BtnEvent::None) {
        _autoCycle = false;
    }

    handleEvent(evt);

    uint32_t now = millis();

    // Snap away from Alarm screen if all alarms have since cleared
    if (_state == MenuState::Home && _homeScreen == HomeScreen::Alarm
            && !hasActiveAlarms()) {
        _homeScreen = HomeScreen::Lamps;
        _dirty      = true;
    }

    // Auto-cycle through all active home screens
    if (_state == MenuState::Home && _autoCycle
            && (now - _autoCycleMs >= HOME_CYCLE_MS)) {
        _autoCycleMs = now;
        _homeScreen  = static_cast<HomeScreen>(
            (static_cast<uint8_t>(_homeScreen) + 1) % homeScreenCount());
        _dirty = true;
    }

    if (_dirty || (now - _lastRefreshMs >= DISPLAY_REFRESH_MS)) {
        redraw();
        _lastRefreshMs = now;
    }
}

void Menu::handleEvent(BtnEvent evt) {
    switch (_state) {
        case MenuState::Home:         handleHome(evt);         break;
        case MenuState::ZoneSelect:   handleZoneSelect(evt);   break;
        case MenuState::ZoneAction:   handleZoneAction(evt);   break;
        case MenuState::ZoneEdit:     handleZoneEdit(evt);     break;
        case MenuState::ZoneAutotune: handleZoneAutotune(evt); break;
        case MenuState::TuneAll:      handleTuneAll(evt);      break;
    }
}

// ── state helpers ────────────────────────────────────────────────────────────

void Menu::enterState(MenuState s) {
    if (s == MenuState::Home) {
        _autoCycle   = true;
        _autoCycleMs = millis();
    }
    _state = s;
    _dirty = true;
}

void Menu::enterZoneEdit(EditField first, EditField last) {
    const Zone& z = _zm->zone(_selectedZone);
    _editSp        = toDisplay(z.pid.setpoint());
    _editAlarmLow  = toDisplay(z.alarmLow);
    _editAlarmHigh = toDisplay(z.alarmHigh);
    _editKp        = z.pid.kp();
    _editKi        = z.pid.ki();
    _editKd        = z.pid.kd();
    _editField      = first;
    _editFirstField = first;
    _editLastField  = last;
    enterState(MenuState::ZoneEdit);
}

void Menu::startTuneAll() {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        _autotune[i].start(i, RELAY_PINS[i], _zm->zone(i).pid.setpoint());
        _zm->setAutotune(i, &_autotune[i]);
    }
}

bool Menu::tuneAllFinished() const {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        if (_autotune[i].state() == AutotuneState::Running) return false;
    }
    return true;
}

void Menu::acceptTuneAllResults() {
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        if (_autotune[i].state() == AutotuneState::Done) {
            const AutotuneResult& r = _autotune[i].result();
            _zm->setTunings(i, r.kp, r.ki, r.kd);
            _zm->zone(i).pid.reset();
        }
        _zm->clearAutotune(i);
    }
    _settings->save(*_zm);
}

// ── redraw ───────────────────────────────────────────────────────────────────

void Menu::redraw() {
    switch (_state) {
        case MenuState::Home:
            switch (_homeScreen) {
                case HomeScreen::Lamps: _disp->showLamps(*_zm); break;
                case HomeScreen::Mats:  _disp->showMats(*_zm);  break;
#if ENABLE_DHT22
                case HomeScreen::Info:  _disp->showInfo(_dht);  break;
#endif
                case HomeScreen::Alarm: _disp->showAlarms(*_zm); break;
                default: break;
            }
            break;

        case MenuState::ZoneSelect:
            _disp->showZoneSelect(_selectedZone);
            break;

        case MenuState::ZoneAction:
            _disp->showZoneAction(_selectedZone, _actionChoice);
            break;

        case MenuState::ZoneEdit:
            if (_editFirstField == EditField::Setpoint) {
                _disp->showZoneEditTemps(_selectedZone, _editField,
                                         _editSp, _editAlarmLow, _editAlarmHigh);
            } else {
                _disp->showZoneEditPID(_selectedZone, _editField,
                                       _editKp, _editKi, _editKd);
            }
            break;

        case MenuState::ZoneAutotune:
            switch (_autotune[_selectedZone].state()) {
                case AutotuneState::Running:
                    _disp->showAutotuneRunning(
                        _selectedZone,
                        _zm->zone(_selectedZone).currentTemp,
                        _zm->zone(_selectedZone).pid.setpoint(),
                        _autotune[_selectedZone].cyclesDone(),
                        _autotune[_selectedZone].elapsedMs());
                    break;
                case AutotuneState::Done:
                    _disp->showAutotuneDone(_selectedZone,
                                            _autotune[_selectedZone].result());
                    break;
                default:
                    _disp->showAutotuneFailed(_selectedZone);
                    break;
            }
            break;

        case MenuState::TuneAll:
            _disp->showTuneAll(_autotune, tuneAllFinished());
            break;
    }
    _dirty = false;
}

// ── event handlers ───────────────────────────────────────────────────────────

void Menu::handleHome(BtnEvent evt) {
    uint8_t n = homeScreenCount();
    switch (evt) {
        case BtnEvent::Up:
            _homeScreen = static_cast<HomeScreen>(
                (static_cast<uint8_t>(_homeScreen) + n - 1) % n);
            _dirty = true;
            break;
        case BtnEvent::Down:
            _homeScreen = static_cast<HomeScreen>(
                (static_cast<uint8_t>(_homeScreen) + 1) % n);
            _dirty = true;
            break;
        case BtnEvent::Select:
            _selectedZone = 0;
            enterState(MenuState::ZoneSelect);
            break;
        default: break;
    }
}

void Menu::handleZoneSelect(BtnEvent evt) {
    switch (evt) {
        case BtnEvent::Up:
            _selectedZone = (_selectedZone == 0) ? ZONE_COUNT : _selectedZone - 1;
            _dirty = true;
            break;
        case BtnEvent::Down:
            _selectedZone = (_selectedZone == ZONE_COUNT) ? 0 : _selectedZone + 1;
            _dirty = true;
            break;
        case BtnEvent::Select:
            if (_selectedZone == ZONE_COUNT) {
                startTuneAll();
                enterState(MenuState::TuneAll);
            } else {
                _actionChoice = 0;
                enterState(MenuState::ZoneAction);
            }
            break;
        case BtnEvent::Back:
            enterState(MenuState::Home);
            break;
        default: break;
    }
}

void Menu::handleZoneAction(BtnEvent evt) {
    switch (evt) {
        case BtnEvent::Up:
            _actionChoice = (_actionChoice + 2) % 3;   // backward wrap 0→2→1→0
            _dirty = true;
            break;
        case BtnEvent::Down:
            _actionChoice = (_actionChoice + 1) % 3;
            _dirty = true;
            break;
        case BtnEvent::Select:
            switch (_actionChoice) {
                case 0: enterZoneEdit(EditField::Setpoint, EditField::AlarmHigh); break;
                case 1: enterZoneEdit(EditField::Kp,       EditField::Kd);        break;
                case 2:
                    _autotune[_selectedZone].start(
                        _selectedZone,
                        RELAY_PINS[_selectedZone],
                        _zm->zone(_selectedZone).pid.setpoint());
                    _zm->setAutotune(_selectedZone, &_autotune[_selectedZone]);
                    enterState(MenuState::ZoneAutotune);
                    break;
            }
            break;
        case BtnEvent::Back:
            enterState(MenuState::ZoneSelect);
            break;
        default: break;
    }
}

void Menu::handleZoneEdit(BtnEvent evt) {
    float delta = 0.0f;

    switch (evt) {
        case BtnEvent::Up:   delta = +1.0f; break;
        case BtnEvent::Down: delta = -1.0f; break;

        case BtnEvent::Select: {
            uint8_t next = static_cast<uint8_t>(_editField) + 1;
            if (next <= static_cast<uint8_t>(_editLastField)) {
                _editField = static_cast<EditField>(next);
                _dirty = true;
            } else {
                // Commit the active group
                if (_editFirstField == EditField::Setpoint) {
                    _zm->setSetpoint(_selectedZone, fromDisplay(_editSp));
                    _zm->setAlarmLow(_selectedZone,  fromDisplay(_editAlarmLow));
                    _zm->setAlarmHigh(_selectedZone, fromDisplay(_editAlarmHigh));
                } else {
                    _zm->setTunings(_selectedZone, _editKp, _editKi, _editKd);
                    _zm->zone(_selectedZone).pid.reset();
                }
                _settings->save(*_zm);
                enterState(MenuState::ZoneAction);
            }
            return;
        }

        case BtnEvent::Back:
            enterState(MenuState::ZoneAction);
            return;

        default: return;
    }

    // Apply delta to active field
    switch (_editField) {
        case EditField::Setpoint:  _editSp       = max(0.0f, _editSp       + delta * STEP_SP);    break;
        case EditField::AlarmLow:  _editAlarmLow = max(0.0f, _editAlarmLow + delta * STEP_ALARM); break;
        case EditField::AlarmHigh: _editAlarmHigh= max(0.0f, _editAlarmHigh+ delta * STEP_ALARM); break;
        case EditField::Kp:        _editKp       = max(0.0f, _editKp       + delta * STEP_K);     break;
        case EditField::Ki:        _editKi       = max(0.0f, _editKi       + delta * STEP_K);     break;
        case EditField::Kd:        _editKd       = max(0.0f, _editKd       + delta * STEP_K);     break;
        default: break;
    }
    _dirty = true;
}

void Menu::handleZoneAutotune(BtnEvent evt) {
    AutotuneState aState = _autotune[_selectedZone].state();

    if (aState == AutotuneState::Running) {
        if (evt == BtnEvent::Back) {
            _autotune[_selectedZone].cancel();
            _zm->clearAutotune(_selectedZone);
            enterState(MenuState::ZoneAction);
        }
        return;
    }

    if (evt == BtnEvent::Select && aState == AutotuneState::Done) {
        const AutotuneResult& r = _autotune[_selectedZone].result();
        _zm->setTunings(_selectedZone, r.kp, r.ki, r.kd);
        _zm->zone(_selectedZone).pid.reset();
        _settings->save(*_zm);
        _zm->clearAutotune(_selectedZone);
        enterState(MenuState::ZoneAction);
    } else if (evt == BtnEvent::Back) {
        _zm->clearAutotune(_selectedZone);
        enterState(MenuState::ZoneAction);
    }
}

void Menu::handleTuneAll(BtnEvent evt) {
    if (!tuneAllFinished()) {
        if (evt == BtnEvent::Back) {
            for (uint8_t i = 0; i < ZONE_COUNT; i++) {
                _autotune[i].cancel();
                _zm->clearAutotune(i);
            }
            enterState(MenuState::ZoneSelect);
        }
        _dirty = true;
        return;
    }

    if (evt == BtnEvent::Select) {
        acceptTuneAllResults();
        enterState(MenuState::ZoneSelect);
    } else if (evt == BtnEvent::Back) {
        _zm->clearAllAutotunes();
        enterState(MenuState::ZoneSelect);
    }
}
