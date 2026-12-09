#include "lighting.h"
#include "../state.h"
#include "../pins.h"

namespace lighting {
namespace {

// ---------- Settings ----------

const unsigned long PIR_WARMUP_MS = 6000;
const unsigned long CLEAR_AFTER_MS = 15000;

const float DARK_PCT = 70;    // below this the light may switch on
const float BRIGHT_PCT = 80;  // above this the light switches off

const unsigned long LIGHT_SAMPLE_MS = 100;
const float LIGHT_SMOOTHING = 0.1;

#if defined(ESP32)
const float ADC_MAX = 4095;
#else
const float ADC_MAX = 1023;
#endif

uint8_t daypartBrightness(Daypart part) {
  switch (part) {
    case Daypart::Morning:   return 60;
    case Daypart::Midday:    return 100;
    case Daypart::Afternoon: return 80;
    case Daypart::Evening:   return 50;
    case Daypart::Night:     return 15;
  }
  return 0;
}

// ---------- Sensors ----------

void readLightSensor() {
  static unsigned long lastSample = 0;
  if (millis() - lastSample < LIGHT_SAMPLE_MS) return;
  lastSample = millis();

  // 100 - so brighter means higher value 
  float reading = 100 - analogRead(PIN_LIGHT_SENSOR) / ADC_MAX * 100;

  float &average = state.light.ambientLight;
  if (isnan(average)) {
    average = reading;
  } else {
    average += (reading - average) * LIGHT_SMOOTHING;
  }
}

// The PIR gives short pulses with ~2.5 s gaps, so Occupied lasts until CLEAR_AFTER_MS without motion.
void readMotion() {
  if (millis() < PIR_WARMUP_MS) return;

  state.light.motion = digitalRead(PIN_PIR) == HIGH;
  if (state.light.motion) {
    state.light.lastMotionMs = millis();
    state.light.occupancy = Occupancy::Occupied;
  } else if (millis() - state.light.lastMotionMs >= CLEAR_AFTER_MS) {
    state.light.occupancy = Occupancy::Clear;
  }
}

// ---------- Rules ----------

uint8_t decideBrightness() {
  // 1. Manual mode
  if (!state.settings.autoLightOn) return constrain(state.settings.lightLevel, 0, 100);

  // 2. Nobody in the room
  if (state.light.occupancy == Occupancy::Clear) return 0;

  // 3. Daylight; between the two thresholds it stays as it is
  float ambient = state.light.ambientLight;
  bool isOn = state.light.level > 0;
  if (ambient > BRIGHT_PCT) return 0;
  if (!isOn && ambient >= DARK_PCT) return 0;

  // 4. Brightness of the part of the day
  return daypartBrightness(state.daytime.daypart);
}

// ---------- Output ----------

void setLight(uint8_t percent) {
  analogWrite(PIN_LIGHT_PWM, percent * 255 / 100);
  state.light.level = percent;
}
}

void begin() {
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LIGHT_PWM, OUTPUT);
  setLight(0);
}

void update() {
  readLightSensor();
  readMotion();
  setLight(decideBrightness());
}
}
