/*
 * UV Sanitization Device — Firmware
 * Hardware: Arduino Uno + PIR motion sensor + 16x2 LCD (I2C) + RGB LED + UV relay
 *
 * Operation:
 *   1. User sets a sanitization start time via two push-buttons (hour / minute).
 *   2. At the scheduled time, the firmware checks the PIR sensor.
 *      - Motion detected → hold off; display warning; LED red.
 *      - No motion       → activate UV lamp relay; display "Sanitizing"; LED purple.
 *   3. UV lamp runs for DURATION minutes, then shuts off automatically.
 *   4. LCD shows real-time clock during standby and live timestamps on state changes.
 *
 * Pin assignments
 *   2  — PIR sensor (digital, HIGH = motion present)
 *   3  — Hour set button (INPUT_PULLUP, active LOW)
 *   4  — Minute set button (INPUT_PULLUP, active LOW)
 *   5  — UV lamp relay (active HIGH)
 *   9  — RGB LED red channel (PWM)
 *   10 — RGB LED green channel (PWM)
 *   11 — RGB LED blue channel (PWM)
 *   A4 — I2C SDA (LCD)
 *   A5 — I2C SCL (LCD)
 */

#include <Wire.h>           // I2C for LCD
#include <LiquidCrystal_I2C.h>
#include <TimeLib.h>        // Software clock (hour/minute/second)

// ── Pin definitions ─────────────────────────────────────────────────────────
const int SENSOR_PIN  = 2;   // PIR
const int HOUR_PIN    = 3;   // Hour button (INPUT_PULLUP)
const int MINUTE_PIN  = 4;   // Minute button (INPUT_PULLUP)
const int RELAY_PIN   = 5;   // UV lamp relay

const int LED_R       = 9;
const int LED_G       = 10;
const int LED_B       = 11;

// ── Tunable constants ────────────────────────────────────────────────────────
const int DURATION    = 10;  // Sanitization window length (minutes)

// ── Global state ─────────────────────────────────────────────────────────────
LiquidCrystal_I2C lcd(0x27, 16, 2);

int  setHour   = 0;
int  setMinute = 0;
int  state     = LOW;   // LOW = idle / no motion; HIGH = motion present

// ── Helper: set RGB LED color ────────────────────────────────────────────────
void setLED(int r, int g, int b) {
  analogWrite(LED_R, r);
  analogWrite(LED_G, g);
  analogWrite(LED_B, b);
}

// ── Helper: print zero-padded two-digit number on LCD ───────────────────────
void printPadded(int val) {
  if (val >= 0 && val <= 9) lcd.print(0);
  lcd.print(val);
}

// ── Helper: print current time on LCD row 1 ─────────────────────────────────
void printTime(int h, int m) {
  lcd.setCursor(0, 1);
  printPadded(h);
  lcd.print(":");
  printPadded(m);
}

// ── Blocking UI: let user set the hour and minute via buttons ────────────────
void setTimerTime() {
  // Hour adjustment loop
  while (digitalRead(HOUR_PIN) == LOW) {
    if (setHour >= 23) {
      setHour = 0;
    } else {
      setHour++;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Set Time");
    printTime(setHour, setMinute);
    delay(300);
  }

  // Minute adjustment loop
  while (digitalRead(MINUTE_PIN) == LOW) {
    if (setMinute >= 59) {
      setMinute = 0;
    } else {
      setMinute++;
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Set Time");
    printTime(setHour, setMinute);
    delay(300);
  }
}

// ── setup ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);

  pinMode(SENSOR_PIN, INPUT);
  pinMode(HOUR_PIN,   INPUT_PULLUP);
  pinMode(MINUTE_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN,  OUTPUT);

  digitalWrite(RELAY_PIN, LOW);   // ensure UV lamp starts OFF

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("UV Sanitizer");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(1500);

  // Set the initial time so TimeLib has a reference point
  setTime(0, 0, 0, 1, 1, 2020);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Set Time:");

  Serial.println("System ready. Waiting for scheduled time.");
}

// ── loop ─────────────────────────────────────────────────────────────────────
void loop() {
  // Allow user to update the scheduled time
  setTimerTime();

  // Current time from software clock
  float currentHour   = hour()   + (minute() / 60.0);
  float currentMinute = minute() + (second() / 60.0);

  int val = digitalRead(SENSOR_PIN);   // read PIR

  // Check if we are within the sanitization window
  if ((hour() == setHour) &&
      (currentMinute >= setMinute) &&
      (currentMinute <  setMinute + DURATION)) {

    if (val == HIGH) {
      // ── Motion detected during sanitization window ──────────────────────
      delay(100);
      if (state == LOW) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Motion detected!");
        printTime((int)currentHour, (int)currentMinute);
        setLED(0, 0, 0);                        // LED off while warning
        Serial.println("Motion detected!");
        state = HIGH;
        digitalWrite(RELAY_PIN, LOW);           // safety: UV off when motion present
      }
    } 
    else {
      // ── No motion: sanitize ──────────────────────────────────────────────
      delay(200);
      if (state == HIGH) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Sanitizing");
        printTime((int)currentHour, (int)currentMinute);
        setLED(255, 0, 255);                    // purple = active UV
        Serial.println("Motion stopped!");
        state = LOW;
        digitalWrite(RELAY_PIN, HIGH);          // activate UV lamp
      }
    }

  } 
  else {
    // ── Outside sanitization window ──────────────────────────────────────
    if (digitalRead(RELAY_PIN) == HIGH) {
      digitalWrite(RELAY_PIN, LOW);             // shut off UV lamp
      Serial.println("Sanitization cycle complete.");
    }

    setLED(0, 255, 0);   // green = standby

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Standby");
    printTime(hour(), minute());
    state = LOW;
  }

  delay(500);
}