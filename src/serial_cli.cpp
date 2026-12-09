#include "serial_cli.h"

#include <Arduino.h>

#include "pins.h"

void serialCliBegin(void) {
    Serial.begin(115200);
}

static void printHelp(void) {
    Serial.println(F("Valve controller"));
    Serial.println(F("  h       help"));
    Serial.println(F("  s       status"));
    Serial.println(F("  a0|a1   input 1 polarity (0=active low, 1=active high)"));
    Serial.println(F("  b0|b1   input 2 polarity"));
    Serial.println(F("  v<ms>   vacuum pulse duration"));
}

static void printStatus(const ValveConfig* cfg, const ValveSm* sm) {
    Serial.print(F("in1_pol="));
    Serial.print(cfg->in1_active_high ? F("high") : F("low"));
    Serial.print(F(" in2_pol="));
    Serial.print(cfg->in2_active_high ? F("high") : F("low"));
    Serial.print(F(" vacuum_ms="));
    Serial.print(cfg->vacuum_ms);
    Serial.print(F(" asserted="));
    Serial.print(sm->in1_stable ? '1' : '0');
    Serial.print(sm->in2_stable ? '1' : '0');
    Serial.print(F(" valves="));
    Serial.print(sm->out.valve1 ? '1' : '0');
    Serial.print(sm->out.valve2 ? '1' : '0');
    Serial.println(sm->out.valve3 ? '1' : '0');
}

void packetHandler(ValveConfig* cfg, ValveSm* sm) {
    if (!Serial.available()) {
        return;
    }

    char indicator = (char)Serial.read();
    switch (indicator) {
        case 'h':
        case 'H':
            printHelp();
            break;

        case 's':
        case 'S':
            printStatus(cfg, sm);
            break;

        case 'a':
        case 'A': {
            int v = Serial.parseInt();
            if (v != 0 && v != 1) {
                Serial.println(F("POL1_REJECT"));
                break;
            }
            cfg->in1_active_high = (uint8_t)v;
            configSave(cfg);
            Serial.print(F("POL1 "));
            Serial.println(cfg->in1_active_high ? F("high") : F("low"));
            break;
        }

        case 'b':
        case 'B': {
            int v = Serial.parseInt();
            if (v != 0 && v != 1) {
                Serial.println(F("POL2_REJECT"));
                break;
            }
            cfg->in2_active_high = (uint8_t)v;
            configSave(cfg);
            Serial.print(F("POL2 "));
            Serial.println(cfg->in2_active_high ? F("high") : F("low"));
            break;
        }

        case 'v':
        case 'V': {
            long requested = Serial.parseInt();
            if (requested < 0) {
                Serial.println(F("VACUUM_REJECT"));
                break;
            }
            uint16_t clamped = 0;
            bool ok = configClampVacuumMs((uint32_t)requested, &clamped);
            cfg->vacuum_ms = clamped;
            configSave(cfg);
            if (!ok) {
                Serial.print(F("VACUUM_CLAMPED "));
            } else {
                Serial.print(F("VACUUM "));
            }
            Serial.println(cfg->vacuum_ms);
            break;
        }

        default:
            break;
    }
}
