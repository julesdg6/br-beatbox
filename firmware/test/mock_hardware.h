/**
 * Mock hardware abstraction layer for unit testing
 * 
 * This provides a software simulation of the button matrix hardware
 * to enable testing without physical devices.
 */

#ifndef MOCK_HARDWARE_H
#define MOCK_HARDWARE_H

#include <stdint.h>
#include <vector>
#include <unordered_map>

class MockButtonMatrix {
public:
    MockButtonMatrix() : current_time(0) {}
    
    // Simulate button press at specified row/column
    void simulate_press(uint8_t row, uint8_t col) {
        button_states[row][col] = true;
        last_change_time[row][col] = current_time;
    }
    
    // Simulate button release at specified row/column
    void simulate_release(uint8_t row, uint8_t col) {
        button_states[row][col] = false;
        last_change_time[row][col] = current_time;
    }
    
    // Update matrix state (call this in test loop)
    void update(uint32_t time_ms) {
        current_time = time_ms;
        
        for (uint8_t row = 0; row < 6; row++) {
            for (uint8_t col = 0; col < 4; col++) {
                // Check if state changed and debounce period has passed
                if (button_states[row][col] != previous_states[row][col]) {
                    uint32_t time_since_change = current_time - last_change_time[row][col];
                    
                    if (time_since_change >= DEBOUNCE_THRESHOLD_MS) {
                        previous_states[row][col] = button_states[row][col];
                        state_changed_flags[row][col] = true;
                    }
                }
            }
        }
    }
    
    // Check if button is currently pressed (after debounce)
    bool is_pressed(uint8_t row, uint8_t col) const {
        return previous_states[row][col];
    }
    
    // Check if state has changed since last clear
    bool has_state_changed(uint8_t row, uint8_t col) const {
        return state_changed_flags[row][col];
    }
    
    // Clear all state change flags
    void clear_state_changes() {
        for (uint8_t row = 0; row < 6; row++) {
            for (uint8_t col = 0; col < 4; col++) {
                state_changed_flags[row][col] = false;
            }
        }
    }
    
    // Check if shift button is pressed (position [1][3])
    bool is_shift_pressed() const {
        return previous_states[1][3];
    }
    
    // Check if turbo mode is active
    bool is_turbo_active() const {
        return turbo_mode_active;
    }
    
    // Set turbo mode state (for testing)
    void set_turbo_mode(bool active) {
        turbo_mode_active = active;
    }

private:
    static constexpr uint32_t DEBOUNCE_THRESHOLD_MS = 3;
    
    uint32_t current_time;
    bool button_states[6][4] = {};      // Current raw state
    bool previous_states[6][4] = {};    // Debounced state
    bool state_changed_flags[6][4] = {}; // State change detection
    uint32_t last_change_time[6][4] = {}; // Last change timestamp
    
    bool turbo_mode_active = false;
};

// Global mock instance for testing
extern MockButtonMatrix* global_matrix;

#endif // MOCK_HARDWARE_H