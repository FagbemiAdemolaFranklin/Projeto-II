// Copy this file to include/secrets.h and fill in your own values.
// secrets.h is ignored by Git. Never put real values in this example.
#pragma once

// Network the device opens so you can enter your Wi-Fi details.
#define SETUP_AP_SSID "ESP32-Setup"
#define SETUP_AP_PASSWORD "change-me-please"  // At least 8 characters

// MQTT broker used by Home Assistant. Leave the user empty for no login.
#define MQTT_HOST "192.168.1.10"
#define MQTT_PORT 1883
#define MQTT_USER "change-me"
#define MQTT_PASSWORD "change-me"
