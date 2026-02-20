#pragma once

#include <Arduino.h>
#include "config.h"

enum class PumpId : uint8_t {
  Pump1 = 0,
  Pump2 = 1,
  Pump3 = 2,
  Pump4 = 3
};

void initPumps();
void setPumpState(PumpId pump, bool on);
void allPumpsOff();
