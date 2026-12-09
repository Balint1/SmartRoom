// Copy this file to secrets.h (same folder) and fill in your own values.
// secrets.h is in .gitignore, so your passwords never get committed.
#pragma once

#define WIFI_SSID "your-wifi-name"
#define WIFI_PASS "your-wifi-password"

#define MQTT_HOST "192.168.0.100"  // the Home Assistant Pi
#define MQTT_PORT 1883
#define MQTT_USER "smartroom"      // the HA user made for the ESP32
#define MQTT_PASS "your-mqtt-password"
