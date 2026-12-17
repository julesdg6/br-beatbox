/**
 * BR-BeatBox Firmware
 * Clean-room implementation based on hardware analysis
 * 
 * Target: ATmega32U4 (Teensy 2.0)
 * License: MIT
 */

#include <Arduino.h>
#include <Encoder.h>
#include <MIDI.h>
#include <Adafruit_NeoPixel.h>

// ============================================================================
// Hardware Pin Definitions
// ============================================================================

namespace pins {
    // Rotary encoders (DT, CLK, Button)
    constexpr uint8_t ENC0_DT = 0;   // PIN_D0
    constexpr uint8_t ENC0_CLK = 1;  // PIN_D1
    constexpr uint8_t ENC0_BTN = 2;  // PIN_D2
    
    constexpr uint8_t ENC1_DT = 6;   // PIN_D6
    constexpr uint8_t ENC1_CLK = 7;  // PIN_D7
    constexpr uint8_t ENC1_BTN = 5;  // PIN_D5
    
    constexpr uint8_t ENC2_DT = 4;   // PIN_B4
    constexpr uint8_t ENC2_CLK = 5;  // PIN_B5
    constexpr uint8_t ENC2_BTN = 6;  // PIN_B6
    
    constexpr uint8_t ENC3_DT = 1;   // PIN_B1
    constexpr uint8_t ENC3_CLK = 2;  // PIN_B2
    constexpr uint8_t ENC3_BTN = 3;  // PIN_B3
    
    // Joystick
    constexpr uint8_t JOY_X = 0;     // PIN_F0 (analog)
    constexpr uint8_t JOY_Y = 1;     // PIN_F1 (analog)
    constexpr uint8_t JOY_BTN = 2;   // PIN_F2 (active low)
    
    // Battery monitoring
    constexpr uint8_t VSENSE = 3;    // PIN_F3 (analog)
    constexpr uint8_t BAT_LED[4] = {18, 19, 6, 7};  // A0-A3
    
    // Mode indicator
    constexpr uint8_t MODE_LED = 8;  // PIN_B0
    
    // WS2812B LED strip
    constexpr uint8_t LED_DATA = 4;  // PIN_D4
    constexpr uint8_t LED_COUNT = 12;
    
    // Button matrix rows (input with pullup)
    constexpr uint8_t ROW_PINS[6] = {7, 6, 0, 1, 2, 3};  // E0, E1, C0, C1, C2, C3
    
    // Button matrix columns (output, active low)
    constexpr uint8_t COL_PINS[4] = {4, 5, 6, 7};  // C4, C5, C6, C7
}

// ============================================================================
// Configuration
// ============================================================================

namespace config {
    constexpr uint8_t MIDI_CHANNEL = 1;
    constexpr uint8_t DEBOUNCE_MS = 2;
    constexpr uint8_t JOYSTICK_DEADZONE = 8;
    constexpr uint8_t MAX_BRIGHTNESS = 50;
    constexpr uint8_t LED_CYCLE = 50;
    
    // Battery voltage thresholds (ADC values)
    constexpr uint16_t BAT_THRESHOLDS[4] = {613, 682, 750, 797};
}

// ============================================================================
// Global Objects
// ============================================================================

MIDI_CREATE_DEFAULT_INSTANCE();

Encoder encoders[4] = {
    Encoder(pins::ENC0_DT, pins::ENC0_CLK),
    Encoder(pins::ENC1_DT, pins::ENC1_CLK),
    Encoder(pins::ENC2_DT, pins::ENC2_CLK),
    Encoder(pins::ENC3_DT, pins::ENC3_CLK)
};

Adafruit_NeoPixel strip(pins::LED_COUNT, pins::LED_DATA, NEO_GRB + NEO_KHZ800);

// ============================================================================
// State Variables
// ============================================================================

enum class Mode : uint8_t {
    RHYTHMO_APP = 0,
    MIDI_CONTROLLER = 1
};

struct ButtonState {
    bool pressed;
    uint32_t last_change;
};

struct EncoderState {
    int32_t position;
    int32_t last_position;
};

Mode current_mode = Mode::RHYTHMO_APP;
bool shift_pressed = false;
bool turbo_active = false;
uint16_t turbo_interval = 50;  // ms

ButtonState button_matrix[6][4];
EncoderState encoder_states[4];
ButtonState encoder_buttons[4];
ButtonState joystick_button;

// LED state
uint8_t led_brightness = 0;
bool led_dimming = false;
uint8_t led_r = 255, led_g = 255, led_b = 255;
bool led_activated = false;
uint8_t led_mode = 0;
uint16_t led_counter = 0;
uint16_t led_fade_counter = 0;

