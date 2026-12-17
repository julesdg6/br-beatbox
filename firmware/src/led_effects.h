/**
 * LED Effects Controller for BR-BeatBox
 * 
 * Provides various LED effects including breathing, rainbow waves,
 * button ripples, and MIDI activity visualization.
 */

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

namespace led_effects {

// ============================================================================
// Configuration
// ============================================================================

constexpr uint8_t LED_COUNT = 12;
constexpr uint8_t MAX_BRIGHTNESS = 50;
constexpr uint16_t BREATHING_CYCLE_MS = 2000;
constexpr uint16_t RAINBOW_SPEED_MS = 50;
constexpr uint8_t RIPPLE_DURATION_FRAMES = 30;

// ============================================================================
// Effect Types
// ============================================================================

enum class EffectType : uint8_t {
    BREATHING,
    RAINBOW_WAVE,
    BUTTON_RIPPLE,
    MIDI_ACTIVITY,
    MODE_INDICATOR,
    BATTERY_STATUS
};

enum class ModeColor : uint8_t {
    RHYTHMO_APP = 0,      // Blue
    MIDI_CONTROLLER = 1   // Orange
};

// ============================================================================
// State Structures
// ============================================================================

struct BreathingState {
    uint8_t brightness;
    bool dimming;
    uint8_t r, g, b;
    uint16_t cycle_counter;
};

struct RainbowState {
    uint16_t hue_offset;
    uint16_t speed_counter;
};

struct RippleState {
    bool active;
    uint8_t center_led;
    uint8_t frame_counter;
    uint8_t r, g, b;
};

struct MidiActivityState {
    bool active;
    uint8_t activity_level;  // 0-255
    uint16_t decay_counter;
};

// ============================================================================
// Global State
// ============================================================================

class LEDController {
public:
    LEDController(uint8_t data_pin, uint8_t led_count = LED_COUNT);
    
    // Main update function - call in loop()
    void update();
    
    // Effect control
    void set_effect(EffectType effect);
    void trigger_button_ripple(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b);
    void notify_midi_activity();
    void set_mode_indicator(ModeColor mode);
    void set_battery_level(uint8_t level);  // 0-4
    
    // Brightness control
    void set_brightness(uint8_t brightness);
    uint8_t get_brightness() const { return current_brightness; }
    
private:
    Adafruit_NeoPixel strip;
    EffectType current_effect;
    uint8_t current_brightness;
    
    // Effect states
    BreathingState breathing;
    RainbowState rainbow;
    RippleState ripple;
    MidiActivityState midi_activity;
    
    // Helper methods
    void update_breathing();
    void update_rainbow_wave();
    void update_button_ripple();
    void update_midi_activity();
    void update_mode_indicator();
    void update_battery_status();
    
