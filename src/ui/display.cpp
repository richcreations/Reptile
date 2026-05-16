#include "display.h"

// ── helpers ──────────────────────────────────────────────────────────────────

void Display::begin() {
    _lcd.init();
    _lcd.backlight();
    _lcd.clear();
}

void Display::printTemp(float t) {
    // Always exactly 5 chars: " 26.5" or " --.-"
    if (t <= -100.0f) {
        _lcd.print(F(" --.-"));
    } else {
        char buf[6];
        dtostrf(toDisplay(t), 5, 1, buf);
        _lcd.print(buf);
    }
}

void Display::printZoneRow(uint8_t row, uint8_t zoneIdx, const Zone& z) {
    // Exactly 20 chars: "L1: 26.5  SP:28.0 H "
    //                    01234567890123456789
    char sp[5];
    dtostrf(toDisplay(z.pid.setpoint()), 4, 1, sp);

    _lcd.setCursor(0, row);
    _lcd.print(ZONE_LABELS[zoneIdx]);    // 2  (2)
    _lcd.print(':');                     // 1  (3)
    printTemp(z.currentTemp);           // 5  (8)  includes leading space
    _lcd.print(F("  SP:"));             // 5  (13)
    _lcd.print(sp);                     // 4  (17)
    _lcd.print(' ');                    // 1  (18)
    _lcd.print(z.relayOn ? 'H' : ' ');  // 1  (19)
    _lcd.print(' ');                    // 1  (20)
}

// ── home screens ─────────────────────────────────────────────────────────────

void Display::showLamps(const ZoneManager& zm) {
    for (uint8_t i = 0; i < 4; i++) printZoneRow(i, i, zm.zone(i));
}

void Display::showMats(const ZoneManager& zm) {
    for (uint8_t i = 0; i < 4; i++) printZoneRow(i, i + 4, zm.zone(i + 4));
}

void Display::showInfo(const DHT22Manager* dht) {
    for (uint8_t i = 0; i < 2; i++) {
        const DHTReading& r = dht->reading(i);
        _lcd.setCursor(0, i);

        char tBuf[5], hBuf[5];
        if (r.valid) {
            dtostrf(toDisplay(r.temp), 4, 1, tBuf);
            dtostrf(r.humidity,        4, 1, hBuf);
        } else {
            strcpy(tBuf, "--.-");
            strcpy(hBuf, "--.-");
        }

        // "%-6s" (6) + temp(4) + unit(1) + "  " (2) + hum(4) + "%" (1) + "  " (2) = 20
        char row[21];
        snprintf(row, sizeof(row), "%-6s%s%s  %s%%  ",
                 DHT_LABELS[i], tBuf, unitStr(), hBuf);
        _lcd.print(row);
    }

    _lcd.setCursor(0, 2); _lcd.print(F("                    "));
    _lcd.setCursor(0, 3); _lcd.print(F("                    "));
}

// ── menu screens ─────────────────────────────────────────────────────────────

void Display::showZoneSelect(uint8_t selectedItem) {
    // Row 0  — "Tune All" entry
    // Rows 1-3 — 3 zones scrolled around current selection
    _lcd.setCursor(0, 0);
    _lcd.print(selectedItem == ZONE_COUNT ? '>' : ' '); // 1
    _lcd.print(F(" Tune All Zones    ")); // 19  →  total 20

    uint8_t sel   = (selectedItem < ZONE_COUNT) ? selectedItem : 0;
    uint8_t start = (sel > 0) ? sel - 1 : 0;
    if (start + 3 > ZONE_COUNT) start = ZONE_COUNT - 3;

    for (uint8_t row = 1; row <= 3; row++) {
        uint8_t zi = start + (row - 1);
        _lcd.setCursor(0, row);
        _lcd.print(zi == sel && selectedItem != ZONE_COUNT ? '>' : ' '); // 1
        _lcd.print(' ');                // 1  (2)
        _lcd.print(ZONE_LABELS[zi]);    // 2  (4)
        _lcd.print(F("                ")); // 16  →  total 20
    }
}

