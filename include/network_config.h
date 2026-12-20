#pragma once

#include <DeviceNetwork.h>

#if !__has_include("secrets.h")
#error "Copy include/secrets.example.h to include/secrets.h and fill it in"
#endif
#include "secrets.h"

inline NetworkConfig networkConfig() {
  return {SETUP_AP_SSID, SETUP_AP_PASSWORD, MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASSWORD};
}
