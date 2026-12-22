# Fall Detector and Patient Monitor (Arduino)

A bedside prototype that watches for falls, loud coughs and unusual temperature, and calls for help with a buzzer, LEDs and an LCD.

![Prototype on the breadboard](docs/prototype.jpg)

## How it works

| Input | Rule | Reaction |
|---|---|---|
| MPU9250 accelerometer | total acceleration above 1.5 g | "Fall or Fainted" on the LCD, buzzer until the button is pressed |
| Sound sensor | analog level 665 or more | LED and "Cough/Sneeze, Need help?" |
| DHT11 | 28 C or more / below 18 C | red or blue LED and a warning; white LED when normal |
| Push button | pressed | "Emergency Alert!" on the LCD, stops the buzzer |

Readings are also printed on the serial port at 9600 baud.

## Hardware

Arduino with a 16x2 LCD, MPU9250, DHT11, sound sensor module, buzzer, LEDs and a push button. Pins are defined at the top of the sketch.

## Build

1. In the Arduino IDE install **MPU9250_asukiaaa**, **DHT sensor library** (Adafruit) and **LiquidCrystal**.
2. Open `fall_detector/fall_detector.ino` and upload.

## Limits

This is a prototype, not a medical device. The thresholds were set by hand and no accuracy test was recorded. The code uses `delay()` while showing messages, so sensors are not read during an alert.

## Credits

Team project by Saleh Khaled and teammates, KFUPM, 2025. The accelerometer is read with the [MPU9250_asukiaaa](https://github.com/asukiaaa/MPU9250_asukiaaa) library by Asuki Kono (MIT); it is not included here.