void Display::showZoneAction(uint8_t zoneIdx, uint8_t selectedAction) {
    // Row 0: "L1: Select Action   "  (label 2 + rest 18 = 20)
    _lcd.setCursor(0, 0);
    _lcd.print(ZONE_LABELS[zoneIdx]);       // 2
    _lcd.print(F(": Select Action   ")); // 18  →  total 20

    // Rows 1-2: cursor(1) + item(19) = 20
    // Three action rows (cursor on selected), no BACK hint needed
    _lcd.setCursor(0, 1);
    _lcd.print(selectedAction == 0 ? '>' : ' ');
    _lcd.print(F(" Edit Temps        ")); // 19  →  total 20

    _lcd.setCursor(0, 2);
    _lcd.print(selectedAction == 1 ? '>' : ' ');
    _lcd.print(F(" Edit PID          ")); // 19  →  total 20

    _lcd.setCursor(0, 3);
    _lcd.print(selectedAction == 2 ? '>' : ' ');
    _lcd.print(F(" Start Autotune    ")); // 19  →  total 20
}

void Display::showZoneEditTemps(uint8_t zoneIdx, EditField activeField,
                                float sp, float alarmLow, float alarmHigh) {
    // Row 0: "Edit Temps: L1      "  (12+2+6=20)
    // Rows 1-3: one field per row with cursor
    char buf[6];

    _lcd.setCursor(0, 0);
    _lcd.print(F("Edit Temps: "));        // 12
    _lcd.print(ZONE_LABELS[zoneIdx]);     // 2  (14)
    _lcd.print(F("      "));              // 6  →  total 20

    // Row 1: cursor(1)+" Setpoint: "(11)+sp(5)+unit(1)+"  "(2) = 20
    _lcd.setCursor(0, 1);
    _lcd.print(activeField == EditField::Setpoint ? '>' : ' ');
    dtostrf(sp, 5, 1, buf);
    _lcd.print(F(" Setpoint: "));
    _lcd.print(buf);
    _lcd.print(unitStr());
    _lcd.print(F("  "));

    // Row 2: cursor(1)+" Alarm Lo: "(11)+lo(5)+unit(1)+"  "(2) = 20
    _lcd.setCursor(0, 2);
    _lcd.print(activeField == EditField::AlarmLow ? '>' : ' ');
    dtostrf(alarmLow, 5, 1, buf);
    _lcd.print(F(" Alarm Lo: "));
    _lcd.print(buf);
    _lcd.print(unitStr());
    _lcd.print(F("  "));

    // Row 3: cursor(1)+" Alarm Hi: "(11)+hi(5)+unit(1)+"  "(2) = 20
    _lcd.setCursor(0, 3);
    _lcd.print(activeField == EditField::AlarmHigh ? '>' : ' ');
    dtostrf(alarmHigh, 5, 1, buf);
    _lcd.print(F(" Alarm Hi: "));
    _lcd.print(buf);
    _lcd.print(unitStr());
    _lcd.print(F("  "));
}

void Display::showZoneEditPID(uint8_t zoneIdx, EditField activeField,
                              float kp, float ki, float kd) {
    // Row 0: "Edit PID: L1        "  (10+2+8=20)
    // Rows 1-3: Kp, Ki, Kd
    char buf[6];

    _lcd.setCursor(0, 0);
    _lcd.print(F("Edit PID: "));          // 10
    _lcd.print(ZONE_LABELS[zoneIdx]);     // 2  (12)
    _lcd.print(F("        "));            // 8  →  total 20

    // Row 1: cursor(1)+" Kp: "(5)+kp(5)+"         "(9) = 20
    _lcd.setCursor(0, 1);
    _lcd.print(activeField == EditField::Kp ? '>' : ' ');
    dtostrf(kp, 5, 2, buf);
    _lcd.print(F(" Kp: "));
    _lcd.print(buf);
    _lcd.print(F("         "));

    // Row 2: cursor(1)+" Ki: "(5)+ki(5)+"         "(9) = 20
    _lcd.setCursor(0, 2);
    _lcd.print(activeField == EditField::Ki ? '>' : ' ');
    dtostrf(ki, 5, 2, buf);
    _lcd.print(F(" Ki: "));
    _lcd.print(buf);
    _lcd.print(F("         "));

    // Row 3: cursor(1)+" Kd: "(5)+kd(5)+" SEL:save "(9) = 20
    _lcd.setCursor(0, 3);
    _lcd.print(activeField == EditField::Kd ? '>' : ' ');
    dtostrf(kd, 5, 2, buf);
    _lcd.print(F(" Kd: "));
    _lcd.print(buf);
    _lcd.print(F(" SEL:save "));
}