    uint32_t color_wheel(uint16_t hue);
    uint32_t blend_colors(uint32_t color1, uint32_t color2, uint8_t amount);
};

// ============================================================================
// Implementation
// ============================================================================

LEDController::LEDController(uint8_t data_pin, uint8_t led_count)
    : strip(led_count, data_pin, NEO_GRB + NEO_KHZ800),
      current_effect(EffectType::BREATHING),
      current_brightness(MAX_BRIGHTNESS / 2) {
    
    // Initialize breathing state
    breathing.brightness = 0;
    breathing.dimming = false;
    breathing.r = random(0, 255);
    breathing.g = random(0, 255);
    breathing.b = random(0, 255);
    breathing.cycle_counter = 0;
    
    // Initialize rainbow state
    rainbow.hue_offset = 0;
    rainbow.speed_counter = 0;
    
    // Initialize ripple state
    ripple.active = false;
    ripple.center_led = 0;
    ripple.frame_counter = 0;
    
    // Initialize MIDI activity state
    midi_activity.active = false;
    midi_activity.activity_level = 0;
    midi_activity.decay_counter = 0;
    
    strip.begin();
    strip.show();
}

void LEDController::update() {
    switch (current_effect) {
        case EffectType::BREATHING:
            update_breathing();
            break;
        case EffectType::RAINBOW_WAVE:
            update_rainbow_wave();
            break;
        case EffectType::BUTTON_RIPPLE:
            update_button_ripple();
            break;
        case EffectType::MIDI_ACTIVITY:
            update_midi_activity();
            break;
        case EffectType::MODE_INDICATOR:
            update_mode_indicator();
            break;
        case EffectType::BATTERY_STATUS:
            update_battery_status();
            break;
    }
    
    strip.show();
}

void LEDController::update_breathing() {
    strip.setBrightness(breathing.brightness);
    
    // Fill with current color at breathing brightness
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, strip.Color(breathing.r, breathing.g, breathing.b));
    }
    
    // Update breathing cycle
    breathing.cycle_counter++;
    
    if (breathing.cycle_counter >= BREATHING_CYCLE_MS / 10) {
        breathing.cycle_counter = 0;
        
        if (!breathing.dimming) {
            breathing.brightness += 2;
            if (breathing.brightness >= MAX_BRIGHTNESS) {
                breathing.dimming = true;
                // Change to new random color at peak brightness
                breathing.r = random(0, 255);
                breathing.g = random(0, 255);
                breathing.b = random(0, 255);
            }
        } else {
            breathing.brightness -= 2;
            if (breathing.brightness <= 0) {
                breathing.dimming = false;
                breathing.brightness = 0;
            }
        }
    }
}

void LEDController::update_rainbow_wave() {
    strip.setBrightness(current_brightness);
    
    // Create rainbow wave effect
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        uint16_t hue = (rainbow.hue_offset + i * 65536 / LED_COUNT) & 0xFFFF;
        strip.setPixelColor(i, color_wheel(hue));
    }
    
    // Update rainbow animation
    rainbow.speed_counter++;
    if (rainbow.speed_counter >= RAINBOW_SPEED_MS) {
        rainbow.speed_counter = 0;
        rainbow.hue_offset += 256;  // Adjust speed as needed
    }
}

void LEDController::update_button_ripple() {
    if (!ripple.active) {
        return;
    }
    
    strip.setBrightness(MAX_BRIGHTNESS);
    
    // Clear all LEDs first
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, 0);
    }
    
    // Create ripple effect from center
    uint8_t radius = ripple.frame_counter * 2;
    
    for (int8_t i = -radius; i <= radius; i++) {
        int8_t led_index = ripple.center_led + i;
        
        if (led_index >= 0 && led_index < LED_COUNT) {
            // Fade based on distance from center
            uint8_t fade = 255 - (abs(i) * 255 / radius);
            uint32_t color = strip.Color(
                (ripple.r * fade) / 255,
                (ripple.g * fade) / 255,
                (ripple.b * fade) / 255
            );
            strip.setPixelColor(led_index, color);
        }
    }
    
    // Update ripple animation
    ripple.frame_counter++;
    if (ripple.frame_counter >= RIPPLE_DURATION_FRAMES) {
        ripple.active = false;
        ripple.frame_counter = 0;
    }
}

void LEDController::update_midi_activity() {
    strip.setBrightness(current_brightness);
    
    // Visualize MIDI activity as intensity variation
    uint8_t base_brightness = map(midi_activity.activity_level, 0, 255, 10, MAX_BRIGHTNESS);
    strip.setBrightness(base_brightness);
    
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        // Create pulsing effect based on activity level
        uint8_t pulse = sin8(millis() / 10 + i * 30) / 4 + 128;
        uint32_t color = strip.Color(
            (pulse * midi_activity.activity_level) / 510,
            (pulse * midi_activity.activity_level) / 510,
            (pulse * midi_activity.activity_level) / 255
        );
        strip.setPixelColor(i, color);
    }
    
    // Decay activity level over time
    if (midi_activity.decay_counter > 0) {
        midi_activity.decay_counter--;
    } else {
        midi_activity.activity_level = max(0, midi_activity.activity_level - 5);
        if (midi_activity.activity_level == 0) {
            midi_activity.active = false;
        }
    }
}

