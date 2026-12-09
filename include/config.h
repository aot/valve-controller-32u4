#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "pins.h"

struct ValveConfig {
    uint8_t magic;
    uint8_t version;
    uint8_t in1_active_high;  // 0 = active low, 1 = active high
    uint8_t in2_active_high;
    uint16_t vacuum_ms;
};

static const uint8_t CONFIG_MAGIC = 0xA7;
static const uint8_t CONFIG_VERSION = 1;

inline ValveConfig configDefaults(void) {
    ValveConfig c;
    c.magic = CONFIG_MAGIC;
    c.version = CONFIG_VERSION;
    c.in1_active_high = DEFAULT_POLARITY_ACTIVE_HIGH;
    c.in2_active_high = DEFAULT_POLARITY_ACTIVE_HIGH;
    c.vacuum_ms = DEFAULT_VACUUM_PULSE_MS;
    return c;
}

inline bool configIsValid(const ValveConfig* c) {
    return c != 0 && c->magic == CONFIG_MAGIC && c->version == CONFIG_VERSION;
}

/** Map raw pin level (0/1) to logical asserted using polarity. */
inline bool configPinAsserted(uint8_t pin_high, uint8_t active_high) {
    if (active_high) {
        return pin_high != 0;
    }
    return pin_high == 0;
}

/** Clamp vacuum duration into allowed range. Returns false if input was out of range. */
inline bool configClampVacuumMs(uint32_t requested, uint16_t* out_ms) {
    if (out_ms == 0) {
        return false;
    }
    if (requested < VACUUM_MS_MIN || requested > VACUUM_MS_MAX) {
        if (requested < VACUUM_MS_MIN) {
            *out_ms = VACUUM_MS_MIN;
        } else {
            *out_ms = VACUUM_MS_MAX;
        }
        return false;
    }
    *out_ms = (uint16_t)requested;
    return true;
}

#ifndef UNIT_TEST
void configLoad(ValveConfig* out);
void configSave(const ValveConfig* cfg);
#endif