// ── alarm screen ─────────────────────────────────────────────────────────────

void Display::showAlarms(const ZoneManager& zm) {
    // Row 0: "ALARMS:X  boot:XXXXX" (active count + total since boot)
    // Rows 1-3: up to 3 currently alarming zones, one per row
    // Each zone row: "L2:  22.1  LO< 25.0 " (label+temp+type+threshold = 20)

    uint8_t active = 0;
    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        const Zone& z = zm.zone(i);
        if (z.alarmLowActive || z.alarmHighActive || z.sensorFail) active++;
    }

    // Row 0 header
    char hdr[21];
    snprintf(hdr, sizeof(hdr), "ALARMS:%-2u  boot:%5lu",
             (unsigned)active, (unsigned long)zm.totalAlarmCount());
    _lcd.setCursor(0, 0);
    _lcd.print(hdr);

    // Rows 1-3: first three alarming/failed zones
    uint8_t row = 1;
    char tBuf[6], thBuf[6];
    for (uint8_t i = 0; i < ZONE_COUNT && row <= 3; i++) {
        const Zone& z = zm.zone(i);
        bool lo  = z.alarmLowActive;
        bool hi  = z.alarmHighActive;
        bool fail = z.sensorFail;
        if (!lo && !hi && !fail) continue;

        _lcd.setCursor(0, row);
        _lcd.print(ZONE_LABELS[i]);               // 2

        if (fail) {
            // "L1: SENSOR FAIL     " = 2+18=20
            _lcd.print(F(": SENSOR FAIL       ")); // 18  →  total 20
        } else {
            float threshold = lo ? z.alarmLow : z.alarmHigh;
            dtostrf(toDisplay(z.currentTemp), 5, 1, tBuf);
            dtostrf(toDisplay(threshold),     5, 1, thBuf);
            // "L2:  22.1  LO< 25.0 " = 2+2+5+2+2+1+5+1 = 20
            _lcd.print(F(": "));                  // 2  (4)
            _lcd.print(tBuf);                     // 5  (9)
            _lcd.print(F("  "));                  // 2  (11)
            _lcd.print(lo ? F("LO") : F("HI"));  // 2  (13)
            _lcd.print(lo ? '<' : '>');           // 1  (14)
            _lcd.print(thBuf);                    // 5  (19)
            _lcd.print(' ');                      // 1  (20)
        }
        row++;
    }

    // Blank any unused rows
    for (; row <= 3; row++) {
        _lcd.setCursor(0, row);
        _lcd.print(F("                    "));
    }
}

// ── autotune screens ──────────────────────────────────────────────────────────

void Display::showAutotuneRunning(uint8_t zoneIdx, float currentTemp,
                                  float setpoint, uint8_t cyclesDone,
                                  uint32_t elapsedMs) {
    char buf[6];

    // Row 0: "Autotuning: L1      "  (12+2+6=20)
    _lcd.setCursor(0, 0);
    _lcd.print(F("Autotuning: "));        // 12
    _lcd.print(ZONE_LABELS[zoneIdx]);     // 2  (14)
    _lcd.print(F("      "));              // 6  →  total 20

    // Row 1: "Temp:"(5)+temp(5)+"  SP:"(5)+sp(4)+" "(1) = 20
    _lcd.setCursor(0, 1);
    _lcd.print(F("Temp:"));
    printTemp(currentTemp);
    dtostrf(toDisplay(setpoint), 4, 1, buf);
    _lcd.print(F("  SP:"));
    _lcd.print(buf);
    _lcd.print(' ');

    // Row 2: "Cycles: "(8)+digit(1)+" / "(3)+digit(1)+"       "(7) = 20
    _lcd.setCursor(0, 2);
    _lcd.print(F("Cycles: "));             // 8
    _lcd.print(cyclesDone);               // 1  (9)
    _lcd.print(F(" / "));                 // 3  (12)
    _lcd.print(AutotuneRunner::N_CYCLES); // 1  (13)
    _lcd.print(F("       "));             // 7  →  total 20

    // Row 3: "Elapsed:  "(10)+time(6)+"    "(4) = 20
    uint32_t secs = elapsedMs / 1000;
    char timeStr[7];
    snprintf(timeStr, sizeof(timeStr), "%3u:%02u",
             (unsigned)(secs / 60), (unsigned)(secs % 60));
    _lcd.setCursor(0, 3);
    _lcd.print(F("Elapsed:  "));           // 10
    _lcd.print(timeStr);                  // 6  (16)
    _lcd.print(F("    "));                // 4  →  total 20
}

