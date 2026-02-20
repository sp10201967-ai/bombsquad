#include "mqtt_client.h"

#include <WiFi.h>
#include <PubSubClient.h>

#include "config.h"

static WiFiClient   wifiClient;
static PubSubClient mqttClient(wifiClient);

static unsigned long lastReconnectAttempt = 0;

static void mqttCallback(char *topic, byte *payload, unsigned int length) {
  // Handle threshold updates and pump commands.
  String topicStr(topic);
  String payloadStr;
  payloadStr.reserve(length);
  for (unsigned int i = 0; i < length; ++i) {
    payloadStr += static_cast<char>(payload[i]);
  }

  if (topicStr == TOPIC_THRESHOLD_UPDATE) {
    // Expected simple CSV: soilMin,soilMax,allowWhenTankLow
    Thresholds t = {};
    int firstComma  = payloadStr.indexOf(',');
    int secondComma = payloadStr.indexOf(',', firstComma + 1);
    if (firstComma > 0 && secondComma > firstComma) {
      t.soilMoistureMin = payloadStr.substring(0, firstComma).toInt();
      t.soilMoistureMax = payloadStr.substring(firstComma + 1, secondComma).toInt();
      t.allowIrrigationWhenTankLow = payloadStr.substring(secondComma + 1).toInt() != 0;
      updateThresholds(t);
    }
  } else if (topicStr == TOPIC_PUMP_COMMANDS) {
    // Expected payload: pumpId:onOff (e.g., "1:1" to turn Pump1 on)
    int colonIndex = payloadStr.indexOf(':');
    if (colonIndex > 0) {
      int pumpId = payloadStr.substring(0, colonIndex).toInt();
      bool on    = payloadStr.substring(colonIndex + 1).toInt() != 0;
      PumpId pid = PumpId::Pump1;
      switch (pumpId) {
        case 1: pid = PumpId::Pump1; break;
        case 2: pid = PumpId::Pump2; break;
        case 3: pid = PumpId::Pump3; break;
        case 4: pid = PumpId::Pump4; break;
        default: return;
      }
      setPumpState(pid, on);
    }
  }
}

static bool mqttReconnect() {
  if (mqttClient.connect(DEVICE_ID)) {
    mqttClient.subscribe(TOPIC_PUMP_COMMANDS);
    mqttClient.subscribe(TOPIC_THRESHOLD_UPDATE);
  }
  return mqttClient.connected();
}

void initNetworking() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  mqttClient.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  mqttClient.setCallback(mqttCallback);
}

bool isMqttConnected() {
  return mqttClient.connected();
}

void publishSensorReadings(const SensorReadings &readings) {
  // Simple CSV payload to keep things light: ts,soil1,soil2,soil3,soil4,temp,hum,tankLow,fieldWaterlogged
  String payload;
  payload.reserve(128);
  payload += String(readings.timestampMs);
  payload += ',';
  payload += String(readings.soil1);
  payload += ',';
  payload += String(readings.soil2);
  payload += ',';
  payload += String(readings.soil3);
  payload += ',';
  payload += String(readings.soil4);
  payload += ',';
  payload += String(readings.temperatureC, 1);
  payload += ',';
  payload += String(readings.humidityPct, 1);
  payload += ',';
  payload += String(readings.tankLevelLow ? 1 : 0);
  payload += ',';
  payload += String(readings.fieldWaterlogged ? 1 : 0);

  mqttClient.publish(TOPIC_SENSOR_DATA, payload.c_str());
}

void loopNetworking() {
  if (WiFi.status() != WL_CONNECTED) {
    // Let offline logic handle control; just return.
    return;
  }

  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      mqttReconnect();
    }
  } else {
    mqttClient.loop();
  }
}
