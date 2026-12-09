# SmartRoom

A small smart room on an ESP32: it measures the room, switches heating/cooling,
dims the light, runs a simple alarm and shows up in Home Assistant by itself.

## Hardware and setup needed

- ESP32 DevKit V1
- 128x64 I2C OLED (SSD1306/SSD1315) and a rotary encoder with a button
- 2x DHT11 (room air + wall), a relay (fan), a reed switch (window)
- an LED, a light sensor, a PIR motion sensor, a buzzer
- Home Assistant on the same WiFi

Every pin is in [smart_room/src/pins.h](smart_room/src/pins.h).

## 1. Set up Home Assistant

1. **Settings → Add-ons → Add-on Store**: install and start **Mosquitto broker**.
2. **Settings → People → Users**: add a user for the ESP32, e.g. `smartroom`.
3. **Settings → Devices & Services**: add the **MQTT** integration if HA doesn't offer it already.

## 2. Add your WiFi and MQTT details

Copy `smart_room/src/ha/secrets.example.h` to `secrets.h` in the same folder and fill it in:
WiFi name and password, the HA address (`homeassistant.local` or its IP) and the user from step 1.
`secrets.h` is in `.gitignore`, so it never gets committed.

## 3. Upload

- **VS Code + PlatformIO:** open the `SmartRoom` folder and click **Upload** (→ at the bottom).
  Libraries install by themselves.
- **Arduino IDE:** open `smart_room/smart_room.ino`, install the libraries below with the
  Library Manager, pick the ESP32 board and upload.

Libraries: DHT sensor library, Adafruit Unified Sensor, RotaryEncoder (Matthias Hertel),
U8g2, home-assistant-integration (ArduinoHA).

Open the Serial Monitor at **115200**: at startup it checks the wiring, then prints every
value once a second.

## 4. Find it in Home Assistant

**Settings → Devices & Services → MQTT → SmartRoom.** All sensors show up there on their own:
temperatures, humidity, window, motion, light, plus a thermostat, an auto light switch and a
manual light slider. Put them on a dashboard and you're done.

Want the outside temperature on the ESP too? Send it from an HA automation with
`mqtt.publish` to the topic `smartroom/set/outside_temp`.

## Using it

Turn the knob to move in the menu, click to select:

- **Security:** enter the PIN (default `0000`) to arm or disarm. After arming you have 20 s to
  leave; if the window opens or motion is seen, you have 20 s to enter the PIN before the alarm goes off.
- **Climate:** set the "feels like" temperature you want.
- **Auto light:** on = the light follows motion, daylight and time of day; off = manual level from HA.

The clock is simulated and runs fast (one hour every 7.5 s), so you can watch a whole day in 3 minutes.

## How the code is built

`smart_room.ino` just calls `begin()` and `update()` of each module in `src/`
(`climate`, `lighting`, `security`, `ui`, `ha`, `daytime`, `debug`).
The modules don't call each other: they only read and write the shared `state`
([smart_room/src/state.h](smart_room/src/state.h)). No `delay()` in `update()`, timers use `millis()`.

The code also builds for an Arduino Uno (`pio run -e uno`), just without Home Assistant.