void Display::showAutotuneDone(uint8_t zoneIdx, const AutotuneResult& r) {
    char buf[6];

    // Row 0: "Autotune Done:  "(16)+label(2)+"  "(2) = 20
    _lcd.setCursor(0, 0);
    _lcd.print(F("Autotune Done:  "));    // 16
    _lcd.print(ZONE_LABELS[zoneIdx]);     // 2  (18)
    _lcd.print(F("  "));                  // 2  →  total 20

    // Row 1: "Kp:"(3)+kp(5)+"  Ki:"(5)+ki(5)+"  "(2) = 20
    _lcd.setCursor(0, 1);
    dtostrf(r.kp, 5, 2, buf);
    _lcd.print(F("Kp:"));                 // 3
    _lcd.print(buf);                      // 5  (8)
    dtostrf(r.ki, 5, 2, buf);
    _lcd.print(F("  Ki:"));               // 5  (13)
    _lcd.print(buf);                      // 5  (18)
    _lcd.print(F("  "));                  // 2  →  total 20

    // Row 2: "Kd:"(3)+kd(5)+"            "(12) = 20
    _lcd.setCursor(0, 2);
    dtostrf(r.kd, 5, 2, buf);
    _lcd.print(F("Kd:"));                 // 3
    _lcd.print(buf);                      // 5  (8)
    _lcd.print(F("            "));        // 12  →  total 20

    // Row 3: "SEL:Accept BK:Cancel" = 20
    _lcd.setCursor(0, 3);
    _lcd.print(F("SEL:Accept BK:Cancel")); // 20
}

void Display::showTuneAll(const AutotuneRunner runners[ZONE_COUNT], bool finished) {
    // 4 rows × 2 zones, each zone exactly 10 chars:
    //   label(2) + ':'(1) + status(7) = 10
    // Status (7 chars):
    //   Running → "X/Y    " (digit+slash+digit+4spaces)
    //   Done    → "DONE   "
    //   Failed  → "FAIL   "
    //   Idle    → "----   "
    for (uint8_t row = 0; row < 4; row++) {
        _lcd.setCursor(0, row);
        for (uint8_t col = 0; col < 2; col++) {
            uint8_t i = row * 2 + col;
            _lcd.print(ZONE_LABELS[i]); // 2
            _lcd.print(':');            // 1  (3)

            switch (runners[i].state()) {
                case AutotuneState::Running:
                    _lcd.print(runners[i].cyclesDone());    // 1
                    _lcd.print('/');                        // 1
                    _lcd.print(AutotuneRunner::N_CYCLES);   // 1
                    _lcd.print(F("    "));                  // 4  →  status 7 ✓
                    break;
                case AutotuneState::Done:
                    _lcd.print(F("DONE   "));  // 7 ✓
                    break;
                case AutotuneState::Failed:
                    _lcd.print(F("FAIL   "));  // 7 ✓
                    break;
                default:
                    _lcd.print(F("----   "));  // 7 ✓
                    break;
            }
        }
    }

    // When all finished: overwrite the right half of row 3 (cols 10-19)
    // with a 10-char prompt — exactly fits without overflow
    if (finished) {
        _lcd.setCursor(10, 3);
        _lcd.print(F("SEL:Y BK:N")); // 10 ✓
    }
}

void Display::showAutotuneFailed(uint8_t zoneIdx) {
    // Row 0: "Autotune FAILED: "(17)+label(2)+" "(1) = 20
    _lcd.setCursor(0, 0);
    _lcd.print(F("Autotune FAILED: ")); // 17
    _lcd.print(ZONE_LABELS[zoneIdx]);   // 2  (19)
    _lcd.print(' ');                    // 1  →  total 20

    _lcd.setCursor(0, 1);
    _lcd.print(F("No oscillation or   ")); // 20

    _lcd.setCursor(0, 2);
    _lcd.print(F("timeout (30 min)    ")); // 20

    _lcd.setCursor(0, 3);
    _lcd.print(F("  BACK to continue  ")); // 20
}
