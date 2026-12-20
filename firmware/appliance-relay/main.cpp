// Relay for switching an appliance, from a button or from Home Assistant.
// The button keeps working while the network is down, except during a
// connection attempt, which can take a few seconds.

#include <Arduino.h>
#include <DebouncedButton.h>
#include <DeviceNetwork.h>

#include "network_config.h"

constexpr int RESET_BUTTON_PIN = 5;
constexpr int RELAY_PIN = 22;          // HIGH switches the appliance on
constexpr int SWITCH_BUTTON_PIN = 27;  // Connects to GND, so LOW means pressed

const char* const COMMAND_TOPIC = "esp32/appliance/set";
const char* const STATE_TOPIC = "esp32/appliance/state";

DeviceNetwork network(networkConfig());
DebouncedButton button;
bool applianceOn = false;

void publishState() {
  StaticJsonDocument<64> document;
  document["appliance_state"] = applianceOn ? "ON" : "OFF";
  network.publish(STATE_TOPIC, document);
}

void setAppliance(bool on) {
  applianceOn = on;
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  publishState();
}

void handleCommand(const String& message) {
  if (message == "ON") {
    setAppliance(true);
  } else if (message == "OFF") {
    setAppliance(false);
  } else {
    Serial.println("Unknown command: " + message);
  }
}

void setup() {
  Serial.begin(115200);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(SWITCH_BUTTON_PIN, INPUT_PULLUP);

  network.onCommand(COMMAND_TOPIC, handleCommand);
  network.onMqttConnect(publishState);  // Covers changes made while offline
  network.begin(RESET_BUTTON_PIN);
}

void loop() {
  if (button.update(digitalRead(SWITCH_BUTTON_PIN) == LOW, millis())) setAppliance(!applianceOn);
  network.loop();
  delay(5);
}
