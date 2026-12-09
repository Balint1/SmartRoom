#include "daytime.h"
#include "../state.h"

namespace daytime {
namespace {

// Simulated day: one minute every 125 ms, so one hour every 7.5 s.
const unsigned long SIM_MINUTE_MS = 125;
const unsigned long SIM_START_MINUTE = 6 * 60;  // 06:00
const unsigned long MINUTES_PER_DAY = 24 * 60;

struct DaypartStart {
  uint8_t hour;
  Daypart daypart;
  const char *name;
};

const DaypartStart DAYPARTS[] = {
  { 6, Daypart::Morning,   "Morning"},
  { 9, Daypart::Midday,    "Midday"},
  {15, Daypart::Afternoon, "Afternoon"},
  {18, Daypart::Evening,   "Evening"},
  {22, Daypart::Night,     "Night"},
};
const uint8_t DAYPART_COUNT = sizeof(DAYPARTS) / sizeof(DAYPARTS[0]);

const DaypartStart &currentDaypart(uint8_t hour) {
  uint8_t found = DAYPART_COUNT - 1;
  for (uint8_t i = 0; i < DAYPART_COUNT; i++) {
    if (hour >= DAYPARTS[i].hour) found = i;
  }
  return DAYPARTS[found];
}

}

void begin() {
  update();
}

void update() {
  unsigned long minuteOfDay = (SIM_START_MINUTE + millis() / SIM_MINUTE_MS) % MINUTES_PER_DAY;
  state.daytime.hour = minuteOfDay / 60;
  state.daytime.minute = minuteOfDay % 60;

  const DaypartStart &part = currentDaypart(state.daytime.hour);
  state.daytime.daypart = part.daypart;
  state.daytime.daypartName = part.name;
}
} 
