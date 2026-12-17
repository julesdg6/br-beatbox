/**
 * Unit tests for button debouncing logic
 * 
 * These tests verify the button matrix scanning and debouncing behavior
 * without requiring actual hardware.
 */

#include <unity.h>
#include <mock_hardware.h>

// Test fixtures
static MockButtonMatrix* matrix;
static uint32_t test_time = 0;

void setUp(void) {
    matrix = new MockButtonMatrix();
    test_time = 0;
}

void tearDown(void) {
    delete matrix;
}

// ============================================================================
// Basic Debounce Tests
// ============================================================================

void test_button_press_debounce(void) {
    // Simulate button press with bounce
    matrix->simulate_press(2, 3);  // Row 2, Col 3
    
    // First read should detect press after debounce delay
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(2, 3));
    
    // Advance time past debounce threshold
    test_time += 3;
    matrix->update(test_time);
    
    // Now should be pressed
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(2, 3));
}

void test_button_release_debounce(void) {
    // Press button first
    matrix->simulate_press(1, 2);
    test_time += 3;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(1, 2));
    
    // Simulate release with bounce
    matrix->simulate_release(1, 2);
    
    // Should still show pressed until debounce completes
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(1, 2));
    
    test_time += 3;
    matrix->update(test_time);
    
    // Now should be released
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(1, 2));
}

void test_rapid_press_release(void) {
    // Simulate rapid pressing (within debounce window)
    matrix->simulate_press(0, 0);
    test_time += 1;  // Less than debounce threshold
    matrix->update(test_time);
    
    // Should not register as pressed yet
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(0, 0));
    
    // Complete the press
    test_time += 2;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(0, 0));
}

// ============================================================================
// Edge Case Tests
// ============================================================================

void test_simultaneous_buttons(void) {
    // Press multiple buttons simultaneously
    matrix->simulate_press(0, 0);
    matrix->simulate_press(1, 1);
    matrix->simulate_press(2, 2);
    
    test_time += 3;
    matrix->update(test_time);
    
    // All should be pressed
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(0, 0));
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(1, 1));
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(2, 2));
    
    // Others should not be affected
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(3, 3));
}

void test_button_bounce_rejection(void) {
    // Simulate button bounce (press-release-press within debounce window)
    matrix->simulate_press(3, 1);
    test_time += 1;
    matrix->update(test_time);
    
    matrix->simulate_release(3, 1);
    test_time += 1;
    matrix->update(test_time);
    
    // Should still be pressed (bounce filtered out)
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(3, 1));
}

void test_debounce_timing_precision(void) {
    // Test exact debounce timing boundaries
    matrix->simulate_press(4, 2);
    
    // Just before threshold - should not register
    test_time += 2;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(4, 2));
    
    // Exactly at threshold - should register
    test_time += 1;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(4, 2));
}

// ============================================================================
// State Change Detection Tests
// ============================================================================

void test_state_change_detection(void) {
    // Initial state - not pressed
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(5, 3));
    
    // Press button
    matrix->simulate_press(5, 3);
    test_time += 3;
    matrix->update(test_time);
    
    // State should have changed
    TEST_ASSERT_EQUAL(true, matrix->has_state_changed(5, 3));
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(5, 3));
    
    // Clear state change flag
    matrix->clear_state_changes();
    TEST_ASSERT_EQUAL(false, matrix->has_state_changed(5, 3));
}

void test_no_spurious_state_changes(void) {
    // Press and hold button
    matrix->simulate_press(2, 1);
    test_time += 3;
    matrix->update(test_time);
    
    // Multiple updates while held - should not generate new state changes
    for (int i = 0; i < 10; i++) {
        test_time += 10;
        matrix->update(test_time);
        TEST_ASSERT_EQUAL(false, matrix->has_state_changed(2, 1));
    }
}

// ============================================================================
// Shift Button Specific Tests
// ============================================================================

