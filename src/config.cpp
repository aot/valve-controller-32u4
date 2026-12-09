#include "config.h"

#include <EEPROM.h>

static const int kEepromAddr = 0;

void configLoad(ValveConfig* out) {
    ValveConfig loaded = configDefaults();
    EEPROM.get(kEepromAddr, loaded);
    if (!configIsValid(&loaded)) {
        loaded = configDefaults();
        EEPROM.put(kEepromAddr, loaded);
    }
    // Re-clamp in case EEPROM held a stale out-of-range value with matching magic.
    uint16_t clamped = loaded.vacuum_ms;
    (void)configClampVacuumMs(loaded.vacuum_ms, &clamped);
    loaded.vacuum_ms = clamped;
    loaded.in1_active_high = loaded.in1_active_high ? 1 : 0;
    loaded.in2_active_high = loaded.in2_active_high ? 1 : 0;
    *out = loaded;
}

void configSave(const ValveConfig* cfg) {
    EEPROM.put(kEepromAddr, *cfg);
}
