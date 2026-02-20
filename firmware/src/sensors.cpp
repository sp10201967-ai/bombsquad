#include "sensors.h"

#include <DHT.h>

static DHT dht(PIN_DHT, DHT22);

void initSensors() {
  dht.begin();
  pinMode(PIN_TANK_LEVEL, INPUT_PULLUP);
  pinMode(PIN_FIELD_LEVEL, INPUT_PULLUP);
}

static uint16_t readSoil(uint8_t pin) {
  // Simple analog read; calibration should be done per sensor in software
  return analogRead(pin);
}

SensorReadings readAllSensors() {
  SensorReadings r{};
  r.timestampMs = millis();

  r.soil1 = readSoil(PIN_SOIL_1);
  r.soil2 = readSoil(PIN_SOIL_2);
  r.soil3 = readSoil(PIN_SOIL_3);
  r.soil4 = readSoil(PIN_SOIL_4);

  r.temperatureC = dht.readTemperature();
  r.humidityPct  = dht.readHumidity();

  // Assuming water level indicators are active LOW (0 = water present / low level)
  r.tankLevelLow      = digitalRead(PIN_TANK_LEVEL) == LOW;
  r.fieldWaterlogged  = digitalRead(PIN_FIELD_LEVEL) == LOW;

  return r;
}