void test_shift_button_handling(void) {
    // Shift button is at position [1][3]
    uint8_t shift_row = 1;
    uint8_t shift_col = 3;
    
    // Initially not pressed
    TEST_ASSERT_EQUAL(false, matrix->is_pressed(shift_row, shift_col));
    
    // Press shift button
    matrix->simulate_press(shift_row, shift_col);
    test_time += 3;
    matrix->update(test_time);
    
    // Should be pressed
    TEST_ASSERT_EQUAL(true, matrix->is_pressed(shift_row, shift_col));
    TEST_ASSERT_EQUAL(true, matrix->is_shift_pressed());
}

void test_shift_button_release(void) {
    // Press and release shift button
    uint8_t shift_row = 1;
    uint8_t shift_col = 3;
    
    matrix->simulate_press(shift_row, shift_col);
    test_time += 3;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(true, matrix->is_shift_pressed());
    
    matrix->simulate_release(shift_row, shift_col);
    test_time += 3;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(false, matrix->is_shift_pressed());
}

// ============================================================================
// Turbo Mode Tests
// ============================================================================

void test_turbo_mode_activation(void) {
    // Press shift button first
    matrix->simulate_press(1, 3);  // Shift position
    test_time += 3;
    matrix->update(test_time);
    
    // Press a 30mm button while shift is held
    matrix->simulate_press(4, 2);  // Example: 'G' key
    test_time += 3;
    matrix->update(test_time);
    
    // Turbo mode should be active
    TEST_ASSERT_EQUAL(true, matrix->is_turbo_active());
}

void test_turbo_mode_deactivation(void) {
    // Activate turbo mode
    matrix->simulate_press(1, 3);  // Shift
    matrix->simulate_press(4, 2);  // 30mm button
    test_time += 3;
    matrix->update(test_time);
    TEST_ASSERT_EQUAL(true, matrix->is_turbo_active());
    
    // Release shift button
    matrix->simulate_release(1, 3);
    test_time += 3;
    matrix->update(test_time);
    
    // Turbo mode should be deactivated
    TEST_ASSERT_EQUAL(false, matrix->is_turbo_active());
}

// ============================================================================
// Performance Tests
// ============================================================================

void test_scanning_performance(void) {
    // Measure time for complete matrix scan
    uint32_t start_time = micros();
    
    for (int i = 0; i < 1000; i++) {
        matrix->update(test_time + i);
    }
    
    uint32_t end_time = micros();
    uint32_t avg_time_per_scan = (end_time - start_time) / 1000;
    
    // Should complete in reasonable time (< 1ms per scan)
    TEST_ASSERT_LESS_THAN(1000, avg_time_per_scan);
}

void test_memory_usage(void) {
    // Verify memory usage is within bounds
    size_t expected_size = sizeof(MockButtonMatrix);
    
    // Should be less than 1KB for typical embedded systems
    TEST_ASSERT_LESS_THAN(1024, expected_size);
}

// ============================================================================
// Test Runner
// ============================================================================

int main(int argc, char** argv) {
    UNITY_BEGIN();
    
    // Basic debounce tests
    RUN_TEST(test_button_press_debounce);
    RUN_TEST(test_button_release_debounce);
    RUN_TEST(test_rapid_press_release);
    
    // Edge case tests
    RUN_TEST(test_simultaneous_buttons);
    RUN_TEST(test_button_bounce_rejection);
    RUN_TEST(test_debounce_timing_precision);
    
    // State change detection tests
    RUN_TEST(test_state_change_detection);
    RUN_TEST(test_no_spurious_state_changes);
    
    // Shift button tests
    RUN_TEST(test_shift_button_handling);
    RUN_TEST(test_shift_button_release);
    
    // Turbo mode tests
    RUN_TEST(test_turbo_mode_activation);
    RUN_TEST(test_turbo_mode_deactivation);
    
    // Performance tests
    RUN_TEST(test_scanning_performance);
    RUN_TEST(test_memory_usage);
    
    return UNITY_END();
}