// Wi-Fi, the setup page and MQTT, shared by every device in this project.
//
// Nothing here waits for the network to come back: loop() retries in the
// background. A single MQTT connection attempt can still block for a few
// seconds, so time-critical work (such as limit switches) needs its own task.
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include <WiFi.h>

#include <functional>

struct NetworkConfig {
  const char* setupSsid;
  const char* setupPassword;  // At least 8 characters (WPA2)
  const char* mqttHost;
  uint16_t mqttPort;
  const char* mqttUser;
  const char* mqttPassword;
};

class DeviceNetwork {
 public:
  using MessageHandler = std::function<void(const String& message)>;
  using ConnectHandler = std::function<void()>;

  explicit DeviceNetwork(const NetworkConfig& config);

  // Optional, call before begin().
  void onCommand(const char* topic, MessageHandler handler);
  void onMqttConnect(ConnectHandler handler);

  // Holding the reset button for 3 s at power-up clears the saved Wi-Fi.
  void begin(int resetButtonPin);
  void loop();

  bool connected();
  bool publish(const char* topic, const JsonDocument& document);

 private:
  void clearWifiIfHeld(int resetButtonPin);
  void startSetupPage();
  void stopSetupPage();
  void saveWifi();
  void maintainWifi();
  void maintainMqtt();

  NetworkConfig config_;
  WiFiClient wifiClient_;
  PubSubClient mqtt_;
  WebServer server_;

  const char* commandTopic_ = nullptr;
  MessageHandler messageHandler_;
  ConnectHandler connectHandler_;

  String ssid_;
  String password_;
  bool setupPageActive_ = false;
  bool routesAdded_ = false;
  uint32_t lastOnlineMs_ = 0;
  uint32_t lastWifiAttemptMs_ = 0;
  uint32_t lastMqttAttemptMs_ = 0;
  bool mqttAttempted_ = false;
};
