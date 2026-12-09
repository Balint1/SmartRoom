#include "debug.h"
#include <Wire.h>
#include <DHT.h>
#include "../state.h"
#include "../pins.h"

namespace debug {
namespace {

// Same order as the enums in state.h
const char *const MODE_NAMES[] = {"Idle", "Heating", "Cooling"};
const char *const ALARM_NAMES[] = {"Disarmed", "Arming", "Armed", "EntryDelay", "Triggered"};

// Prints e.g. "Room DHT11 (pin 4): OK"
void check(const __FlashStringHelper *name, uint8_t pin, bool ok) {
  Serial.print(name);
  Serial.print(F(" (pin "));
  Serial.print(pin);
  Serial.println(ok ? F("): OK") : F("): NOT FOUND"));
}

bool dhtFound(uint8_t pin) {
  DHT dht(pin, DHT11);
  dht.begin();
  return !isnan(dht.readTemperature());
}

}  // namespace

void begin() {
  delay(1000);  // DHT11 needs about 1 s after power-on

  Wire.beginTransmission(0x3C);  // OLED I2C address
  bool oledFound = Wire.endTransmission() == 0;

  Serial.println(F("--- Wiring check ---"));
  check(F("OLED SDA"), PIN_DISPLAY_SDA, oledFound);
  check(F("Room DHT11"), PIN_DHT_ROOM, dhtFound(PIN_DHT_ROOM));
  check(F("Wall DHT11"), PIN_DHT_WALL, dhtFound(PIN_DHT_WALL));
}

void update() {
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 1000) return;
  lastPrint = millis();

  Serial.print(F("Time      "));
  Serial.print(state.daytime.hour);
  Serial.print(':');
  if (state.daytime.minute < 10) Serial.print('0');
  Serial.print(state.daytime.minute);
  Serial.print(' ');
  Serial.println(state.daytime.daypartName);

  Serial.print(F("Climate   air "));  Serial.print(state.climate.airTemp, 1);
  Serial.print(F("  hum "));          Serial.print(state.climate.humidity, 0);
  Serial.print(F("  wall "));         Serial.print(state.climate.wallTemp, 1);
  Serial.print(F("  feels "));        Serial.print(state.climate.feelsLike, 1);
  Serial.print(F("  target "));       Serial.print(state.settings.targetFeelsLike, 1);
  Serial.print(F("  window "));       Serial.print(state.climate.windowOpen ? F("open") : F("closed"));
  Serial.print(F("  -> "));           Serial.println(MODE_NAMES[(int)state.climate.mode]);

  Serial.print(F("Light     ambient "));  Serial.print(state.light.ambientLight, 0);
  Serial.print(F("  motion "));           Serial.print(state.light.motion ? F("yes") : F("no"));
  Serial.print(F("  occupied "));         Serial.print(state.light.occupancy == Occupancy::Occupied ? F("yes") : F("no"));
  Serial.print(F("  LED "));              Serial.print(state.light.level, 0);
  Serial.print(F("  auto "));             Serial.println(state.settings.autoLightOn ? F("on") : F("off"));

  Serial.print(F("Security  "));  Serial.println(ALARM_NAMES[(int)state.security.alarm]);

  Serial.print(F("HA        wifi "));       Serial.print(state.ha.wifiConnected ? F("yes") : F("no"));
  Serial.print(F("  connected "));          Serial.print(state.ha.connected ? F("yes") : F("no"));
  Serial.print(F("  outside "));            Serial.println(state.ha.outsideTemp, 1);

  Serial.println();
}
}  // namespace debug
