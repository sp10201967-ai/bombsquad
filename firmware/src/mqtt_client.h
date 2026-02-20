#pragma once

#include <Arduino.h>
#include "sensors.h"
#include "offline_mode.h"

void initNetworking();
void loopNetworking();

bool isMqttConnected();
void publishSensorReadings(const SensorReadings &readings);
