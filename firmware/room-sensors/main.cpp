// Room sensors: temperature and humidity (DHT11), gas (MQ-2) and light (BH1750).

#include <Arduino.h>
#include <BH1750.h>
#include <DHT.h>
#include <DeviceNetwork.h>
#include <Wire.h>

#include "network_config.h"

constexpr int RESET_BUTTON_PIN = 5;
constexpr int DHT_PIN = 4;
constexpr int GAS_PIN = 32;
constexpr int GAS_ALARM_LED_PIN = 15;  // Red
constexpr int GAS_OK_LED_PIN = 16;     // Green
// The BH1750 uses the default I2C pins: SDA 21, SCL 22

// Raw 10-bit reading (0-1023), not a gas concentration
constexpr int GAS_ALARM_LEVEL = 310;

constexpr uint32_t PUBLISH_PERIOD_MS = 3000;
constexpr uint32_t GAS_PERIOD_MS = 500;
const char* const SENSOR_TOPIC = "home/sensors";

DeviceNetwork network(networkConfig());
DHT dht(DHT_PIN, DHT11);
BH1750 lightMeter(0x23);  // ADDR pin to GND. Use 0x5C if it goes to VCC.
bool lightMeterReady = false;

int readGas() {
  const int gas = analogRead(GAS_PIN);
  const bool alarm = gas > GAS_ALARM_LEVEL;
  digitalWrite(GAS_ALARM_LED_PIN, alarm ? HIGH : LOW);
  digitalWrite(GAS_OK_LED_PIN, alarm ? LOW : HIGH);
  return gas;
}

// A failed reading is left out, so it can't be mistaken for a real zero.
void publishReadings(int gas) {
  StaticJsonDocument<192> document;
  document["gas_value"] = gas;

  const float temperature = dht.readTemperature();
  const float humidity = dht.readHumidity();
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Could not read the DHT11");
  } else {
    document["temperature"] = temperature;
    document["humidity"] = humidity;
  }

  const float lux = lightMeterReady ? lightMeter.readLightLevel() : -1;
  if (lux < 0) {
    Serial.println("Could not read the BH1750");
  } else {
    document["luminousity"] = lux;  // Original spelling, kept for compatibility
  }
  network.publish(SENSOR_TOPIC, document);
}

void setup() {
  Serial.begin(115200);
  pinMode(GAS_ALARM_LED_PIN, OUTPUT);
  pinMode(GAS_OK_LED_PIN, OUTPUT);
  analogReadResolution(10);

  dht.begin();
  Wire.begin();
  lightMeterReady = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  network.begin(RESET_BUTTON_PIN);
}

void loop() {
  static uint32_t lastGasMs = 0;
  static uint32_t lastPublishMs = 0;
  static int gas = 0;

  network.loop();

  if (millis() - lastGasMs >= GAS_PERIOD_MS) {
    lastGasMs = millis();
    gas = readGas();
  }
  if (millis() - lastPublishMs >= PUBLISH_PERIOD_MS) {
    lastPublishMs = millis();
    publishReadings(gas);
  }
  delay(5);
}