void LEDController::update_mode_indicator() {
    strip.setBrightness(current_brightness);
    
    // Different colors for different modes
    uint32_t mode_color;
    if (current_effect == EffectType::MODE_INDICATOR) {
        // This would be set based on current mode
        mode_color = strip.Color(0, 100, 255);  // Blue for Rhythmo App
    } else {
        mode_color = strip.Color(255, 150, 0);   // Orange for MIDI Controller
    }
    
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, mode_color);
    }
}

void LEDController::update_battery_status() {
    strip.setBrightness(current_brightness);
    
    // Battery level visualization (assuming 4 levels)
    // This would be called with actual battery level
    uint8_t battery_level = 2;  // Default to middle level
    
    uint32_t battery_color;
    switch (battery_level) {
        case 0: battery_color = strip.Color(255, 0, 0); break;    // Red - critical
        case 1: battery_color = strip.Color(255, 150, 0); break;  // Orange - low
        case 2: battery_color = strip.Color(255, 255, 0); break;  // Yellow - medium
        case 3: battery_color = strip.Color(0, 255, 0); break;    // Green - good
        default: battery_color = strip.Color(0, 255, 0); break;   // Green - full
    }
    
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        strip.setPixelColor(i, battery_color);
    }
}

void LEDController::set_effect(EffectType effect) {
    current_effect = effect;
}

void LEDController::trigger_button_ripple(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b) {
    ripple.active = true;
    ripple.center_led = constrain(led_index, 0, LED_COUNT - 1);
    ripple.frame_counter = 0;
    ripple.r = r;
    ripple.g = g;
    ripple.b = b;
}

void LEDController::notify_midi_activity() {
    midi_activity.active = true;
    midi_activity.activity_level = min(255, midi_activity.activity_level + 50);
    midi_activity.decay_counter = 10;  // Hold at peak for 10 frames
}

void LEDController::set_mode_indicator(ModeColor mode) {
    current_effect = EffectType::MODE_INDICATOR;
    // Mode color would be applied in update_mode_indicator()
}

void LEDController::set_battery_level(uint8_t level) {
    current_effect = EffectType::BATTERY_STATUS;
    // Battery level would be used in update_battery_status()
}

void LEDController::set_brightness(uint8_t brightness) {
    current_brightness = constrain(brightness, 0, MAX_BRIGHTNESS);
    strip.setBrightness(current_brightness);
}

uint32_t LEDController::color_wheel(uint16_t hue) {
    // Convert hue (0-65535) to RGB
    uint8_t r, g, b;
    
    if (hue < 21845) {  // Red to Green
        r = 255 - (hue * 3 / 4369);
        g = hue * 3 / 4369;
        b = 0;
    } else if (hue < 43690) {  // Green to Blue
        g = 255 - ((hue - 21845) * 3 / 4369);
        b = (hue - 21845) * 3 / 4369;
        r = 0;
    } else {  // Blue to Red
        b = 255 - ((hue - 43690) * 3 / 4369);
        r = (hue - 43690) * 3 / 4369;
        g = 0;
    }
    
    return strip.Color(r, g, b);
}

uint32_t LEDController::blend_colors(uint32_t color1, uint32_t color2, uint8_t amount) {
    uint8_t r1 = (color1 >> 16) & 0xFF;
    uint8_t g1 = (color1 >> 8) & 0xFF;
    uint8_t b1 = color1 & 0xFF;
    
    uint8_t r2 = (color2 >> 16) & 0xFF;
    uint8_t g2 = (color2 >> 8) & 0xFF;
    uint8_t b2 = color2 & 0xFF;
    
    uint8_t r = r1 + ((r2 - r1) * amount / 255);
    uint8_t g = g1 + ((g2 - g1) * amount / 255);
    uint8_t b = b1 + ((b2 - b1) * amount / 255);
    
    return strip.Color(r, g, b);
}

} // namespace led_effects