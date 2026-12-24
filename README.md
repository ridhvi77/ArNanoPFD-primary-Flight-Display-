# Arduino Nano Primary Flight Display

A USB-powered bench prototype that draws a moving artificial horizon from an MPU-6050. The current firmware uses a portrait display rotated 180° from the initial portrait position and reverses pitch and roll movement. Relative heading starts at zero and drifts over time; it is not a compass heading. **Not for flight or navigation.*

## Hardware

- Arduino Nano (ATmega328P), powered by USB
- DFRobot SEN0142 MPU-6050 breakout
- Adafruit 1.8-inch 128 × 160 ST7735R TFT breakout with onboard level shifting
- Breadboard and jumper wires

## Wiring

| Module | Module pins → Nano |
|---|---|
| MPU-6050 | VIN → 5V, GND → GND, SDA → A4, SCL → A5 |
| Adafruit TFT | VCC → 5V, GND → GND, SCK → D13, SDA → D11, TFT_CS → D10, RESET → D9, RESET → D8, LED → 5V |

Leave unused pins open. **This 5V wiring is for the specified breakouts.** On a generic TFT, a pin marked LED is not necessarily equivalent to Adafruit LITE. Confirm the backlight voltage and current limiting, and verify that the signal pins tolerate the Nano's 5V logic. A 5V-compatible supply pin does not guarantee 5V-compatible signals.

