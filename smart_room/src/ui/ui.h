// WRITES: state.settings (targetFeelsLike, autoLightOn), state.securityRequest
// READS:  state.climate, state.security, state.daytime
#pragma once

namespace ui {
void begin();
void update();
}
