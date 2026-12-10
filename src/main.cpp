/*
  Valve controller — Arduino Micro (ATmega32U4)

  Two TTL GPIO inputs (default active LOW) drive two 3/2 solenoid valves that
  pressurize single-acting pinch cylinders. On deactivation of either input,
  valve 3 (2/2) pulses a vacuum ejector for a configured duration so the
  pistons retract via the NO ports of valves 1/2.

  Pin Mapping
  Name      Pin     Function
  INPUT_1   D2      TTL input 1 (INPUT_PULLUP)
  INPUT_2   D8      TTL input 2 (INPUT_PULLUP)
  VALVE_1   D4      Solenoid 1 optocoupler LED (active HIGH, sources current)
  VALVE_2   D5      Solenoid 2 optocoupler LED (active HIGH, sources current)
  VALVE_3   D6      Vacuum solenoid optocoupler LED (active HIGH, sources current)
  V3_GND    D7      V3 LED return — OUTPUT driven LOW

  Serial commands (USB CDC, 115200; letter + value):
  - 'h': help
  - 's': status (polarities, vacuum_ms, asserted flags, valve outputs)
  - 'a0'|'a1': input 1 polarity (0=active low, 1=active high), saved to EEPROM
  - 'b0'|'b1': input 2 polarity, saved to EEPROM
  - 'v<ms>': vacuum pulse duration in ms (clamped 100–60000), saved to EEPROM
*/

#include <Arduino.h>

#include "config.h"
#include "pins.h"
#include "serial_cli.h"
#include "valve_sm.h"

static ValveConfig g_cfg;
static ValveSm g_sm;

static void applyOutputs(const ValveOutputs* out) {
    digitalWrite(PIN_VALVE_1, out->valve1 ? VALVE_ON : VALVE_OFF);
    digitalWrite(PIN_VALVE_2, out->valve2 ? VALVE_ON : VALVE_OFF);
    digitalWrite(PIN_VALVE_3, out->valve3 ? VALVE_ON : VALVE_OFF);
}

void setup() {
    pinMode(PIN_INPUT_1, INPUT_PULLUP);
    pinMode(PIN_INPUT_2, INPUT_PULLUP);

    pinMode(PIN_VALVE_1, OUTPUT);
    pinMode(PIN_VALVE_2, OUTPUT);
    pinMode(PIN_VALVE_3, OUTPUT);
    pinMode(PIN_VALVE_3_GND, OUTPUT);
    digitalWrite(PIN_VALVE_1, VALVE_OFF);
    digitalWrite(PIN_VALVE_2, VALVE_OFF);
    digitalWrite(PIN_VALVE_3, VALVE_OFF);
    digitalWrite(PIN_VALVE_3_GND, LOW);

    configLoad(&g_cfg);
    valveSmInit(&g_sm);
    serialCliBegin();
}

void loop() {
    const uint32_t now = millis();
    const bool pin1_high = digitalRead(PIN_INPUT_1) == HIGH;
    const bool pin2_high = digitalRead(PIN_INPUT_2) == HIGH;
    const bool in1 = configPinAsserted(pin1_high ? 1 : 0, g_cfg.in1_active_high);
    const bool in2 = configPinAsserted(pin2_high ? 1 : 0, g_cfg.in2_active_high);

    valveSmTick(&g_sm, now, in1, in2, g_cfg.vacuum_ms, DEBOUNCE_MS);
    applyOutputs(valveSmOutputs(&g_sm));
    packetHandler(&g_cfg, &g_sm);
}
