# BR-Beatbox

Custom firmware for the Rhythmo BeatBox DIY MIDI drum machine.

## Overview

This project provides an open-source firmware replacement for the BeatBox "Brain Module" (ATmega32U4-based). The original firmware is closed-source; this repo aims to provide a clean, hackable implementation with full control over:

- MIDI output (USB MIDI class compliant)
- LED strip effects (WS2812B/SK6812 addressable LEDs)
- Button scanning and pad response
- Potential extensions: BLE, extra I/O, custom patterns

## Hardware

The BeatBox Brain Module is based on the ATmega32U4 (Teensy 2.0 compatible). Flashing is done via an Arduino Uno acting as an ISP programmer.

### Required hardware for flashing:
- Arduino Uno (as ISP programmer)
- 6x female-to-male jumper wires
- 6x 2.54mm header pins
- BeatBox Brain Module (removed from the enclosure)

### Wiring (Arduino Uno → Brain Module):
| Arduino Pin | Brain Module Pin |
|-------------|------------------|
| GND         | GND              |
| 13          | 13               |
| 11          | 12 (reversed!)   |
| 12          | 11 (reversed!)   |
| 10          | 10               |
| 5V          | 5V               |

**Note:** Pins 11 and 12 are reversed on the brain board compared to the Arduino.

## Building

### Prerequisites:
1. Arduino IDE 1.8.12 (NOT newer versions - the ISP workaround doesn't work on 1.8.18+)
2. Teensyduino addon for Arduino
3. Modified `boards.txt` and `usb_private.h` from the BeatBox SDK (see resources below)

### Setup:
1. Install Arduino 1.8.12
2. Install Teensyduino into the Arduino folder
3. Replace `hardware/teensy/avr/boards.txt` with the BeatBox version
4. Replace `hardware/teensy/avr/cores/usb_midi/usb_private.h` with the BeatBox version

### Flashing:
1. Upload `ArduinoISP` sketch to the Arduino Uno (turns it into a programmer)
2. Connect the wiring as above
3. Open this firmware sketch in Arduino IDE
4. Select: Board = "Teensy 2.0 ++", USB Type = "MIDI", Programmer = "Arduino as ISP"
5. Use "Upload Using Programmer"

## Resources

- [Original flashing guide](https://www.rhythmo.io/post/android-firmware-recall-info-how-to-fix-it-yourself-with-an-arduino-uno)
- [BeatBox product page](https://www.rhythmo.io/get-started)
- [Hackaday project page](https://hackaday.io/project/167560-beatbox-by-rhythmo)

## License

TBD - likely MIT or GPL to match the open hardware spirit.

## Status

🚧 Early days - just getting started. Currently researching the original firmware and hardware pinout.