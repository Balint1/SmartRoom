#include "ui.h"
#include <RotaryEncoder.h>
#include <U8g2lib.h>
#include "../state.h"
#include "../pins.h"

// Screen state machine.
// onTurn()/onClick() change things; the draw...() functions only paint.

namespace ui {
namespace {

// ---------- Hardware ----------

// TWO03: 2 steps per click, resting with both pins HIGH or both LOW. The library reads the pins
// in the opposite bit order to CLK/DT, so B goes first to keep clockwise = Right.
RotaryEncoder encoder(PIN_ENC_B, PIN_ENC_A, RotaryEncoder::LatchMode::TWO03);
long lastPosition = 0;

int lastBtn = HIGH;
unsigned long lastBtnChange = 0;
const unsigned long BTN_DEBOUNCE_MS = 50;

// Screen is mounted upside down, hence U8G2_R2. SSD1315 is SSD1306-compatible.
// ESP32 passes the I2C pins to Wire.begin(); on the Uno they are fixed and the library ignores them.
#if defined(ESP32)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R2, U8X8_PIN_NONE, PIN_DISPLAY_SCL, PIN_DISPLAY_SDA);  // full buffer
#else
U8G2_SSD1306_128X64_NONAME_1_HW_I2C display(U8G2_R2, U8X8_PIN_NONE, PIN_DISPLAY_SCL, PIN_DISPLAY_SDA);  // page mode, saves RAM
#endif

// ---------- Where we are ----------

enum class Screen { Menu, EnterPin, EditTarget };
enum MenuItem : uint8_t { SECURITY, CLIMATE, LIGHTING, ITEM_COUNT };

Screen screen = Screen::Menu;
uint8_t selected = SECURITY;  // which menu row has the frame

// EnterPin screen: 4 digits, entered one by one
const uint8_t PIN_LENGTH = 4;
uint8_t digits[PIN_LENGTH];
uint8_t pinPos = 0;               // which digit is being entered
SecCmd pinCmd = SecCmd::None;     // sent with the PIN: Arm or Disarm

bool needsRedraw = true;
unsigned long lastDraw = 0;
const unsigned long REFRESH_MS = 1000;  // redraw at least this often, so sensor values stay fresh

// Feels-like target. climate falls back to 24 outside 12-30.
const float TARGET_MIN = 12.0;
const float TARGET_MAX = 30.0;
const float TARGET_STEP = 0.5;

// ---------- Talking to security ----------

bool securityArmed() {
  return state.security.alarm != AlarmState::Disarmed;
}

// Increasing seq tells security "there is a new request" (see state.h).
// ui only sends the PIN; security checks if it is correct.
void sendSecurity(SecCmd cmd, uint16_t pin) {
  state.securityRequest.cmd = cmd;
  state.securityRequest.pin = pin;
  state.securityRequest.seq++;
}

// Starts the EnterPin screen: arm when idle, disarm otherwise.
void startPinEntry() {
  pinCmd = securityArmed() ? SecCmd::Disarm : SecCmd::Arm;
  for (uint8_t i = 0; i < PIN_LENGTH; i++) digits[i] = 0;
  pinPos = 0;
  screen = Screen::EnterPin;
}

// The digits as one number, e.g. 1,2,3,4 -> 1234.
uint16_t enteredPin() {
  uint16_t pin = 0;
  for (uint8_t i = 0; i < PIN_LENGTH; i++) pin = pin * 10 + digits[i];
  return pin;
}

// ---------- What the knob does on each screen ----------

// steps > 0: clockwise, steps < 0: counter-clockwise.
void onTurn(long steps) {
  switch (screen) {
    case Screen::Menu:
      // wraps around at both ends
      selected = (selected + ITEM_COUNT + steps % ITEM_COUNT) % ITEM_COUNT;
      break;

    case Screen::EnterPin:
      // 0-9, wraps around at both ends
      digits[pinPos] = (digits[pinPos] + 10 + steps % 10) % 10;
      break;

    case Screen::EditTarget: {
      float &target = state.settings.targetFeelsLike;
      target = constrain(target + steps * TARGET_STEP, TARGET_MIN, TARGET_MAX);
      break;
    }
  }
}

void onClick() {
  switch (screen) {
    case Screen::Menu:
      if (selected == SECURITY) {
        startPinEntry();
      } else if (selected == CLIMATE) {
        screen = Screen::EditTarget;
      } else if (selected == LIGHTING) {
        state.settings.autoLightOn = !state.settings.autoLightOn;
      }
      break;

    case Screen::EnterPin:
      pinPos++;
      if (pinPos == PIN_LENGTH) {  // last digit done: send it, a wrong PIN changes nothing
        sendSecurity(pinCmd, enteredPin());
        screen = Screen::Menu;
      }
      break;

    case Screen::EditTarget:
      screen = Screen::Menu;  // the new target is already saved in state.settings
      break;
  }
}

// ---------- Reading the encoder and the button ----------

void readEncoder() {
  encoder.tick();
  long position = encoder.getPosition();
  if (position == lastPosition) return;
  onTurn(position - lastPosition);
  lastPosition = position;
  needsRedraw = true;
}

// Button is active LOW (SW connects to GND when pressed).
void readButton() {
  int btn = digitalRead(PIN_ENC_BTN);
  if (btn == lastBtn || millis() - lastBtnChange < BTN_DEBOUNCE_MS) return;
  lastBtnChange = millis();
  lastBtn = btn;
  if (btn == LOW) {
    onClick();
    needsRedraw = true;
  }
}

// ---------- Drawing ----------

// Layout, in pixels. The normal font is 6x10.
const uint8_t LEFT = 4;
const uint8_t VALUE_X = 80;  // where the value column of the menu starts
const uint8_t ROW_TOP = 12;
const uint8_t ROW_PITCH = 13;
const uint8_t ROW_HEIGHT = 12;
const uint8_t BOTTOM_LINE = 62;

// Prints e.g. "23.5°C" at the cursor, or "--.-°C" when there is no reading yet.
void printTemp(float t) {
  if (isnan(t)) {
    display.print(F("--.-"));
  } else {
    display.print(t, 1);
  }
  // The fonts have no degree sign, so draw a small circle (a bit bigger for the big font).
  uint8_t r = display.getAscent() > 10 ? 2 : 1;
  uint8_t x = display.getCursorX() + r + 2;
  uint8_t y = display.getCursorY();
  display.drawCircle(x, y - display.getAscent() + r, r);
  display.setCursor(x + r + 2, y);
  display.print('C');
}

void drawTitle(const __FlashStringHelper *title) {
  display.setCursor(LEFT, 8);
  display.print(title);
  display.drawHLine(0, 10, display.getDisplayWidth());
}

// Part of the day and time, e.g. "Evening 18:42", right-aligned on the title line.
void drawClock() {
  char text[20];  // longest: "Afternoon 18:42"
  snprintf(text, sizeof(text), "%s %02d:%02d",
           state.daytime.daypartName, state.daytime.hour, state.daytime.minute);
  display.setCursor(display.getDisplayWidth() - LEFT - display.getStrWidth(text), 8);
  display.print(text);
}

// Draws the label of one menu row (with a frame if selected) and moves the cursor to the value column.
void startRow(uint8_t item, const __FlashStringHelper *label) {
  uint8_t y = ROW_TOP + item * ROW_PITCH;
  if (item == selected) display.drawFrame(0, y, display.getDisplayWidth(), ROW_HEIGHT);
  display.setCursor(LEFT, y + 9);
  display.print(label);
  display.setCursor(VALUE_X, y + 9);
}

// Value of the Security row (max 8 chars): Idle / Exit 15 (Arming) / Armed / Code 12 (EntryDelay) / ALARM
void drawAlarmState() {
  switch (state.security.alarm) {
    case AlarmState::Disarmed:  display.print(F("Idle"));      break;
    case AlarmState::Arming:    display.print(F("Exit "));     break;
    case AlarmState::Armed:     display.print(F("Armed"));     break;
    case AlarmState::EntryDelay: display.print(F("Code "));    break;
    case AlarmState::Triggered: display.print(F("ALARM"));     break;
  }
  if (state.security.alarm == AlarmState::Arming || state.security.alarm == AlarmState::EntryDelay) {
    display.print(state.security.secondsLeft);
  }
}

void drawMenu() {
  drawTitle(F("Menu"));
  drawClock();

  startRow(SECURITY, F("Security"));
  drawAlarmState();

  startRow(CLIMATE, F("Climate"));
  printTemp(state.settings.targetFeelsLike);

  startRow(LIGHTING, F("Auto light"));
  display.print(state.settings.autoLightOn ? F("ON") : F("OFF"));

  display.setCursor(LEFT, BOTTOM_LINE);
  display.print(F("Room temp: "));
  printTemp(state.climate.feelsLike);
}

// 4 digits in big font: entered ones are '*', the current one is shown in a frame.
void drawEnterPin() {
  drawTitle(pinCmd == SecCmd::Arm ? F("Security: arm") : F("Security: disarm"));

  display.setFont(u8g2_font_10x20_tr);
  for (uint8_t i = 0; i < PIN_LENGTH; i++) {
    uint8_t x = 24 + i * 22;
    display.setCursor(x, 40);
    if (i < pinPos) {
      display.print('*');
    } else if (i == pinPos) {
      display.print(digits[i]);
      display.drawFrame(x - 4, 22, 18, 22);
    } else {
      display.print('-');
    }
  }
  display.setFont(u8g2_font_6x10_tr);

  display.setCursor(LEFT, 62);
  display.print(F("Turn=0-9  Click=next"));
}

void drawEditTarget() {
  drawTitle(F("Climate: feels like"));

  display.setFont(u8g2_font_10x20_tr);
  display.setCursor(30, 38);
  printTemp(state.settings.targetFeelsLike);
  display.setFont(u8g2_font_6x10_tr);

  display.setCursor(LEFT, 52);
  display.print(F("Now:  "));
  printTemp(state.climate.feelsLike);
  display.setCursor(LEFT, 63);
  display.print(F("Click = done"));
}

void drawScreen() {
  switch (screen) {
    case Screen::Menu:       drawMenu();       break;
    case Screen::EnterPin:   drawEnterPin();   break;
    case Screen::EditTarget: drawEditTarget(); break;
  }
}
}  // namespace

void begin() {
  // The encoder library sets CLK/DT to INPUT_PULLUP itself. SW usually has no pull-up on the board.
  pinMode(PIN_ENC_BTN, INPUT_PULLUP);
  lastBtn = digitalRead(PIN_ENC_BTN);

  display.setI2CAddress(0x3C << 1);  // U8g2 takes the 8-bit address
  display.begin();
  display.setFont(u8g2_font_6x10_tr);
}

void update() {
  readEncoder();
  readButton();

  if (millis() - lastDraw >= REFRESH_MS) needsRedraw = true;
  if (!needsRedraw) return;
  needsRedraw = false;
  lastDraw = millis();

  display.firstPage();
  do {
    drawScreen();
  } while (display.nextPage());
}
}  // namespace ui
