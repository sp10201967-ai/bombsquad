#include "pump_control.h"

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
