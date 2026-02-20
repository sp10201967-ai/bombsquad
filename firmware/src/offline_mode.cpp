#include "offline_mode.h"

#include <Preferences.h>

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
