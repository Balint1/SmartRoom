// Serial debug output: wiring check at startup, then the status of every module once a second.
// READS: everything
#pragma once

namespace debug {
void begin();  // call last in setup(), after the display is started
void update();
}
