// SHARED – wiring only, no feature logic.
#include <Arduino.h>
#include "src/state.h"
#include "src/daytime/daytime.h"
#include "src/climate/climate.h"
#include "src/ha/ha.h"
#include "src/ui/ui.h"
#include "src/lighting/lighting.h"
#include "src/security/security.h"
#include "src/debug/debug.h"

State state;

void setup() {
  Serial.begin(115200);
  daytime::begin();
  climate::begin();
  ha::begin();
  ui::begin();
  lighting::begin();
  security::begin();
  debug::begin();
}

void loop() {
  daytime::update();
  climate::update();
  ha::update();
  ui::update();
  lighting::update();
  security::update();
  debug::update();
}