// Battery state
int last_battery_reading = 0;
uint16_t battery_valid_count = 0;

// ============================================================================
// Button Matrix Scanning
// ============================================================================

void scan_button_matrix() {
    for (uint8_t col = 0; col < 4; col++) {
        digitalWrite(pins::COL_PINS[col], LOW);
        
        for (uint8_t row = 0; row < 6; row++) {
            bool raw_state = digitalRead(pins::ROW_PINS[row]) == LOW;
            
            if (raw_state != button_matrix[row][col].pressed) {
                delay(config::DEBOUNCE_MS);
                raw_state = digitalRead(pins::ROW_PINS[row]) == LOW;
                
                if (raw_state != button_matrix[row][col].pressed) {
                    button_matrix[row][col].pressed = raw_state;
                    button_matrix[row][col].last_change = millis();
                    
                    if (raw_state) {
                        handle_button_press(row, col);
                    } else {
                        handle_button_release(row, col);
                    }
                }
            }
        }
        
        digitalWrite(pins::COL_PINS[col], HIGH);
    }
}

void handle_button_press(uint8_t row, uint8_t col) {
    char key = get_key_from_position(row, col);
    
    // Handle shift button
    if (key == '0') {  // Shift button position [1][3]
        shift_pressed = true;
        return;
    }
    
    // Mode toggle: shift + joystick button
    if (shift_pressed && digitalRead(pins::JOY_BTN) == LOW) {
        current_mode = (current_mode == Mode::RHYTHMO_APP) 
                       ? Mode::MIDI_CONTROLLER 
                       : Mode::RHYTHMO_APP;
        return;
    }
    
    // Process based on current mode
    if (current_mode == Mode::MIDI_CONTROLLER) {
        process_midi_controller_button(key, row, col);
    } else {
        process_rhythmo_app_button(key, row, col);
    }
}

void handle_button_release(uint8_t row, uint8_t col) {
    char key = get_key_from_position(row, col);
    
    if (key == '0') {  // Shift button
        shift_pressed = false;
        turbo_active = false;
        return;
    }
    
    if (current_mode == Mode::MIDI_CONTROLLER) {
        process_midi_controller_release(key);
    } else {
        process_rhythmo_app_release(key);
    }
}

char get_key_from_position(uint8_t row, uint8_t col) {
    static const char keys[6][4] = {
        {'1', '2', '3', '4'},
        {'5', '6', '7', '0'},  // '0' is shift
        {'M', 'I', 'E', 'A'},
        {'N', 'J', 'F', 'B'},
        {'O', 'K', 'G', 'C'},
        {'P', 'L', 'H', 'D'}
    };
    return keys[row][col];
}

// ============================================================================
// MIDI Message Handlers - Mode 0 (Rhythmo App)
// ============================================================================

void process_rhythmo_app_button(char key, uint8_t row, uint8_t col) {
    if (key >= '1' && key <= '7') {
        // 24mm buttons: send CC messages
        uint8_t cc = key - '1' + 30;
        usbMIDI.sendControlChange(cc, 127, config::MIDI_CHANNEL);
    } 
    else if (key >= 'A' && key <= 'P') {
        // 30mm buttons: send Note On
        uint8_t note = key - 'A' + 52;
        usbMIDI.sendNoteOn(note, 127, config::MIDI_CHANNEL);
        
        // Trigger LED effect
        trigger_led_effect(key);
    }
}

void process_rhythmo_app_release(char key) {
    if (key >= '1' && key <= '7') {
        uint8_t cc = key - '1' + 30;
        usbMIDI.sendControlChange(cc, 0, config::MIDI_CHANNEL);
    } 
    else if (key >= 'A' && key <= 'P') {
        uint8_t note = key - 'A' + 52;
        usbMIDI.sendNoteOff(note, 127, config::MIDI_CHANNEL);
    }
}

// ============================================================================
// MIDI Message Handlers - Mode 1 (Generic MIDI Controller)
// ============================================================================

