/**
 * LED Effects Implementation for BR-BeatBox
 */

#include "led_effects.h"

// Note: sin8() is provided by Arduino/Teensy core
// For host testing, we provide a simple approximation
#ifndef ARDUINO
static uint8_t sin8(uint16_t phase) {
    // Simple sine approximation for testing
    const int16_t sine_table[] = {
        0, 3, 6, 9, 12, 15, 18, 22, 25, 28, 31, 34, 37, 40, 43, 46,
        49, 52, 55, 57, 60, 63, 65, 68, 70, 73, 75, 77, 80, 82, 84,
        86, 88, 90, 92, 94, 96, 98, 99, 101, 103, 104, 106, 107, 108,
        110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 120,
        121, 122, 122, 123, 123, 123, 124, 124, 124, 124, 124, 124,
        124, 124, 124, 123, 123, 123, 122, 122, 121, 120, 120, 119,
        118, 117, 116, 115, 114, 113, 112, 111, 110, 108, 107, 106,
        104, 103, 101, 99, 98, 96, 94, 92, 90, 88, 86, 84, 82, 80,
        77, 75, 73, 70, 68, 65, 63, 60, 57, 55, 52, 49, 46, 43, 40,
        37, 34, 31, 28, 25, 22, 19, 16, 13, 10, 7, 4, 1, 0, -3, -6
    };
    
    uint8_t index = (phase >> 3) & 0x7F;  // Convert to table index
    int16_t value = sine_table[index];
    
    // Return absolute value for simplicity (0-127 range)
    return abs(value);
}
#endif