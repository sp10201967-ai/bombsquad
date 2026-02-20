#pragma once

#include "sensors.h"
#include "pump_control.h"

struct Thresholds {
  // Raw ADC values; should be calibrated per sensor
  uint16_t soilMoistureMin;
  uint16_t soilMoistureMax;
  bool     allowIrrigationWhenTankLow;
};

void initOfflineMode();
void updateThresholds(const Thresholds &t);
void handleOfflineControl(const SensorReadings &readings);
