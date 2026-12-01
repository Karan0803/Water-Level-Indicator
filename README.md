# Water Level Indicator with Automatic Pump Control

An Arduino-based water tank monitor that measures the water level with an ultrasonic sensor
and shows it on an LCD and LED bar. It switches the motor pump on and off automatically, so
the tank never runs dry and never overflows.

## Features

- **Contact-free measurement:** an HC-SR04 ultrasonic sensor sits above the water, so there are no probes to rust
- **Level display:** percentage and bar graph on a 16×2 I2C LCD
- **LED indicator:** 25 / 50 / 75 / 100% LEDs
- **Automatic pump control:** ON at ≤ 20%, OFF at ≥ 90% (the gap stops rapid switching)
- **Median filtering:** 5 readings per sample, which removes ripples and stray echoes
- **Safety:**
  - Pump turns OFF if the sensor fails or gives no echo
  - **Dry-run protection:** if the level doesn't rise by 5% within 10 minutes of pumping, the pump is locked out
- **Buzzer:** tank-full beep, plus a repeating alarm for low level, sensor error or lockout

## Block Diagram

```
                           ┌─► 16x2 I2C LCD
 HC-SR04  ──►  Arduino Uno ─┼─► 4 level LEDs
                           ├─► Buzzer
                           └─► Relay ─► Water pump
```

## Components

| Component | Qty | Purpose |
|---|---|---|
| Arduino Uno | 1 | Controller |
| HC-SR04 ultrasonic sensor | 1 | Water level measurement |
| 16×2 LCD with I2C backpack | 1 | Display |
| 5 V relay module | 1 | Pump switching |
| LEDs + 220 Ω resistors | 4 | Level bar |
| Active buzzer | 1 | Alerts |
| Water pump (with suitable supply) | 1 | Tank filling |

## Circuit Connections

| Part | Pin | Arduino |
|---|---|---|
| HC-SR04 | TRIG / ECHO | D9 / D10 |
| LCD (I2C) | SDA / SCL | A4 / A5 |
| Relay module | IN | D7 |
| Buzzer | + | D8 |
| LED 25% / 50% / 75% / 100% | + (via 220 Ω) | D3 / D4 / D5 / D6 |
| All modules | VCC / GND | 5 V / GND |

> ⚠️ If the pump runs on 230 V AC, the relay contacts carry mains voltage. Use an insulated enclosure and get the AC wiring checked.

## How It Works

1. The sensor sends an ultrasonic pulse and times the echo from the water surface.
2. Distance = echo time × speed of sound ÷ 2.
3. Level % = (tank depth − distance) ÷ (tank depth − full gap) × 100.
4. The pump control decides what to do from the level:

| Level | Pump |
|---|---|
| ≤ 20% | Turn ON |
| 21–89% | Keep current state |
| ≥ 90% | Turn OFF and beep |

## Setup

1. In the Arduino IDE, install **LiquidCrystal I2C** (by Frank de Brabander) from the Library Manager.
2. Open `firmware/water_level/water_level.ino`.
3. Measure your tank and set:
   - `TANK_DEPTH_CM`: distance from the sensor to the tank bottom
   - `FULL_GAP_CM`: distance from the sensor to the water when the tank is full
4. If your relay switches on HIGH instead of LOW, set `RELAY_ACTIVE_LOW = false`.
5. Upload to the **Arduino Uno** and open the Serial Monitor at **9600 baud**.
6. If the LCD stays blank, change the address `0x27` to `0x3F`.

## Project Structure

```
Water-Level-Indicator/
├── firmware/
│   └── water_level/
│       └── water_level.ino
└── README.md
```

## Future Improvements

- ESP8266/ESP32 version with mobile notifications and a usage graph
- Sump (lower tank) sensor, so the pump only runs when source water is available
- Waterproof JSN-SR04T sensor for outdoor tanks
- Daily water-usage logging

## Author

**Karan K**, B.E. Electronics and Communication Engineering, Hindusthan College of Engineering and Technology, Coimbatore
