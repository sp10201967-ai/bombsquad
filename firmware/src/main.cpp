#include <Arduino.h>

#include "config.h"
#include "sensors.h"
#include "pump_control.h"
#include "mqtt_client.h"
#include "offline_mode.h"

static unsigned long lastSensorReadMs = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  initSensors();
  initPumps();
  initOfflineMode();
  initNetworking();

  Serial.println("Smart Irrigation ESP32 firmware started.");
}

void loop() {
  unsigned long now = millis();

  // Periodic sensor read
  if (now - lastSensorReadMs >= SENSOR_READ_INTERVAL_MS) {
    lastSensorReadMs = now;
    SensorReadings readings = readAllSensors();

    if (WiFi.status() == WL_CONNECTED && isMqttConnected()) {
      publishSensorReadings(readings);
      Serial.println("Published sensor readings over MQTT.");
    } else {
      Serial.println("WiFi/MQTT unavailable, running offline control.");
      handleOfflineControl(readings);
    }
  }

  loopNetworking();
}
