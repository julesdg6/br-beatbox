/**
 * BLE MIDI Support for BR-BeatBox
 * 
 * Provides Bluetooth Low Energy MIDI connectivity using ESP32 as a BLE bridge.
 * The ESP32 communicates with the ATmega32U4 via UART and exposes itself
 * as a BLE MIDI peripheral to host devices.
 */

#ifndef BLE_MIDI_H
#define BLE_MIDI_H

#include <Arduino.h>
#include <MIDI.h>

// ============================================================================
// Configuration
// ============================================================================

namespace ble_config {
    // UART configuration for ESP32 communication
    constexpr uint32_t BAUD_RATE = 115200;
    constexpr uint8_t RX_PIN = 9;   // TX from ESP32
    constexpr uint8_t TX_PIN = 10;  // RX to ESP32
    
    // BLE MIDI service UUIDs (standard BLE MIDI)
    const uint8_t BLE_MIDI_SERVICE_UUID[16] = {
        0x03, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    const uint8_t BLE_MIDI_CHARACTERISTIC_UUID[16] = {
        0x04, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    // Connection parameters
    constexpr uint16_t CONNECTION_INTERVAL_MIN = 6;   // 7.5ms
    constexpr uint16_t CONNECTION_INTERVAL_MAX = 12;  // 15ms
    constexpr uint16_t SUPERVISION_TIMEOUT = 400;     // 4s
    
    // Buffer sizes
    constexpr uint8_t MIDI_BUFFER_SIZE = 256;
    constexpr uint8_t COMMAND_BUFFER_SIZE = 64;
}

// ============================================================================
// BLE MIDI Message Types
// ============================================================================

enum class BLEMidiMessageType : uint8_t {
    NOTE_OFF = 0x80,
    NOTE_ON = 0x90,
    POLY_AT = 0xA0,
    CONTROL_CHANGE = 0xB0,
    PROGRAM_CHANGE = 0xC0,
    CHANNEL_AT = 0xD0,
    PITCH_BEND = 0xE0,
    SYSTEM_EX = 0xF0,
    TIMING_CLOCK = 0xF8,
    START = 0xFA,
    STOP = 0xFB,
    CONTINUE = 0xFC,
    ACTIVE_SENSING = 0xFE,
    SYSTEM_RESET = 0xFF
};

enum class BLECommand : uint8_t {
    CONNECT = 0x01,
    DISCONNECT = 0x02,
    SET_NAME = 0x03,
    GET_STATUS = 0x04,
    MIDI_DATA = 0x05,
    HEARTBEAT = 0xFF
};

// ============================================================================
// BLE MIDI State Structures
// ============================================================================

struct BLEConnectionState {
    bool connected;
    bool advertising;
    uint16_t connection_interval;
    uint32_t last_heartbeat;
    uint8_t device_name[32];
};

struct BLEMidBuffer {
    uint8_t data[ble_config::MIDI_BUFFER_SIZE];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
};

// ============================================================================
// BLE MIDI Controller Class
// ============================================================================

class BLEMidController {
public:
    BLEMidController();
    
    // Initialize BLE hardware and services
    bool begin(const char* device_name = "BR-BeatBox");
    
    // Main update loop - call frequently
    void update();
    
    // Connection management
    bool is_connected() const;
    void start_advertising();
    void stop_advertising();
    void disconnect();
    
    // MIDI data handling
    void send_midi_note_on(uint8_t note, uint8_t velocity, uint8_t channel);
    void send_midi_note_off(uint8_t note, uint8_t velocity, uint8_t channel);
    void send_midi_control_change(uint8_t controller, uint8_t value, uint8_t channel);
    void send_midi_program_change(uint8_t program, uint8_t channel);
    void send_midi_pitch_bend(uint16_t pitch, uint8_t channel);
    
    // Raw MIDI data transmission
    void send_raw_midi(const uint8_t* data, uint16_t length);
    
    // Status reporting
    uint8_t get_battery_level() const;
    uint8_t get_signal_strength() const;
    bool is_advertising() const;
    
    // Configuration
    void set_device_name(const char* name);
    void set_connection_interval(uint16_t min_interval, uint16_t max_interval);
    
private:
    // UART communication with ESP32
    HardwareSerial& ble_serial;
    BLEConnectionState connection_state;
    BLEMidBuffer midi_buffer;
    
    // Internal methods
    void process_uart_data();
    void send_command(BLECommand cmd, const uint8_t* data = nullptr, uint16_t length = 0);
    void handle_ble_message(const uint8_t* data, uint16_t length);
    void send_heartbeat();
    void update_connection_status();
    
    // Buffer management
    bool buffer_write(const uint8_t* data, uint16_t length);
    uint16_t buffer_read(uint8_t* data, uint16_t max_length);
    void buffer_clear();
    
    // MIDI message construction
    uint16_t construct_midi_message(uint8_t* buffer, BLEMidiMessageType type, 
                                   uint8_t param1, uint8_t param2, uint8_t channel);
    
    // Utility methods
    void send_string(const char* str);
    bool wait_for_ack(uint32_t timeout_ms = 1000);
};

// ============================================================================
// Global Instance
// ============================================================================

extern BLEMidController ble_midi;

#endif // BLE_MIDI_H