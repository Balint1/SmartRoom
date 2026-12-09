// Alarm state machine, PIN check, 20 s exit/entry delay, alarm LED/buzzer.
// WRITES: state.security
// READS:  state.securityRequest, state.climate.windowOpen, state.light.motion
#pragma once

namespace security {
void begin();
void update();
}
