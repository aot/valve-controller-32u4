#pragma once

#include <stdint.h>
#include <stdbool.h>

struct ValveOutputs {
    bool valve1;
    bool valve2;
    bool valve3;
};

struct ValveSm {
    bool in1_stable;
    bool in2_stable;
    bool in1_raw_last;
    bool in2_raw_last;
    uint32_t in1_change_ms;
    uint32_t in2_change_ms;
    bool in1_initialized;
    bool in2_initialized;
    uint32_t vacuum_until_ms;
    bool vacuum_active;
    ValveOutputs out;
};

void valveSmInit(ValveSm* sm);

/**
 * Advance the state machine.
 * @param now_ms      current time (ms)
 * @param in1_asserted logical asserted level for input 1 (after polarity)
 * @param in2_asserted logical asserted level for input 2 (after polarity)
 * @param vacuum_ms   configured vacuum pulse duration
 * @param debounce_ms input debounce time
 */
void valveSmTick(ValveSm* sm, uint32_t now_ms, bool in1_asserted, bool in2_asserted,
                 uint16_t vacuum_ms, uint16_t debounce_ms);

inline const ValveOutputs* valveSmOutputs(const ValveSm* sm) {
    return &sm->out;
}
