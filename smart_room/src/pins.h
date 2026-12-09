// SHARED – every pin assignment lives here. Never hard-code pins in a module.
// One block per board: modules only use the names, so the same code runs on both.
#pragma once
#include <Arduino.h>

#if defined(ESP32)
// ---------- ESP32 DevKit V1 (final product) – 3.3 V logic ----------
// Free: 14, 32, 33 (ADC1), 35 (ADC1, input-only)
// Avoid: 0, 2, 5, 12, 15 (boot strapping), 6-11 (flash). GPIO2 = onboard LED.
// Analog inputs must use ADC1 (32-39): ADC2 stops working while WiFi is on.

// UI
const uint8_t PIN_ENC_A   = 16;  // rotary encoder A (any ESP32 GPIO can interrupt)
const uint8_t PIN_ENC_B   = 17;  // rotary encoder B
const uint8_t PIN_ENC_BTN = 18;  // encoder push button
const uint8_t PIN_DISPLAY_SDA = 21;  // OLED I2C data (Wire default)
const uint8_t PIN_DISPLAY_SCL = 22;  // OLED I2C clock (Wire default)

// Climate
const uint8_t PIN_DHT_ROOM   = 4;   // DHT11 room air temp/humidity (data, D4)
const uint8_t PIN_DHT_WALL   = 13;  // DHT11 on the wall, wall temp
const uint8_t PIN_FAN_RELAY  = 23;  // fan relay (heating or cooling)
const uint8_t PIN_WINDOW_REED = 27; // window reed switch (INPUT_PULLUP)

// Lighting
const uint8_t PIN_LIGHT_PWM    = 26;  // single LED, dimmed with analogWrite
const uint8_t PIN_LIGHT_SENSOR = 34;  // ambient light sensor (ADC1, input-only)
const uint8_t PIN_PIR          = 19;  // PIR motion sensor (output is 3.3 V – safe)

// Security
const uint8_t PIN_BUZZER      = 25;  // alarm buzzer
const uint8_t PIN_ALARM_LED   = 2;   // onboard blue LED, blinks when the alarm is triggered

#else
// ---------- Arduino Uno (teammates' dev boards) – 5 V logic ----------
// Free: 5, 10, 11 (PWM), A3. D0/D1 are Serial (USB).

// UI
const uint8_t PIN_ENC_A   = 2;  // rotary encoder A (D2/D3 are the only interrupt pins)
const uint8_t PIN_ENC_B   = 3;  // rotary encoder B
const uint8_t PIN_ENC_BTN = 4;  // encoder push button
const uint8_t PIN_DISPLAY_SDA = A4;  // OLED I2C data (fixed by the Uno hardware)
const uint8_t PIN_DISPLAY_SCL = A5;  // OLED I2C clock (fixed by the Uno hardware)

// Climate
const uint8_t PIN_DHT_ROOM   = 7;   // DHT11 room air temp/humidity
const uint8_t PIN_DHT_WALL   = 8;   // DHT11 on the wall, wall temp
const uint8_t PIN_FAN_RELAY  = 12;  // fan relay (heating or cooling)
const uint8_t PIN_WINDOW_REED = A1; // window reed switch (INPUT_PULLUP)

// Lighting
const uint8_t PIN_LIGHT_PWM    = 9;   // single LED, dimmed with PWM
const uint8_t PIN_LIGHT_SENSOR = A0;  // ambient light sensor
const uint8_t PIN_PIR          = A2;  // PIR motion sensor

// Security
const uint8_t PIN_BUZZER      = 6;   // alarm buzzer
const uint8_t PIN_ALARM_LED   = 13;  // onboard LED, blinks when the alarm is triggered
#endif
