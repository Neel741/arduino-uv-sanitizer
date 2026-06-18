# Arduino UV Sanitizer

Firmware for a scheduled UV sanitization device built on an Arduino Uno. The user sets a daily sanitization time via two push-buttons; at the scheduled time the device checks for occupancy via a PIR sensor and only activates the UV lamp when the space is clear.

## Hardware

| Component | Details |
|---|---|
| Microcontroller | Arduino Uno |
| UV lamp | Controlled via relay (active HIGH) |
| Occupancy sensor | PIR (digital, HIGH = motion present) |
| Display | 16×2 LCD over I2C (address 0x27) |
| Status LED | Common-cathode RGB LED (PWM) |
| Input | 2× momentary push-buttons (hour / minute, INPUT_PULLUP) |

### Pin Assignments

| Pin | Function |
|---|---|
| 2 | PIR sensor |
| 3 | Hour button |
| 4 | Minute button |
| 5 | UV relay |
| 9 / 10 / 11 | RGB LED (R / G / B) |
| A4 / A5 | I2C SDA / SCL (LCD) |

## Operation

1. On power-up the device initializes and prompts the user to set a start time.
2. Hour and minute buttons increment the scheduled time (wrapping at 23:59).
3. During standby the LCD shows the current time and the LED is **green**.
4. When the clock reaches the scheduled time:
   - **Motion detected** → UV relay stays off, LCD warns "Motion detected!", LED off.
   - **No motion** → UV relay activates, LCD shows "Sanitizing", LED turns **purple**.
5. After `DURATION` minutes (default: 10) the relay shuts off automatically and the device returns to standby.

## Dependencies

Install via Arduino Library Manager:

- `LiquidCrystal_I2C` by Frank de Brabander
- `Time` (TimeLib) by Michael Margolis / PaulStoffregen

## Build & Flash

Open `uv_sanitizer/uv_sanitizer.ino` in the Arduino IDE, select **Arduino Uno** as the board, and upload.

## Configuration

| Constant | File | Default | Description |
|---|---|---|---|
| `DURATION` | `uv_sanitizer.ino` | `10` | Sanitization window length (minutes) |