void process_midi_controller_button(char key, uint8_t row, uint8_t col) {
    if (key >= '1' && key <= '7') {
        // 24mm buttons: send Note On (notes 0-6)
        if (!shift_pressed) {
            uint8_t note = key - '1';
            usbMIDI.sendNoteOn(note, 127, config::MIDI_CHANNEL);
        }
    } 
    else if (key >= 'A' && key <= 'P') {
        // 30mm buttons: send Note On with shift offset
        if (!shift_pressed) {
            uint8_t note = key - 'A' + 20;
            usbMIDI.sendNoteOn(note, 127, config::MIDI_CHANNEL);
            trigger_led_effect(key);
        } 
        else {
            // Turbo mode: rapid Note On/Off
            turbo_active = true;
            uint8_t note = key - 'A' + 20;
            
            while (turbo_active) {
                usbMIDI.sendNoteOn(note, 127, config::MIDI_CHANNEL);
                usbMIDI.sendNoteOff(note, 127, config::MIDI_CHANNEL);
                
                trigger_led_effect(key);
                
                // Check for shift release during turbo
                digitalWrite(pins::COL_PINS[3], LOW);
                bool shift_state = digitalRead(pins::ROW_PINS[1]) == HIGH;
                digitalWrite(pins::COL_PINS[3], HIGH);
                
                if (shift_state) {
                    shift_pressed = false;
                    turbo_active = false;
                }
                
                delay(turbo_interval);
            }
        }
    }
}

void process_midi_controller_release(char key) {
    if (key >= '1' && key <= '7') {
        if (!shift_pressed) {
            uint8_t note = key - '1';
            usbMIDI.sendNoteOff(note, 127, config::MIDI_CHANNEL);
        }
    } 
    else if (key >= 'A' && key <= 'P') {
        uint8_t note = key - 'A' + 20;
        usbMIDI.sendNoteOff(note, 127, config::MIDI_CHANNEL);
    }
}

// ============================================================================
// Encoder Handling
// ============================================================================

void update_encoders() {
    for (uint8_t i = 0; i < 4; i++) {
        int32_t position = encoders[i].read();
        
        if (position != encoder_states[i].last_position) {
            encoder_states[i].last_position = position;
            
            if (current_mode == Mode::MIDI_CONTROLLER) {
                // Send CC messages for absolute control
                int8_t value = constrain(position, 0, 127);
                usbMIDI.sendControlChange(75 + i, value, config::MIDI_CHANNEL);
                
                // Encoder 3 controls turbo speed when active
                if (i == 3 && turbo_active) {
                    turbo_interval = map(value, 0, 127, 20, 200);
                }
            } else {
                // Mode 0: send directional CC messages
                if (position > encoder_states[i].position) {
                    usbMIDI.sendControlChange(75 + i, 127, config::MIDI_CHANNEL);
                } else if (position < encoder_states[i].position) {
                    usbMIDI.sendControlChange(75 + i, 0, config::MIDI_CHANNEL);
                }
            }
            
            encoder_states[i].position = position;
        }
    }
}

void update_encoder_buttons() {
    uint8_t btn_pins[4] = {pins::ENC0_BTN, pins::ENC1_BTN, pins::ENC2_BTN, pins::ENC3_BTN};
    
    for (uint8_t i = 0; i < 4; i++) {
        bool pressed = digitalRead(btn_pins[i]) == LOW;
        
        if (pressed != encoder_buttons[i].pressed) {
            encoder_buttons[i].pressed = pressed;
            
            if (current_mode == Mode::RHYTHMO_APP) {
                uint8_t value = pressed ? 127 : 0;
                usbMIDI.sendControlChange(39 + i, value, config::MIDI_CHANNEL);
            } else {
                uint8_t note = pressed ? (i + 11) : (i + 11);
                if (pressed) {
                    usbMIDI.sendNoteOn(note, 127, config::MIDI_CHANNEL);
                } else {
                    usbMIDI.sendNoteOff(note, 127, config::MIDI_CHANNEL);
                }
            }
        }
    }
}

// ============================================================================
// Joystick Handling
// ============================================================================

void update_joystick() {
    // X axis
    int x = analogRead(pins::JOY_X);
    if (abs(x - encoder_states[0].position) > config::JOYSTICK_DEADZONE) {
        encoder_states[0].position = x;
        uint8_t value = map(x, 0, 1023, 0, 127);
        usbMIDI.sendControlChange(73, value, config::MIDI_CHANNEL);
    }
    
    // Y axis
    int y = analogRead(pins::JOY_Y);
    if (abs(y - encoder_states[1].position) > config::JOYSTICK_DEADZONE) {
        encoder_states[1].position = y;
        uint8_t value = map(y, 0, 1023, 0, 127);
        usbMIDI.sendControlChange(74, value, config::MIDI_CHANNEL);
    }
    
    // Button
    bool pressed = digitalRead(pins::JOY_BTN) == LOW;
    if (pressed != joystick_button.pressed) {
        joystick_button.pressed = pressed;
        
        if (!shift_pressed) {
            if (current_mode == Mode::RHYTHMO_APP) {
                uint8_t value = pressed ? 127 : 0;
                usbMIDI.sendControlChange(37, value, config::MIDI_CHANNEL);
            } else {
                if (pressed) {
                    usbMIDI.sendNoteOn(15, 127, config::MIDI_CHANNEL);
                } else {
                    usbMIDI.sendNoteOff(15, 127, config::MIDI_CHANNEL);
                }
            }
        }
    }
}

