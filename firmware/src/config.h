#pragma once

// WiFi configuration (replace with real credentials in deployment)
constexpr const char *WIFI_SSID     = "YOUR_WIFI_SSID";
constexpr const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT broker configuration
constexpr const char *MQTT_BROKER_HOST = "broker.hivemq.com"; // or your local/cloud broker
constexpr uint16_t    MQTT_BROKER_PORT = 1883;

// MQTT topics
constexpr const char *TOPIC_SENSOR_DATA      = "smart_irrigation/sensors";
constexpr const char *TOPIC_PUMP_COMMANDS    = "smart_irrigation/commands/pumps";
constexpr const char *TOPIC_THRESHOLD_UPDATE = "smart_irrigation/config/thresholds";

// Device identification
constexpr const char *DEVICE_ID = "esp32-node-1";

// Sensor read interval (milliseconds)
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 30UL * 1000UL;

// GPIO pin mapping
// Soil moisture sensors (analog)
constexpr uint8_t PIN_SOIL_1 = 32;
constexpr uint8_t PIN_SOIL_2 = 33;
constexpr uint8_t PIN_SOIL_3 = 34;
constexpr uint8_t PIN_SOIL_4 = 35;

// DHT22 sensor
constexpr uint8_t PIN_DHT = 4;

// Water level indicators
constexpr uint8_t PIN_TANK_LEVEL  = 16;
constexpr uint8_t PIN_FIELD_LEVEL = 17;

// L298N motor drivers
// Driver 1 (Pumps 1-2)
constexpr uint8_t PIN_DRV1_ENA = 25;
constexpr uint8_t PIN_DRV1_IN1 = 26;
constexpr uint8_t PIN_DRV1_IN2 = 27;
constexpr uint8_t PIN_DRV1_IN3 = 14;
constexpr uint8_t PIN_DRV1_IN4 = 12;
constexpr uint8_t PIN_DRV1_ENB = 13;

// Driver 2 (Pumps 3-4)
constexpr uint8_t PIN_DRV2_ENA = 18;
constexpr uint8_t PIN_DRV2_IN1 = 19;
constexpr uint8_t PIN_DRV2_IN2 = 21;
constexpr uint8_t PIN_DRV2_IN3 = 22;
constexpr uint8_t PIN_DRV2_IN4 = 23;
constexpr uint8_t PIN_DRV2_ENB = 5;
