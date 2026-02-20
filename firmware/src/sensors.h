#pragma once

#include <Arduino.h>
#include "config.h"

struct SensorReadings {
  uint32_t timestampMs;
  uint16_t soil1;
  uint16_t soil2;
  uint16_t soil3;
  uint16_t soil4;
  float    temperatureC;
  float    humidityPct;
  bool     tankLevelLow;
  bool     fieldWaterlogged;
};

void initSensors();
SensorReadings readAllSensors();
