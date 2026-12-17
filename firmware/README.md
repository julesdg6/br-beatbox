# BR-BeatBox Firmware

Clean-room implementation of the Rhythmo BeatBox firmware for ATmega32U4 (Teensy 2.0).

## Hardware Requirements

- ATmega32U4 microcontroller (Teensy 2.0 compatible)
- 6x4 button matrix (16 pads + shift button)
- 4 rotary encoders with push buttons
- Joystick (X/Y analog + button)
- WS2812B LED strip (12 LEDs)
- Battery voltage monitoring circuit

## Features

- **Two operating modes**: Rhythmo App exclusive and generic MIDI controller
- **Turbo mode**: Rapid Note On/Off for 30mm buttons with adjustable speed
- **LED effects**: Breathing effect + button trigger colors
- **Battery monitoring**: 4-LED charge indicator with hysteresis
- **USB MIDI**: Class-compliant MIDI device

## Building

### Prerequisites

1. Install PlatformIO: https://platformio.org/install
2. Or use Arduino IDE with Teensyduino addon

### Using PlatformIO (Recommended)

```bash
cd firmware
pio run                    # Build the project
pio run --target upload    # Flash to Teensy 2.0
pio device monitor         # Open serial monitor
```

PlatformIO will automatically install all required dependencies:
- Encoder library (paulstroke/Encoder)
- MIDI library (feilipu/Teensy-MIDI)
- Adafruit NeoPixel library

### Using Arduino IDE

1. Open `src/main.cpp` in Arduino IDE
2. Select board: "Teensy 2.0"
3. Install required libraries via Library Manager:
   - Encoder by Paul Stoffregen
   - MIDI Library by Forty Seven Effects
   - Adafruit NeoPixel
4. Upload

## Pin Configuration

See `docs/hardware-spec.md` for complete pin mapping.

## Usage

### Mode Switching

Hold SHIFT button and press joystick button to toggle between modes.

### Mode 0: Rhythmo App Exclusive

- 24mm buttons (1-7): Send CC messages (CC 30-36)
- 30mm buttons (A-P): Send Note On/Off (notes 52-67)
- Encoder buttons: Send CC messages (CC 39-42)

### Mode 1: Generic MIDI Controller

- 24mm buttons (1-7): Send Note On/Off (notes 0-6)
- 30mm buttons (A-P): Send Note On/Off (notes 20-51)
- Encoder buttons: Send Note On/Off (notes 11-14)

### Turbo Mode

Hold SHIFT and press any 30mm button to activate turbo mode. Use encoder 3 to adjust speed (20ms to 200ms). Release SHIFT to stop.

## Architecture

The firmware is organized into modular components:

- **Button Matrix Scanner**: Debounced scanning of 6x4 matrix
- **Encoder Handler**: Quadrature decoding with MIDI output
- **Joystick Handler**: Analog reading with deadzone filtering
- **Battery Monitor**: Voltage sensing with hysteresis
- **LED Controller**: WS2812B effects and battery indicators

## License

MIT License - see LICENSE file for details

## Credits

Original firmware concept by Rhythmo. This is a clean-room implementation written from scratch based on hardware analysis.
