/*
 * Water Level Indicator with Automatic Pump Control
 * Board  : Arduino Uno
 * Author : Karan K
 *
 * - HC-SR04 ultrasonic sensor at the top of the tank measures the water level
 * - 16x2 I2C LCD shows level % and pump status
 * - 4 LEDs show 25 / 50 / 75 / 100 %
 * - Relay switches the pump ON at low level and OFF when nearly full
 * - Safety: pump stops on sensor error, or if the level does not rise
 *   while pumping (dry-run protection)
 *
 * Library: "LiquidCrystal I2C" by Frank de Brabander (Library Manager)
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- Pins ----------------
const uint8_t TRIG_PIN   = 9;
const uint8_t ECHO_PIN   = 10;
const uint8_t RELAY_PIN  = 7;
const uint8_t BUZZER_PIN = 8;
const uint8_t LED_PINS[4] = {3, 4, 5, 6};   // 25%, 50%, 75%, 100%

// ---------------- Tank settings (cm) ----------------
const float TANK_DEPTH_CM   = 100.0;  // sensor to tank bottom
const float FULL_GAP_CM     = 5.0;    // sensor to water surface when "full"

// ---------------- Pump control ----------------
const int  PUMP_ON_LEVEL   = 20;   // % - start pump at or below
const int  PUMP_OFF_LEVEL  = 90;   // % - stop pump at or above
const bool RELAY_ACTIVE_LOW = true; // most blue relay modules switch on LOW
const unsigned long DRY_RUN_CHECK_MS = 10UL * 60UL * 1000UL; // 10 min
const int  DRY_RUN_MIN_RISE = 5;   // % rise expected within check time

LiquidCrystal_I2C lcd(0x27, 16, 2);  // try 0x3F if the screen stays blank

bool pumpOn = false;
bool pumpLockout = false;          // set by dry-run protection
unsigned long pumpCheckStart = 0;
int  levelAtCheckStart = 0;
unsigned long lastBeep = 0;

void setPump(bool on) {
  pumpOn = on;
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
  if (on) { pumpCheckStart = millis(); }
}

// One distance reading in cm, or -1 if no echo
float readDistanceOnce() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (us == 0) return -1;
  return us * 0.0343 / 2.0;
}

// Median of 5 readings removes ripples and stray echoes
float readDistance() {
  float v[5]; uint8_t n = 0;
  for (uint8_t i = 0; i < 5; i++) {
    float d = readDistanceOnce();
    if (d > 0) v[n++] = d;
    delay(30);
  }
  if (n < 3) return -1;
  for (uint8_t i = 1; i < n; i++)       // insertion sort
    for (uint8_t j = i; j > 0 && v[j] < v[j - 1]; j--) { float t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
  return v[n / 2];
}

int distanceToPercent(float d) {
  float pct = (TANK_DEPTH_CM - d) * 100.0 / (TANK_DEPTH_CM - FULL_GAP_CM);
  return constrain((int)(pct + 0.5), 0, 100);
}

void showLeds(int level) {
  for (uint8_t i = 0; i < 4; i++) digitalWrite(LED_PINS[i], level >= (i + 1) * 25 - 5);
}

void showLcd(int level, bool sensorOk) {
  lcd.setCursor(0, 0);
  if (!sensorOk) {
    lcd.print("SENSOR ERROR    ");
  } else {
    char line[17];
    snprintf(line, sizeof(line), "Lvl:%3d%% P:%-4s ", level,
             pumpLockout ? "LOCK" : (pumpOn ? "ON" : "OFF"));
    lcd.print(line);
  }
  lcd.setCursor(0, 1);
  int bars = sensorOk ? (level * 16 + 50) / 100 : 0;
  for (uint8_t i = 0; i < 16; i++) lcd.write(i < bars ? (uint8_t)255 : ' ');
}

void beep(unsigned int ms) {
  digitalWrite(BUZZER_PIN, HIGH); delay(ms); digitalWrite(BUZZER_PIN, LOW);
}

void controlPump(int level) {
  if (pumpLockout) return;

  if (!pumpOn && level <= PUMP_ON_LEVEL) {
    setPump(true);
    levelAtCheckStart = level;
  } else if (pumpOn && level >= PUMP_OFF_LEVEL) {
    setPump(false);
    beep(500);  // tank full
  }

  // Dry-run protection: level must rise while the pump runs
  if (pumpOn && millis() - pumpCheckStart >= DRY_RUN_CHECK_MS) {
    if (level - levelAtCheckStart < DRY_RUN_MIN_RISE) {
      setPump(false);
      pumpLockout = true;
      Serial.println(F("Dry run detected - pump locked out. Reset board after checking supply."));
    } else {
      pumpCheckStart = millis();
      levelAtCheckStart = level;
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  for (uint8_t i = 0; i < 4; i++) pinMode(LED_PINS[i], OUTPUT);
  setPump(false);

  lcd.init();
  lcd.backlight();
  lcd.print(" Water Level");
  lcd.setCursor(0, 1);
  lcd.print("  Indicator");
  delay(1500);
  lcd.clear();
}

void loop() {
  float d = readDistance();
  bool sensorOk = d > 0 && d <= TANK_DEPTH_CM + 10;
  int level = sensorOk ? distanceToPercent(d) : 0;

  if (!sensorOk) {
    if (pumpOn) setPump(false);   // never run the pump blind
  } else {
    controlPump(level);
  }

  showLeds(sensorOk ? level : 0);
  showLcd(level, sensorOk);

  // Alarm beeps every 5 s for low level, sensor error or lockout
  if ((!sensorOk || level < 10 || pumpLockout) && millis() - lastBeep > 5000) {
    lastBeep = millis();
    beep(150);
  }

  Serial.print(F("Distance: ")); Serial.print(d, 1);
  Serial.print(F(" cm | Level: ")); Serial.print(level);
  Serial.print(F("% | Pump: ")); Serial.println(pumpLockout ? F("LOCKED") : (pumpOn ? F("ON") : F("OFF")));

  delay(500);
}