// ============================================================================
// Battery Monitoring
// ============================================================================

void update_battery() {
    int reading = analogRead(pins::VSENSE);
    
    // Hysteresis to prevent flickering
    if (abs(reading - last_battery_reading) > 3) {
        battery_valid_count++;
        
        if (battery_valid_count > 2000) {
            battery_valid_count = 0;
            last_battery_reading = reading;
            
            for (uint8_t i = 0; i < 4; i++) {
                bool led_on = reading < config::BAT_THRESHOLDS[i];
                digitalWrite(pins::BAT_LED[i], led_on ? LOW : HIGH);
            }
        }
    } else {
        battery_valid_count = 0;
    }
}

// ============================================================================
// LED Effects
// ============================================================================

void trigger_led_effect(char key) {
    led_activated = true;
    led_counter = 0;
    
    // Even keys: teal, odd keys: yellow
    if ((key % 2) == 0) {
        led_mode = 0;
    } else {
        led_mode = 1;
    }
}

void update_leds() {
    if (led_activated) {
        strip.setBrightness(config::MAX_BRIGHTNESS);
        
        if (led_mode == 0) {
            strip.fill(strip.Color(93, 230, 211));  // Teal
        } else {
            strip.fill(strip.Color(255, 255, 0));   // Yellow
        }
        
        strip.show();
        led_counter++;
        
        if (led_counter >= config::LED_CYCLE) {
            led_activated = false;
            led_counter = 0;
        }
    } else {
        // Breathing effect
        strip.setBrightness(led_brightness);
        strip.fill(strip.Color(led_r, led_g, led_b));
        strip.show();
        
        if (led_fade_counter % 50 == 0) {
            if (!led_dimming) {
                led_brightness++;
                if (led_brightness >= config::MAX_BRIGHTNESS) {
                    led_dimming = true;
                    led_r = random(0, 255);
                    led_g = random(0, 255);
                    led_b = random(0, 255);
                }
            } else {
                led_brightness--;
                if (led_brightness <= 0) {
                    led_dimming = false;
                    led_r = random(0, 255);
                    led_g = random(0, 255);
                    led_b = random(0, 255);
                }
            }
        }
        
        led_fade_counter++;
    }
}

// ============================================================================
// Mode LED
// ============================================================================

void update_mode_led() {
    digitalWrite(pins::MODE_LED, current_mode == Mode::MIDI_CONTROLLER ? HIGH : LOW);
}

// ============================================================================
// Setup and Main Loop
// ============================================================================

void setup() {
    // Initialize button matrix
    for (uint8_t i = 0; i < 4; i++) {
        pinMode(pins::COL_PINS[i], OUTPUT);
        digitalWrite(pins::COL_PINS[i], HIGH);
    }
    
    for (uint8_t i = 0; i < 6; i++) {
        pinMode(pins::ROW_PINS[i], INPUT_PULLUP);
    }
    
    // Initialize encoder buttons and joystick button
    uint8_t btn_pins[5] = {pins::ENC0_BTN, pins::ENC1_BTN, pins::ENC2_BTN, pins::ENC3_BTN, pins::JOY_BTN};
    for (uint8_t i = 0; i < 5; i++) {
        pinMode(btn_pins[i], INPUT_PULLUP);
    }
    
    // Initialize battery LEDs
    for (uint8_t i = 0; i < 4; i++) {
        pinMode(pins::BAT_LED[i], OUTPUT);
        digitalWrite(pins::BAT_LED[i], HIGH);  // Start with LEDs off
    }
    
    // Initialize mode LED
    pinMode(pins::MODE_LED, OUTPUT);
    
    // Initialize LED strip
    strip.begin();
    strip.show();
    strip.setBrightness(0);
    
    // Initialize MIDI
    MIDI.begin(4);
    
    // Initialize serial for debugging
    Serial.begin(115200);
}

void loop() {
    scan_button_matrix();
    update_encoders();
    update_encoder_buttons();
    update_joystick();
    update_battery();
    update_leds();
    update_mode_led();
    
    // Process MIDI messages
    while (usbMIDI.read()) {
        // Handle incoming MIDI if needed
    }
}
