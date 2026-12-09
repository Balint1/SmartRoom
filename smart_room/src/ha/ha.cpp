// Home Assistant link with the ArduinoHA library.

#include "ha.h"
#include "../state.h"
#include "../pins.h"

// ESP32 only: keep all code inside #if defined(ESP32).
#if defined(ESP32)
#include <WiFi.h>
#include <ArduinoHA.h>
#include "secrets.h"  // copy secrets.example.h to secrets.h and fill it in
#endif

namespace ha {
#if defined(ESP32)
namespace {

const unsigned long UPDATE_MS = 500;  // copy the state to the entities this often
const char *const OUTSIDE_TEMP_TOPIC = "smartroom/set/outside_temp";

// What the thermostat card shows, same order as ClimateMode in state.h
const HAHVAC::Action ACTIONS[] = {HAHVAC::IdleAction, HAHVAC::HeatingAction, HAHVAC::CoolingAction};

WiFiClient wifiClient;
HADevice device;
HAMqtt mqtt(wifiClient, device, 20);  // 20 = max number of entities

// ---------- Entities (the id is the first argument) ----------

HASensorNumber airTemp("air_temp", HASensorNumber::PrecisionP1);
HASensorNumber humidity("humidity");
HASensorNumber wallTemp("wall_temp", HASensorNumber::PrecisionP1);
HASensorNumber feelsLike("feels_like", HASensorNumber::PrecisionP1);
HASensorNumber ambientLight("ambient_light");
HASensorNumber lightLevel("light_level");
HASensor daypart("daypart");

HABinarySensor window("window");
HABinarySensor motion("motion");
HABinarySensor occupancy("occupancy");

// Thermostat card: shows feels-like, the target (settable) and heating/cooling/idle.
HAHVAC thermostat("thermostat", HAHVAC::TargetTemperatureFeature | HAHVAC::ActionFeature | HAHVAC::ModesFeature);
HANumber manualLight("manual_light");
HASwitch autoLight("auto_light");

unsigned long lastUpdate = 0;

// ---------- Commands from HA ----------

void onTarget(HANumeric temperature, HAHVAC *sender) {
  state.settings.targetFeelsLike = constrain(temperature.toFloat(), 12, 30);
  sender->setTargetTemperature(state.settings.targetFeelsLike);  // tell HA the new value
}

void onManualLight(HANumeric number, HANumber *sender) {
  state.settings.lightLevel = constrain(number.toFloat(), 0, 100);
  sender->setState(state.settings.lightLevel);
}

void onAutoLight(bool on, HASwitch *sender) {
  state.settings.autoLightOn = on;
  sender->setState(on);
}

void onMessage(const char *topic, const uint8_t *payload, uint16_t length) {
  if (strcmp(topic, OUTSIDE_TEMP_TOPIC) != 0) return;
  char text[16];
  length = min(length, (uint16_t)(sizeof(text) - 1));
  memcpy(text, payload, length);
  text[length] = '\0';
  state.ha.outsideTemp = atof(text);
}

void onConnected() {
  mqtt.subscribe(OUTSIDE_TEMP_TOPIC);
}

// ---------- Setup of the entities ----------

void setUpEntities() {
  airTemp.setName("Air temperature");    airTemp.setUnitOfMeasurement("°C");   airTemp.setDeviceClass("temperature");
  humidity.setName("Humidity");          humidity.setUnitOfMeasurement("%");   humidity.setDeviceClass("humidity");
  wallTemp.setName("Wall temperature");  wallTemp.setUnitOfMeasurement("°C");  wallTemp.setDeviceClass("temperature");
  feelsLike.setName("Feels like");       feelsLike.setUnitOfMeasurement("°C"); feelsLike.setDeviceClass("temperature");
  ambientLight.setName("Ambient light"); ambientLight.setUnitOfMeasurement("%");
  lightLevel.setName("Light level");     lightLevel.setUnitOfMeasurement("%");
  daypart.setName("Part of the day");

  window.setName("Window");       window.setDeviceClass("window");
  motion.setName("Motion");       motion.setDeviceClass("motion");
  occupancy.setName("Occupancy"); occupancy.setDeviceClass("occupancy");

  thermostat.setName("Thermostat");
  thermostat.setTemperatureUnit(HAHVAC::CelsiusUnit);
  thermostat.setMinTemp(12);
  thermostat.setMaxTemp(30);
  thermostat.setTempStep(0.5);
  thermostat.setModes(HAHVAC::AutoMode);  // only one mode: it decides heating/cooling by itself
  thermostat.setCurrentMode(HAHVAC::AutoMode);
  thermostat.onTargetTemperatureCommand(onTarget);

  manualLight.setName("Manual light level");
  manualLight.setMin(0);
  manualLight.setMax(100);
  manualLight.setUnitOfMeasurement("%");
  manualLight.onCommand(onManualLight);

  autoLight.setName("Auto light");
  autoLight.onCommand(onAutoLight);
}

// Copies the state to the entities. The library only sends the values that changed.
void updateEntities() {
  if (!isnan(state.climate.airTemp)) airTemp.setValue(state.climate.airTemp);
  if (!isnan(state.climate.humidity)) humidity.setValue(state.climate.humidity);
  if (!isnan(state.climate.wallTemp)) wallTemp.setValue(state.climate.wallTemp);
  if (!isnan(state.climate.feelsLike)) feelsLike.setValue(state.climate.feelsLike);
  if (!isnan(state.light.ambientLight)) ambientLight.setValue(state.light.ambientLight);
  lightLevel.setValue(state.light.level);
  if (!isnan(state.climate.feelsLike)) thermostat.setCurrentTemperature(state.climate.feelsLike);
  thermostat.setAction(ACTIONS[(int)state.climate.mode]);
  daypart.setValue(state.daytime.daypartName);

  window.setState(state.climate.windowOpen);
  motion.setState(state.light.motion);
  occupancy.setState(state.light.occupancy == Occupancy::Occupied);

  // Settings can also change from the ui, so send them back too.
  thermostat.setTargetTemperature(state.settings.targetFeelsLike);
  manualLight.setState(state.settings.lightLevel);
  autoLight.setState(state.settings.autoLightOn);
}

}  // namespace
#endif

void begin() {
#if defined(ESP32)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);  // connects in the background and reconnects by itself

  byte mac[6];
  WiFi.macAddress(mac);
  device.setUniqueId(mac, sizeof(mac));
  device.setName("SmartRoom");
  device.setModel("ESP32 DevKit V1");
  device.enableSharedAvailability();  // HA shows the entities as unavailable when the ESP is off
  device.enableLastWill();

  setUpEntities();
  mqtt.onMessage(onMessage);
  mqtt.onConnected(onConnected);
  mqtt.begin(MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASS);
#endif
}

void update() {
#if defined(ESP32)
  mqtt.loop();  // connects, reconnects, sends discovery and receives the commands
  state.ha.wifiConnected = WiFi.status() == WL_CONNECTED;
  state.ha.connected = mqtt.isConnected();

  if (millis() - lastUpdate < UPDATE_MS) return;
  lastUpdate = millis();
  updateEntities();
#endif
}
}  // namespace ha
