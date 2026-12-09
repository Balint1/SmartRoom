#include "climate.h"
#include <DHT.h>
#include "../state.h"
#include "../pins.h"

namespace climate {
namespace {
DHT dhtRoom(PIN_DHT_ROOM, DHT11);
DHT dhtWall(PIN_DHT_WALL, DHT11);
unsigned long lastRead = 0;
const unsigned long READ_INTERVAL_MS = 2000;  // DHT11 needs ~1-2 s between readings
const float WALL_FACTOR = 0.5;  // share of the surroundings the wall makes up (0..1)

// Simplified Steadman (1984) indoor apparent temperature, °C.
float feelsLike(float tAir, float rh, float tWall, float F) {
  float tr = F * tWall + (1.0 - F) * tAir;  // mean radiant temperature
  float to = 0.5 * (tAir + tr);              // operative temperature (still air, v < 0.2 m/s)
  float e = rh / 100.0 * 0.6105 * exp(17.27 * tAir / (237.7 + tAir));  // vapour pressure, kPa
  return -1.3 + 0.92 * to + 2.2 * e;
}

const float HYSTERESIS = 0.5;     // °C: heat/cool half a degree past the target
const float SWITCH_MARGIN = 2.0;  // °C: to start the opposite of the last run it must be this far off

ClimateMode lastRun = ClimateMode::Idle;
float lastTarget = NAN;

// Sets state.climate.mode and switches the fan relay.
void controlClimate() {
  float target = state.settings.targetFeelsLike;
  ClimateMode &mode = state.climate.mode;

  // New target (or first run after start): forget the past, start again from Idle.
  // Then it only heats/cools if it is more than half a degree away from the new target.
  if (lastTarget != target) {
    lastRun = ClimateMode::Idle;
    mode = ClimateMode::Idle;
  }
  lastTarget = target;

  if (!(target >= 12 && target <= 30)) target = 24;  // invalid target: fall back to 24

  float now = state.climate.feelsLike;

  // Starting the opposite of the last run needs a bigger gap (SWITCH_MARGIN), so it does not flip back and forth.
  float heatBelow = target - (lastRun == ClimateMode::Cooling ? SWITCH_MARGIN : HYSTERESIS);
  float coolAbove = target + (lastRun == ClimateMode::Heating ? SWITCH_MARGIN : HYSTERESIS);

  if (state.climate.windowOpen) {
    mode = ClimateMode::Idle;
  } else if (mode == ClimateMode::Heating) {
    if (now >= target + HYSTERESIS) mode = ClimateMode::Idle;
  } else if (mode == ClimateMode::Cooling) {
    if (now <= target - HYSTERESIS) mode = ClimateMode::Idle;
  } else {
    if (now < heatBelow) mode = ClimateMode::Heating;
    else if (now > coolAbove) mode = ClimateMode::Cooling;
  }

  if (mode != ClimateMode::Idle) lastRun = mode;

  //Simulate turning on heating / cooling
  switch (mode)
  {
    case ClimateMode::Cooling:
    digitalWrite(PIN_FAN_RELAY, HIGH); 
    break;
    case ClimateMode::Heating:
    digitalWrite(PIN_FAN_RELAY, HIGH); 
    break;
  default:
    digitalWrite(PIN_FAN_RELAY, LOW); 
    break;
  }
}
}  // namespace

void begin() {
  dhtRoom.begin();
  dhtWall.begin();
  pinMode(PIN_WINDOW_REED, INPUT_PULLUP);  // magnet near = LOW, magnet away = HIGH
  pinMode(PIN_FAN_RELAY, OUTPUT);
  digitalWrite(PIN_FAN_RELAY, LOW);  // fan off at start
}

void update() {
  // Reversed for easier testing: magnet near = window open, magnet away = closed.
  state.climate.windowOpen = digitalRead(PIN_WINDOW_REED) != HIGH;

  if (millis() - lastRead < READ_INTERVAL_MS) return;
  lastRead = millis();

  float humidity = dhtRoom.readHumidity();
  float temperature = dhtRoom.readTemperature();
  float wallTemp = dhtWall.readTemperature();
  if (isnan(wallTemp)) {
    state.climate.wallTemp = temperature - 4;  // no wall sensor: estimate
  } else {
    state.climate.wallTemp = wallTemp;
  }

  if (isnan(humidity) || isnan(temperature)) return;  // no reading: keep the previous values

  state.climate.airTemp = temperature;
  state.climate.humidity = humidity;

  // No wall reading yet: assume the wall is as warm as the air
  float wall = isnan(state.climate.wallTemp) ? temperature : state.climate.wallTemp;
  state.climate.feelsLike = feelsLike(temperature, humidity, wall, WALL_FACTOR);

  controlClimate();
}
}
