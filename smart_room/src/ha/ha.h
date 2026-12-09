// Home Assistant link over WiFi/MQTT, ESP32 only.
// WRITES: state.ha, state.settings
// READS:  everything (to publish it)
#pragma once

namespace ha {
void begin();
void update();
}
