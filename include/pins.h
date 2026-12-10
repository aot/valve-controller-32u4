#pragma once

#include <stdint.h>

// Arduino Micro (ATmega32U4) pin map — change here if wiring differs.
static const uint8_t PIN_INPUT_1 = 2;
static const uint8_t PIN_INPUT_2 = 8;
static const uint8_t PIN_VALVE_1 = 4;
static const uint8_t PIN_VALVE_2 = 5;
static const uint8_t PIN_VALVE_3 = 6;
// Local return for V3 optocoupler LED (held LOW as a synthetic GND).
static const uint8_t PIN_VALVE_3_GND = 7;

// Valve outputs source current into optocoupler LEDs: HIGH = on.
static const uint8_t VALVE_ON = 1;
static const uint8_t VALVE_OFF = 0;

static const uint16_t DEFAULT_VACUUM_PULSE_MS = 3000;
static const uint16_t DEBOUNCE_MS = 20;

static const uint16_t VACUUM_MS_MIN = 100;
static const uint16_t VACUUM_MS_MAX = 60000;

// 0 = active low (pin LOW means asserted), 1 = active high.
static const uint8_t DEFAULT_POLARITY_ACTIVE_HIGH = 0;
