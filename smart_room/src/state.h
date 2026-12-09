// SHARED – the data contract between modules.
// Every struct has exactly one writer, named above it. Changes are reviewed by everyone.
#pragma once
#include <Arduino.h>

enum class ClimateMode : uint8_t { Idle, Heating, Cooling };
enum class AlarmState : uint8_t { Disarmed, Arming, Armed, EntryDelay, Triggered };
enum class SecCmd     : uint8_t { None, Arm, Disarm };
enum class Occupancy  : uint8_t { Clear, Occupied };
enum class Daypart    : uint8_t { Morning, Midday, Afternoon, Evening, Night };

// Writer: climate
struct ClimateState {
  float airTemp = NAN, humidity = NAN, wallTemp = NAN, feelsLike = NAN;
  bool windowOpen = false;
  ClimateMode mode = ClimateMode::Idle;
};

// Writer: ha
struct HaState {
  float outsideTemp = NAN;
  bool wifiConnected = false;
  bool connected = false;  // MQTT, i.e. Home Assistant
};

// Writer: lighting
struct LightState {
  float level = 0;             // LED brightness, % (0-100)
  float ambientLight = NAN;    // light sensor, 0 % = dark ... 100 % = bright
  bool motion = false;         // raw PIR: currently sees motion
  uint32_t lastMotionMs = 0;
  Occupancy occupancy = Occupancy::Clear;
};

// Writer: daytime
struct DaytimeState {
  uint8_t hour = 6;
  uint8_t minute = 0;
  Daypart daypart = Daypart::Morning;
  const char *daypartName = "Morning";
};

// Writers: ui and ha (user wishes; last write wins)
struct Settings {
  float targetFeelsLike = 24.0f;  // °C, 12-30
  float lightLevel = 0.0f;
  bool autoLightOn = true;  // UI menu toggle; off = lighting uses lightLevel
};

// Writer: ui. A new seq means a new request; security handles each seq once.
struct SecurityRequest {
  uint8_t seq = 0;
  SecCmd cmd = SecCmd::None;
  uint16_t pin = 0;
};

// Writer: security
struct SecurityState {
  AlarmState alarm = AlarmState::Disarmed;
  uint8_t handledSeq = 0;
  uint8_t secondsLeft = 0;
};

struct State {
  ClimateState climate;
  HaState ha;
  LightState light;
  DaytimeState daytime;
  Settings settings;
  SecurityRequest securityRequest;
  SecurityState security;
};

extern State state;
