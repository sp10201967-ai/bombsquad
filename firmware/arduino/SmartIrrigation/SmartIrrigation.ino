// Consolidated Smart Irrigation Firmware for Arduino IDE

#include <Arduino.h>
#include <DHT.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFi.h>

// --- Start of config.h ---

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

// --- End of config.h ---

// --- Start of sensors.h ---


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

// --- End of sensors.h ---

// --- Start of pump_control.h ---


enum class PumpId : uint8_t {
  Pump1 = 0,
  Pump2 = 1,
  Pump3 = 2,
  Pump4 = 3
};

void initPumps();
void setPumpState(PumpId pump, bool on);
void allPumpsOff();

// --- End of pump_control.h ---

// --- Start of offline_mode.h ---


struct Thresholds {
  // Raw ADC values; should be calibrated per sensor
  uint16_t soilMoistureMin;
  uint16_t soilMoistureMax;
  bool     allowIrrigationWhenTankLow;
};

void initOfflineMode();
void updateThresholds(const Thresholds &t);
void handleOfflineControl(const SensorReadings &readings);

// --- End of offline_mode.h ---

// --- Start of mqtt_client.h ---


void initNetworking();
void loopNetworking();

bool isMqttConnected();
void publishSensorReadings(const SensorReadings &readings);

// --- End of mqtt_client.h ---

// --- Start of sensors.cpp ---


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

// --- End of sensors.cpp ---

// --- Start of pump_control.cpp ---

static void setupDriverPins() {
  pinMode(PIN_DRV1_ENA, OUTPUT);
  pinMode(PIN_DRV1_IN1, OUTPUT);
  pinMode(PIN_DRV1_IN2, OUTPUT);
  pinMode(PIN_DRV1_IN3, OUTPUT);
  pinMode(PIN_DRV1_IN4, OUTPUT);
  pinMode(PIN_DRV1_ENB, OUTPUT);

  pinMode(PIN_DRV2_ENA, OUTPUT);
  pinMode(PIN_DRV2_IN1, OUTPUT);
  pinMode(PIN_DRV2_IN2, OUTPUT);
  pinMode(PIN_DRV2_IN3, OUTPUT);
  pinMode(PIN_DRV2_IN4, OUTPUT);
  pinMode(PIN_DRV2_ENB, OUTPUT);
}

void initPumps() {
  setupDriverPins();
  allPumpsOff();
}

void allPumpsOff() {
  digitalWrite(PIN_DRV1_ENA, LOW);
  digitalWrite(PIN_DRV1_ENB, LOW);
  digitalWrite(PIN_DRV2_ENA, LOW);
  digitalWrite(PIN_DRV2_ENB, LOW);

  digitalWrite(PIN_DRV1_IN1, LOW);
  digitalWrite(PIN_DRV1_IN2, LOW);
  digitalWrite(PIN_DRV1_IN3, LOW);
  digitalWrite(PIN_DRV1_IN4, LOW);
  digitalWrite(PIN_DRV2_IN1, LOW);
  digitalWrite(PIN_DRV2_IN2, LOW);
  digitalWrite(PIN_DRV2_IN3, LOW);
  digitalWrite(PIN_DRV2_IN4, LOW);
}

void setPumpState(PumpId pump, bool on) {
  switch (pump) {
    case PumpId::Pump1:
      digitalWrite(PIN_DRV1_ENA, on ? HIGH : LOW);
      digitalWrite(PIN_DRV1_IN1, on ? HIGH : LOW);
      digitalWrite(PIN_DRV1_IN2, LOW);
      break;
    case PumpId::Pump2:
      digitalWrite(PIN_DRV1_ENB, on ? HIGH : LOW);
      digitalWrite(PIN_DRV1_IN3, on ? HIGH : LOW);
      digitalWrite(PIN_DRV1_IN4, LOW);
      break;
    case PumpId::Pump3:
      digitalWrite(PIN_DRV2_ENA, on ? HIGH : LOW);
      digitalWrite(PIN_DRV2_IN1, on ? HIGH : LOW);
      digitalWrite(PIN_DRV2_IN2, LOW);
      break;
    case PumpId::Pump4:
      digitalWrite(PIN_DRV2_ENB, on ? HIGH : LOW);
      digitalWrite(PIN_DRV2_IN3, on ? HIGH : LOW);
      digitalWrite(PIN_DRV2_IN4, LOW);
      break;
  }
}

// --- End of pump_control.cpp ---

// --- Start of offline_mode.cpp ---


// Simple ring buffer persisted in NVS for offline readings (metadata only)
// This is intentionally lightweight for the prototype.
static Thresholds currentThresholds{
  2000,  // soilMoistureMin (example default)
  3500,  // soilMoistureMax (example default)
  false  // allowIrrigationWhenTankLow
};

static Preferences prefs;
static const char *NAMESPACE = "offline";
static const char *KEY_INDEX = "idx";
static const uint16_t BUFFER_SIZE = 64;  // number of offline records

struct PackedSummary {
  uint32_t ts;
  uint16_t avgSoil;
  uint8_t  tankLow;
  uint8_t  fieldWet;
};

static void storeSummary(const SensorReadings &r) {
  uint32_t sumSoil = r.soil1 + r.soil2 + r.soil3 + r.soil4;
  uint16_t avgSoil = static_cast<uint16_t>(sumSoil / 4U);
  PackedSummary p{r.timestampMs, avgSoil, static_cast<uint8_t>(r.tankLevelLow), static_cast<uint8_t>(r.fieldWaterlogged)};

  uint16_t idx = prefs.getUShort(KEY_INDEX, 0);
  // Create a unique key for each record slot (e.g., "rec0", "rec1", ...)
  char key[16];
  snprintf(key, sizeof(key), "rec%u", idx % BUFFER_SIZE);

  prefs.putBytes(key, &p, sizeof(PackedSummary));
  prefs.putUShort(KEY_INDEX, static_cast<uint16_t>((idx + 1U) % BUFFER_SIZE));
}

void initOfflineMode() {
  prefs.begin(NAMESPACE, false);
}

void updateThresholds(const Thresholds &t) {
  currentThresholds = t;
}

void handleOfflineControl(const SensorReadings &readings) {
  // Persist a compact summary of this reading for later sync.
  storeSummary(readings);

  // Very simple offline control:
  // - If any soil moisture reading is below the minimum and tank is not low,
  //   turn on all pumps.
  // - If average soil moisture is above max or field is waterlogged, turn off all.
  uint32_t sumSoil = readings.soil1 + readings.soil2 + readings.soil3 + readings.soil4;
  uint16_t avgSoil = static_cast<uint16_t>(sumSoil / 4U);

  bool tankLow = readings.tankLevelLow && !currentThresholds.allowIrrigationWhenTankLow;

  if (!tankLow && avgSoil < currentThresholds.soilMoistureMin && !readings.fieldWaterlogged) {
    setPumpState(PumpId::Pump1, true);
    setPumpState(PumpId::Pump2, true);
    setPumpState(PumpId::Pump3, true);
    setPumpState(PumpId::Pump4, true);
  } else if (avgSoil > currentThresholds.soilMoistureMax || readings.fieldWaterlogged || tankLow) {
    allPumpsOff();
  }
}

// --- End of offline_mode.cpp ---

// --- Start of mqtt_client.cpp ---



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

// --- End of mqtt_client.cpp ---

// --- Start of main.cpp ---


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

// --- End of main.cpp ---
