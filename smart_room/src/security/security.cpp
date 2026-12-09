#include "security.h"
#include "../state.h"
#include "../pins.h"

namespace security {
namespace {
const uint16_t ALARM_CODE = 0000;            // hard-coded, used for arm and disarm
const unsigned long EXIT_DELAY_MS = 20000;   // after arming: time to leave the room
const unsigned long ENTRY_DELAY_MS = 20000;  // after detection: time to enter the code
const unsigned long BLINK_MS = 500;

unsigned long delayStart = 0;  // start of the current countdown (Arming or EntryDelay)
unsigned long lastBlink = 0;
bool ledOn = false;

// A new seq from ui/ha means "a PIN was entered". Handle each seq once.
void checkPin() {
  const SecurityRequest &req = state.securityRequest;
  if (req.seq == state.security.handledSeq) return;

  if (req.pin == ALARM_CODE) {  // a wrong PIN changes nothing
    if (req.cmd == SecCmd::Arm) {
      state.security.alarm = AlarmState::Arming;
      delayStart = millis();
    }
    if (req.cmd == SecCmd::Disarm) state.security.alarm = AlarmState::Disarmed;
  }
  state.security.handledSeq = req.seq;
}

// Countdown since delayStart: updates secondsLeft, returns true when the time is up.
bool timeUp(unsigned long delayMs) {
  unsigned long elapsed = millis() - delayStart;
  if (elapsed >= delayMs) return true;
  state.security.secondsLeft = (delayMs - elapsed + 999) / 1000;  // 20, 19, ... 1
  return false;
}
}  // namespace

void begin() {
  pinMode(PIN_ALARM_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
}

void update() {
  checkPin();
  AlarmState &alarm = state.security.alarm;

  if (alarm == AlarmState::Arming && timeUp(EXIT_DELAY_MS)) {
    alarm = AlarmState::Armed;
  }

  if (alarm == AlarmState::Armed && (state.climate.windowOpen || state.light.motion)) {
    alarm = AlarmState::EntryDelay;
    delayStart = millis();
  }

  if (alarm == AlarmState::EntryDelay && timeUp(ENTRY_DELAY_MS)) {
    alarm = AlarmState::Triggered;
  }

  // Triggered: LED blinks and the buzzer sounds until the correct code disarms.
  bool triggered = (alarm == AlarmState::Triggered);
  if (triggered && millis() - lastBlink >= BLINK_MS) {
    lastBlink = millis();
    ledOn = !ledOn;
  }
  if (!triggered) ledOn = false;
  digitalWrite(PIN_ALARM_LED, ledOn ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, triggered ? HIGH : LOW);
}
}  // namespace security
