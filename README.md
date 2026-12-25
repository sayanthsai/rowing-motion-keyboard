# Rowing Motion Keyboard

Turns each stroke of an oar into a space bar press over Bluetooth, for rowing games.

**Board:** ESP32 Dev Module

## Photos

![Rowing Motion Keyboard photo](images/photo.png)

## Circuit diagram

![Rowing Motion Keyboard circuit diagram](images/circuit.png)

## How it works

- An MPU6050 on the oar measures movement 100 times a second.
- A strong enough stroke sends one space key press to the computer.
- The sensitivity and the time between strokes can be changed in the code.

## Wiring

| Part | Part pin | GPIO |
|---|---|---|
| MPU6050 | SDA | 21 |
| MPU6050 | SCL | 22 |

Also connect power and ground for every part.

## Libraries

Use the esp32 board package by Espressif, version 3.x. Bluetooth uses the BLE library that comes with the board package.

Install these from the Arduino Library Manager:

- Adafruit MPU6050
- Adafruit Unified Sensor

## Setup

1. Open [`rowing-motion-keyboard.ino`](rowing-motion-keyboard.ino) in the Arduino IDE and choose the board.
2. Upload the sketch and open the Serial Monitor to check that it starts.
