#include "DeviceNetwork.h"

#include <Preferences.h>

#include "SetupPage.h"

namespace {
constexpr uint32_t RESET_HOLD_MS = 3000;
constexpr uint32_t SETUP_PAGE_AFTER_MS = 30000;  // Offline this long: open the setup page
constexpr uint32_t WIFI_RETRY_MS = 60000;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr uint16_t MQTT_BUFFER_BYTES = 512;
constexpr uint16_t MQTT_KEEP_ALIVE_S = 60;
constexpr uint16_t MQTT_TIMEOUT_S = 3;
const char* const PREFERENCES_NAMESPACE = "wifi";
}  // namespace

DeviceNetwork::DeviceNetwork(const NetworkConfig& config)
    : config_(config), mqtt_(wifiClient_), server_(80) {}

void DeviceNetwork::onCommand(const char* topic, MessageHandler handler) {
  commandTopic_ = topic;
  messageHandler_ = handler;
}

void DeviceNetwork::onMqttConnect(ConnectHandler handler) { connectHandler_ = handler; }

void DeviceNetwork::begin(int resetButtonPin) {
  clearWifiIfHeld(resetButtonPin);

  Preferences preferences;
  preferences.begin(PREFERENCES_NAMESPACE, false);
  ssid_ = preferences.getString("ssid", "");
  password_ = preferences.getString("password", "");
  preferences.end();

  mqtt_.setServer(config_.mqttHost, config_.mqttPort);
  mqtt_.setBufferSize(MQTT_BUFFER_BYTES);
  mqtt_.setKeepAlive(MQTT_KEEP_ALIVE_S);
  mqtt_.setSocketTimeout(MQTT_TIMEOUT_S);
  mqtt_.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
    if (!messageHandler_ || !commandTopic_ || strcmp(topic, commandTopic_) != 0) return;
    String message;
    message.reserve(length);
    for (unsigned int i = 0; i < length; i++) message += static_cast<char>(payload[i]);
    message.trim();
    message.toUpperCase();
    messageHandler_(message);
  });

  WiFi.persistent(false);  // Saved through Preferences instead
  lastOnlineMs_ = lastWifiAttemptMs_ = millis();
  if (ssid_.isEmpty()) {
    startSetupPage();
  } else {
    Serial.printf("Connecting to Wi-Fi \"%s\"\n", ssid_.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid_.c_str(), password_.c_str());
  }
}

void DeviceNetwork::loop() {
  if (setupPageActive_) server_.handleClient();
  maintainWifi();
  maintainMqtt();
}

bool DeviceNetwork::connected() { return WiFi.status() == WL_CONNECTED && mqtt_.connected(); }

bool DeviceNetwork::publish(const char* topic, const JsonDocument& document) {
  if (!connected()) return false;
  // A String grows to fit, so the message can't be cut off part-way.
  String payload;
  serializeJson(document, payload);
  const bool sent = mqtt_.publish(topic, payload.c_str());
  Serial.printf("%s %s: %s\n", sent ? "Published" : "Could not publish", topic, payload.c_str());
  return sent;
}

void DeviceNetwork::clearWifiIfHeld(int resetButtonPin) {
  pinMode(resetButtonPin, INPUT_PULLUP);
  delay(10);
  const uint32_t start = millis();
  while (digitalRead(resetButtonPin) == LOW) {
    if (millis() - start >= RESET_HOLD_MS) {
      Preferences preferences;
      preferences.begin(PREFERENCES_NAMESPACE, false);
      preferences.clear();
      preferences.end();
      Serial.println("Saved Wi-Fi cleared");
      return;
    }
    delay(10);
  }
}

void DeviceNetwork::startSetupPage() {
  // Keep station mode on when there is a saved network, so retries still work.
  WiFi.setAutoReconnect(false);
  WiFi.mode(ssid_.isEmpty() ? WIFI_AP : WIFI_AP_STA);
  WiFi.disconnect();
  if (!WiFi.softAP(config_.setupSsid, config_.setupPassword)) {
    Serial.println("Could not start the setup network. Is its password 8+ characters?");
  }
  if (!routesAdded_) {
    server_.on("/", HTTP_GET, [this]() { server_.send_P(200, "text/html", SETUP_PAGE); });
    server_.on("/wifi", HTTP_POST, [this]() { saveWifi(); });
    routesAdded_ = true;
  }
  server_.begin();
  setupPageActive_ = true;
  lastWifiAttemptMs_ = millis();
  Serial.printf("Setup page: join \"%s\" and open http://%s\n", config_.setupSsid,
                WiFi.softAPIP().toString().c_str());
}

void DeviceNetwork::stopSetupPage() {
  server_.stop();
  WiFi.softAPdisconnect(true);
  WiFi.setAutoReconnect(true);
  setupPageActive_ = false;
}

void DeviceNetwork::saveWifi() {
  const String ssid = server_.arg("ssid");
  if (ssid.isEmpty()) {
    server_.send(400, "text/plain", "Enter a network name.");
    return;
  }
  Preferences preferences;
  preferences.begin(PREFERENCES_NAMESPACE, false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", server_.arg("password"));
  preferences.end();
  server_.send(200, "text/plain", "Saved. The device is restarting.");
  delay(1000);
  ESP.restart();
}

void DeviceNetwork::maintainWifi() {
  const uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    lastOnlineMs_ = now;
    if (setupPageActive_) stopSetupPage();
    return;
  }
  if (!setupPageActive_) {
    if (now - lastOnlineMs_ >= SETUP_PAGE_AFTER_MS) startSetupPage();
    return;
  }
  // Retrying changes the radio channel, so wait until nobody is using the page.
  if (!ssid_.isEmpty() && WiFi.softAPgetStationNum() == 0 &&
      now - lastWifiAttemptMs_ >= WIFI_RETRY_MS) {
    lastWifiAttemptMs_ = now;
    WiFi.begin(ssid_.c_str(), password_.c_str());
  }
}

void DeviceNetwork::maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt_.loop()) return;

  const uint32_t now = millis();
  if (mqttAttempted_ && now - lastMqttAttemptMs_ < MQTT_RETRY_MS) return;
  mqttAttempted_ = true;

  const String clientId = "ESP32Client-" + WiFi.macAddress();
  const char* user = strlen(config_.mqttUser) ? config_.mqttUser : nullptr;
  if (mqtt_.connect(clientId.c_str(), user, user ? config_.mqttPassword : nullptr)) {
    Serial.println("Connected to MQTT");
    if (commandTopic_) mqtt_.subscribe(commandTopic_);
    if (connectHandler_) connectHandler_();
  } else {
    Serial.printf("MQTT connection failed (code %d), retrying\n", mqtt_.state());
  }
  lastMqttAttemptMs_ = millis();
}
