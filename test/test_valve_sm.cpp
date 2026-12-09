#include <unity.h>

#include "config.h"
#include "valve_sm.h"

static ValveSm sm;

static void resetSm(void) {
    valveSmInit(&sm);
}

void setUp(void) {
    resetSm();
}

void tearDown(void) {}

static void settle(uint32_t* t, bool in1, bool in2, uint16_t vacuum_ms) {
    // Hold levels long enough to clear debounce from any prior transition.
    for (int i = 0; i < 5; i++) {
        *t += DEBOUNCE_MS + 1;
        valveSmTick(&sm, *t, in1, in2, vacuum_ms, DEBOUNCE_MS);
    }
}

void test_level_drive_in1(void) {
    uint32_t t = 0;
    settle(&t, false, false, 3000);
    TEST_ASSERT_FALSE(sm.out.valve1);

    settle(&t, true, false, 3000);
    TEST_ASSERT_TRUE(sm.out.valve1);
    TEST_ASSERT_FALSE(sm.out.valve2);
    TEST_ASSERT_FALSE(sm.out.valve3);

    settle(&t, false, false, 3000);
    TEST_ASSERT_FALSE(sm.out.valve1);
}

void test_level_drive_in2(void) {
    uint32_t t = 0;
    settle(&t, false, false, 3000);
    settle(&t, false, true, 3000);
    TEST_ASSERT_FALSE(sm.out.valve1);
    TEST_ASSERT_TRUE(sm.out.valve2);
}

void test_polarity_helper(void) {
    TEST_ASSERT_TRUE(configPinAsserted(0, 0));   // active low, pin low
    TEST_ASSERT_FALSE(configPinAsserted(1, 0));  // active low, pin high
    TEST_ASSERT_TRUE(configPinAsserted(1, 1));   // active high, pin high
    TEST_ASSERT_FALSE(configPinAsserted(0, 1));  // active high, pin low
}

void test_debounce_ignores_glitch(void) {
    uint32_t t = 0;
    settle(&t, false, false, 3000);

    // Brief assert then release before debounce expires — should not stick ON
    // and should not start vacuum from a never-stable assert.
    t += 1;
    valveSmTick(&sm, t, true, false, 3000, DEBOUNCE_MS);
    t += DEBOUNCE_MS / 2;
    valveSmTick(&sm, t, false, false, 3000, DEBOUNCE_MS);
    t += DEBOUNCE_MS + 1;
    valveSmTick(&sm, t, false, false, 3000, DEBOUNCE_MS);

    TEST_ASSERT_FALSE(sm.out.valve1);
    TEST_ASSERT_FALSE(sm.out.valve3);
}

void test_vacuum_starts_on_deassert(void) {
    uint32_t t = 0;
    const uint16_t vac = 3000;
    settle(&t, true, false, vac);
    TEST_ASSERT_TRUE(sm.out.valve1);
    TEST_ASSERT_FALSE(sm.out.valve3);

    settle(&t, false, false, vac);
    TEST_ASSERT_FALSE(sm.out.valve1);
    TEST_ASSERT_TRUE(sm.out.valve3);
}

void test_vacuum_ends_after_duration(void) {
    uint32_t t = 0;
    const uint16_t vac = 1500;
    settle(&t, true, false, vac);

    // Single deassert edge (avoid settle() advancing past vacuum_until).
    t += 1;
    valveSmTick(&sm, t, false, false, vac, DEBOUNCE_MS);
    t += DEBOUNCE_MS + 1;
    valveSmTick(&sm, t, false, false, vac, DEBOUNCE_MS);
    TEST_ASSERT_TRUE(sm.out.valve3);
    const uint32_t end = sm.vacuum_until_ms;

    valveSmTick(&sm, end - 1, false, false, vac, DEBOUNCE_MS);
    TEST_ASSERT_TRUE(sm.out.valve3);

    valveSmTick(&sm, end, false, false, vac, DEBOUNCE_MS);
    TEST_ASSERT_FALSE(sm.out.valve3);
}

void test_vacuum_restarts_on_second_deassert(void) {
    uint32_t t = 0;
    const uint16_t vac = 2000;
    settle(&t, true, true, vac);

    // Release IN1 — vacuum starts
    settle(&t, false, true, vac);
    TEST_ASSERT_TRUE(sm.out.valve3);
    const uint32_t first_end = sm.vacuum_until_ms;

    // Release IN2 before first pulse ends — timer should extend
    t = first_end - 100;
    // Need stable asserted→deasserted on IN2; IN2 is still true/stable.
    // Change raw to false and wait debounce.
    valveSmTick(&sm, t, false, false, vac, DEBOUNCE_MS);
    t += DEBOUNCE_MS + 1;
    valveSmTick(&sm, t, false, false, vac, DEBOUNCE_MS);

    TEST_ASSERT_TRUE(sm.out.valve3);
    TEST_ASSERT_TRUE(sm.vacuum_until_ms > first_end);
    TEST_ASSERT_EQUAL_UINT32(t + vac, sm.vacuum_until_ms);
}

void test_channels_independent(void) {
    uint32_t t = 0;
    settle(&t, true, false, 3000);
    TEST_ASSERT_TRUE(sm.out.valve1);
    TEST_ASSERT_FALSE(sm.out.valve2);

    settle(&t, true, true, 3000);
    TEST_ASSERT_TRUE(sm.out.valve1);
    TEST_ASSERT_TRUE(sm.out.valve2);
    TEST_ASSERT_FALSE(sm.out.valve3);
}

void test_clamp_vacuum_ms(void) {
    uint16_t out = 0;
    TEST_ASSERT_TRUE(configClampVacuumMs(3000, &out));
    TEST_ASSERT_EQUAL_UINT16(3000, out);

    TEST_ASSERT_FALSE(configClampVacuumMs(50, &out));
    TEST_ASSERT_EQUAL_UINT16(VACUUM_MS_MIN, out);

    TEST_ASSERT_FALSE(configClampVacuumMs(70000, &out));
    TEST_ASSERT_EQUAL_UINT16(VACUUM_MS_MAX, out);
}

void test_config_defaults_valid(void) {
    ValveConfig c = configDefaults();
    TEST_ASSERT_TRUE(configIsValid(&c));
    TEST_ASSERT_EQUAL_UINT16(DEFAULT_VACUUM_PULSE_MS, c.vacuum_ms);
}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_level_drive_in1);
    RUN_TEST(test_level_drive_in2);
    RUN_TEST(test_polarity_helper);
    RUN_TEST(test_debounce_ignores_glitch);
    RUN_TEST(test_vacuum_starts_on_deassert);
    RUN_TEST(test_vacuum_ends_after_duration);
    RUN_TEST(test_vacuum_restarts_on_second_deassert);
    RUN_TEST(test_channels_independent);
    RUN_TEST(test_clamp_vacuum_ms);
    RUN_TEST(test_config_defaults_valid);
    return UNITY_END();
}
