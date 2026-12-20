// Three-phase power meter using an ADE9000.
// Run scripts/get-ade9000-library.sh before building.

#include <ADE9000API.h>
#include <ADE9000RegMap.h>
#include <Arduino.h>
#include <DeviceNetwork.h>
#include <SPI.h>

#include "network_config.h"

constexpr int RESET_BUTTON_PIN = 5;
constexpr int ADE_CS_PIN = 17;
constexpr int ADE_RESET_PIN = 18;
constexpr int ADE_PM0_PIN = 3;
constexpr int ADE_PM1_PIN = 8;
constexpr uint32_t ADE_SPI_HZ = 5000000;

// Scaling from the original project. These values belong to its own current and
// voltage sensors: recalibrate before trusting readings from other hardware.
constexpr double RMS_FULL_SCALE_CODE = 52702092.0;
constexpr double POWER_FULL_SCALE_CODE = 20694066.0;
constexpr double VOLTAGE_FULL_SCALE = 566.39;
constexpr double CURRENT_FULL_SCALE = 245.5;
constexpr double CURRENT_FACTOR = 0.5;

constexpr uint32_t PUBLISH_PERIOD_MS = 2000;
const char* const POWER_TOPIC = "eneida/01/power";

DeviceNetwork network(networkConfig());
ADE9000Class ade9000;

double round3(double value) { return round(value * 1000.0) / 1000.0; }

double toAmps(uint32_t code) {
  return round3(code / RMS_FULL_SCALE_CODE * CURRENT_FULL_SCALE * CURRENT_FACTOR);
}

double toVolts(int32_t code) {
  return round3(code / RMS_FULL_SCALE_CODE * VOLTAGE_FULL_SCALE);
}

double toWatts(int32_t code) {
  return round3(code * CURRENT_FULL_SCALE * VOLTAGE_FULL_SCALE / POWER_FULL_SCALE_CODE *
                CURRENT_FACTOR);
}

void publishReadings() {
  VoltageRMSRegs voltage;
  ActivePowerRegs power;
  ade9000.ReadVoltageRMSRegs(&voltage);
  ade9000.ReadActivePowerRegs(&power);

  StaticJsonDocument<384> document;
  document["airms"] = toAmps(ade9000.SPI_Read_32(ADDR_AIRMS));
  document["birms"] = toAmps(ade9000.SPI_Read_32(ADDR_BIRMS));
  document["cirms"] = toAmps(ade9000.SPI_Read_32(ADDR_CIRMS));
  document["VaRMS"] = toVolts(voltage.VoltageRMSReg_A);
  document["VbRMS"] = toVolts(voltage.VoltageRMSReg_B);
  document["VcRMS"] = toVolts(voltage.VoltageRMSReg_C);
  document["Awatt"] = toWatts(power.ActivePowerReg_A);
  document["Bwatt"] = toWatts(power.ActivePowerReg_B);
  document["Cwatt"] = toWatts(power.ActivePowerReg_C);
  network.publish(POWER_TOPIC, document);
}

void setup() {
  Serial.begin(115200);

  // PM0 and PM1 low select the ADE9000's normal power mode
  pinMode(ADE_PM0_PIN, OUTPUT);
  pinMode(ADE_PM1_PIN, OUTPUT);
  digitalWrite(ADE_PM0_PIN, LOW);
  digitalWrite(ADE_PM1_PIN, LOW);
  pinMode(ADE_RESET_PIN, OUTPUT);
  digitalWrite(ADE_RESET_PIN, HIGH);
  delay(1000);

  ade9000.SPI_Init(ADE_SPI_HZ, ADE_CS_PIN);
  ade9000.SetupADE9000();

  network.begin(RESET_BUTTON_PIN);
}

void loop() {
  static uint32_t lastPublishMs = 0;
  network.loop();
  if (millis() - lastPublishMs >= PUBLISH_PERIOD_MS) {
    lastPublishMs = millis();
    publishReadings();
  }
  delay(5);
}
