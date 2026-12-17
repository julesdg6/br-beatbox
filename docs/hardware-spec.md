# BR-BeatBox Hardware Specification

## Microcontroller
- **Chip**: ATmega32U4 (Teensy 2.0 compatible)
- **USB**: Native USB support for MIDI class device
- **Clock**: 16 MHz

## Pin Assignments

### Rotary Encoders (4x)
| Encoder | DT Pin | CLK Pin | Button Pin |
|---------|--------|---------|------------|
| 0       | D0     | D1      | D2         |
| 1       | D6     | D7      | D5         |
| 2       | B4     | B5      | B6         |
| 3       | B1     | B2      | B3         |

### Joystick
| Axis    | Pin | Type   |
|---------|-----|--------|
| X       | F0  | Analog |
| Y       | F1  | Analog |
| Button  | F2  | Digital (active low) |

### Battery Monitoring
| Function | Pin | Type |
|----------|-----|------|
| Voltage Sense | F3 | Analog |
| LED Level 1   | A0 | Digital |
| LED Level 2   | A1 | Digital |
| LED Level 3   | A2 | Digital |
| LED Level 4   | A3 | Digital |

### Mode Indicator
| Function | Pin | Type |
|----------|-----|------|
| Mode LED | B0  | Digital (active high) |

### WS2812B LED Strip
| Function    | Pin | Count | Protocol |
|-------------|-----|-------|----------|
| Data Line   | D4  | 12    | NeoPixel GRB 800kHz |

### Button Matrix (6x4)
**Rows** (input with pullup):
- Row 0: E0
- Row 1: E1
- Row 2: C0
- Row 3: C1
- Row 4: C2
- Row 5: C3

**Columns** (output, active low):
- Col 0: C4
- Col 1: C5
- Col 2: C6
- Col 3: C7

### Button Layout
```
Row 0: [1] [2] [3] [4]
Row 1: [5] [6] [7] [SHIFT]
Row 2: [M] [I] [E] [A]
Row 3: [N] [J] [F] [B]
Row 4: [O] [K] [G] [C]
Row 5: [P] [L] [H] [D]
```

- **24mm buttons**: Keys '1'-'7' (top two rows, minus shift)
- **30mm buttons**: Keys 'A'-'P' (bottom four rows)
- **Shift button**: Position [1][3]

## Operating Modes

### Mode 0: Rhythmo App Exclusive
- 24mm buttons send CC messages (CC 30-36)
- 30mm buttons send Note On/Off (notes 52-67)
- Encoder buttons send CC messages (CC 39-42)
- Joystick button sends CC 37
- Shift + joystick button toggles mode

### Mode 1: Generic MIDI Controller
- 24mm buttons send Note On/Off (notes 0-6)
- 30mm buttons send Note On/Off (notes 20-51, with shift offset)
- Encoder buttons send Note On/Off (notes 11-14)
- Joystick button sends Note On/Off (note 15)
- Shift + joystick button toggles mode

## MIDI Channel
All messages sent on **Channel 1** (MIDI channel 0 in zero-indexed terms)

## Turbo Mode
- Activated by holding SHIFT and pressing a 30mm button
- Rapidly sends Note On/Off pairs at configurable interval
- Encoder 3 adjusts turbo speed (20ms to 200ms range)
- Release SHIFT to stop

## LED Behaviors

### Breathing Effect
- Default: RGB strip breathes with random colors
- Brightness cycles between 0 and maxBright (50)
- Color changes at brightness extremes

### Button Trigger
- When 30mm button pressed: solid color for ~50 cycles
- Even-numbered keys: Teal (93, 230, 211)
- Odd-numbered keys: Yellow (255, 255, 0)

### Battery LEDs
- 4 discrete LEDs show charge level
- Thresholds: 613, 682, 750, 797 (ADC values)
- Hysteresis to prevent flickering at boundaries

## Dependencies
- **Encoder.h**: Rotary encoder library
- **MIDI.h**: USB MIDI library (Teensyduino)
- **OneButton.h**: Button debounce library
- **Adafruit_NeoPixel.h**: WS2812B LED strip control
