#include "valve_sm.h"

void valveSmInit(ValveSm* sm) {
    sm->in1_stable = false;
    sm->in2_stable = false;
    sm->in1_raw_last = false;
    sm->in2_raw_last = false;
    sm->in1_change_ms = 0;
    sm->in2_change_ms = 0;
    sm->in1_initialized = false;
    sm->in2_initialized = false;
    sm->vacuum_until_ms = 0;
    sm->vacuum_active = false;
    sm->out.valve1 = false;
    sm->out.valve2 = false;
    sm->out.valve3 = false;
}

static void debounceChannel(bool raw, bool* initialized, bool* raw_last, bool* stable,
                            uint32_t* change_ms, uint32_t now_ms, uint16_t debounce_ms,
                            bool* deassert_edge) {
    *deassert_edge = false;

    if (!*initialized) {
        *initialized = true;
        *raw_last = raw;
        *stable = raw;
        *change_ms = now_ms;
        return;
    }

    if (raw != *raw_last) {
        *raw_last = raw;
        *change_ms = now_ms;
        return;
    }

    if ((uint32_t)(now_ms - *change_ms) < debounce_ms) {
        return;
    }

    if (raw != *stable) {
        if (*stable && !raw) {
            *deassert_edge = true;
        }
        *stable = raw;
    }
}

void valveSmTick(ValveSm* sm, uint32_t now_ms, bool in1_asserted, bool in2_asserted,
                 uint16_t vacuum_ms, uint16_t debounce_ms) {
    bool edge1 = false;
    bool edge2 = false;

    debounceChannel(in1_asserted, &sm->in1_initialized, &sm->in1_raw_last, &sm->in1_stable,
                    &sm->in1_change_ms, now_ms, debounce_ms, &edge1);
    debounceChannel(in2_asserted, &sm->in2_initialized, &sm->in2_raw_last, &sm->in2_stable,
                    &sm->in2_change_ms, now_ms, debounce_ms, &edge2);

    sm->out.valve1 = sm->in1_stable;
    sm->out.valve2 = sm->in2_stable;

    if (edge1 || edge2) {
        sm->vacuum_active = true;
        sm->vacuum_until_ms = now_ms + (uint32_t)vacuum_ms;
    }

    if (sm->vacuum_active) {
        if ((int32_t)(now_ms - sm->vacuum_until_ms) >= 0) {
            sm->vacuum_active = false;
            sm->out.valve3 = false;
        } else {
            sm->out.valve3 = true;
        }
    } else {
        sm->out.valve3 = false;
    }
}
