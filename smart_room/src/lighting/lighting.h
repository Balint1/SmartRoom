// WRITES: state.light
// READS:  state.settings.autoLightOn, state.settings.lightLevel, state.daytime
#pragma once

namespace lighting {
void begin();
void update();
}
