#pragma once

#include "config.h"
#include "valve_sm.h"

void serialCliBegin(void);
void packetHandler(ValveConfig* cfg, ValveSm* sm);
