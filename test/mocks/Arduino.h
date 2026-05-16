#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

// ── pin constants ─────────────────────────────────────────────
#define HIGH        1
#define LOW         0
#define INPUT_PULLUP 2
#define OUTPUT      1

// ── controllable clock ────────────────────────────────────────
static uint32_t _mock_millis = 0;
inline uint32_t millis()                   { return _mock_millis; }
inline void     advanceMillis(uint32_t ms) { _mock_millis += ms; }
inline void     resetMillis()              { _mock_millis = 0; }

// ── GPIO no-ops ───────────────────────────────────────────────
inline void pinMode(uint8_t, uint8_t)       {}
inline void digitalWrite(uint8_t, uint8_t)  {}
inline int  digitalRead(uint8_t)            { return HIGH; }

// ── math ──────────────────────────────────────────────────────
template<typename T>
inline T constrain(T x, T lo, T hi) { return x < lo ? lo : (x > hi ? hi : x); }

template<typename T>
inline T max(T a, T b) { return a > b ? a : b; }

// ── string / float helpers ────────────────────────────────────
inline char* dtostrf(double val, int8_t width, uint8_t prec, char* buf) {
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%%d.%df", width, prec);
    snprintf(buf, (size_t)(abs(width) + prec + 8), fmt, val);
    return buf;
}

// ── F() macro — identity on native ───────────────────────────
#define F(x) (x)

// ── Print format constants ────────────────────────────────────
#define HEX 16
#define DEC 10
#define OCT 8
#define BIN 2

// ── Serial stub ───────────────────────────────────────────────
struct SerialStub {
    void begin(uint32_t) {}
    template<typename T> void print(T)            {}
    template<typename T> void print(T, int)       {}   // print(value, format)
    template<typename T> void println(T)          {}
    template<typename T> void println(T, int)     {}
};
static SerialStub Serial;
