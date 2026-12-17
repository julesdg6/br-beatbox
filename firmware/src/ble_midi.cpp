/**
 * BLE MIDI Implementation for BR-BeatBox
 */

#include "ble_midi.h"
#include <string.h>

// ============================================================================
// Global Instance
// ============================================================================

BLEMidController ble_midi;

// ============================================================================
// Constructor
// ============================================================================

BLEMidController::BLEMidController()
    : ble_serial(Serial1),  // Use Serial1 for ESP32 communication
      connection_state{false, false, 0, 0, "BR-BeatBox"},
      midi_buffer{{0}, 0, 0, 0} {
    
    memset(&connection_state, 0, sizeof(connection_state));
    strcpy((char*)connection_state.device_name, "BR-BeatBox");
}

// ============================================================================
// Initialization
// ============================================================================

bool BLEMidController::begin(const char* device_name) {
    // Initialize UART communication with ESP32
    ble_serial.begin(ble_config::BAUD_RATE);
    
    // Set device name
    set_device_name(device_name);
    
    // Initialize connection state
    connection_state.connected = false;
    connection_state.advertising = false;
    connection_state.last_heartbeat = 0;
    
    // Clear buffers
    buffer_clear();
    
    // Start advertising
    start_advertising();
    
    return true;
}

// ============================================================================
// Main Update Loop
// ============================================================================

void BLEMidController::update() {
    // Process incoming UART data from ESP32
    process_uart_data();
    
    // Send heartbeat if connected
    if (connection_state.connected) {
        uint32_t current_time = millis();
        if (current_time - connection_state.last_heartbeat > 1000) {
            send_heartbeat();
            connection_state.last_heartbeat = current_time;
        }
    }
    
    // Update connection status
    update_connection_status();
}

// ============================================================================
// Connection Management
// ============================================================================

bool BLEMidController::is_connected() const {
    return connection_state.connected;
}

void BLEMidController::start_advertising() {
    if (!connection_state.advertising) {
        send_command(BLECommand::CONNECT);
        connection_state.advertising = true;
    }
}

void BLEMidController::stop_advertising() {
    if (connection_state.advertising) {
        send_command(BLECommand::DISCONNECT);
        connection_state.advertising = false;
    }
}

void BLEMidController::disconnect() {
    if (connection_state.connected) {
        send_command(BLECommand::DISCONNECT);
        connection_state.connected = false;
        connection_state.advertising = false;
    }
}

// ============================================================================
// MIDI Data Handling
// ============================================================================

void BLEMidController::send_midi_note_on(uint8_t note, uint8_t velocity, uint8_t channel) {
    uint8_t message[3];
    message[0] = static_cast<uint8_t>(BLEMidiMessageType::NOTE_ON) | (channel - 1);
    message[1] = note;
    message[2] = velocity;
    
    send_raw_midi(message, 3);
}

void BLEMidController::send_midi_note_off(uint8_t note, uint8_t velocity, uint8_t channel) {
    uint8_t message[3];
    message[0] = static_cast<uint8_t>(BLEMidiMessageType::NOTE_OFF) | (channel - 1);
    message[1] = note;
    message[2] = velocity;
    
    send_raw_midi(message, 3);
}

void BLEMidController::send_midi_control_change(uint8_t controller, uint8_t value, uint8_t channel) {
    uint8_t message[3];
    message[0] = static_cast<uint8_t>(BLEMidiMessageType::CONTROL_CHANGE) | (channel - 1);
    message[1] = controller;
    message[2] = value;
    
    send_raw_midi(message, 3);
}

void BLEMidController::send_midi_program_change(uint8_t program, uint8_t channel) {
    uint8_t message[2];
    message[0] = static_cast<uint8_t>(BLEMidiMessageType::PROGRAM_CHANGE) | (channel - 1);
    message[1] = program;
    
    send_raw_midi(message, 2);
}

void BLEMidController::send_midi_pitch_bend(uint16_t pitch, uint8_t channel) {
    uint8_t message[3];
    message[0] = static_cast<uint8_t>(BLEMidiMessageType::PITCH_BEND) | (channel - 1);
    message[1] = pitch & 0x7F;        // LSB
    message[2] = (pitch >> 7) & 0x7F; // MSB
    
    send_raw_midi(message, 3);
}

void BLEMidController::send_raw_midi(const uint8_t* data, uint16_t length) {
    if (!connection_state.connected || length == 0) {
        return;
    }
    
    // Add to buffer for transmission
    buffer_write(data, length);
    
    // Try to send immediately if buffer is not full
    if (midi_buffer.count >= length) {
        uint8_t tx_buffer[ble_config::COMMAND_BUFFER_SIZE];
        uint16_t tx_length = buffer_read(tx_buffer, sizeof(tx_buffer));
        
        if (tx_length > 0) {
            send_command(BLECommand::MIDI_DATA, tx_buffer, tx_length);
        }
    }
}

// ============================================================================
// Status Reporting
// ============================================================================

uint8_t BLEMidController::get_battery_level() const {
    // This would read from the battery monitoring system
    return 2; // Default to middle level
}

uint8_t BLEMidController::get_signal_strength() const {
    // This would read RSSI from ESP32
    return 0; // Unknown
}

bool BLEMidController::is_advertising() const {
    return connection_state.advertising;
}

// ============================================================================
// Configuration
// ============================================================================

void BLEMidController::set_device_name(const char* name) {
    strncpy((char*)connection_state.device_name, name, sizeof(connection_state.device_name) - 1);
    connection_state.device_name[sizeof(connection_state.device_name) - 1] = '\0';
    
    // Send name to ESP32
    send_command(BLECommand::SET_NAME, reinterpret_cast<const uint8_t*>(name), strlen(name));
}

void BLEMidController::set_connection_interval(uint16_t min_interval, uint16_t max_interval) {
    connection_state.connection_interval = min_interval;
    
    // Send configuration to ESP32
    uint8_t config[4];
    config[0] = min_interval & 0xFF;
    config[1] = (min_interval >> 8) & 0xFF;
    config[2] = max_interval & 0xFF;
    config[3] = (max_interval >> 8) & 0xFF;
    
    send_command(BLECommand::SET_NAME, config, sizeof(config));
}

// ============================================================================
// Private Methods
// ============================================================================

void BLEMidController::process_uart_data() {
    while (ble_serial.available() > 0) {
        uint8_t byte = ble_serial.read();
        
        // Simple protocol: first byte is command, rest is data
        // This is a simplified implementation - real ESP32 would use proper framing
        
        switch (static_cast<BLECommand>(byte)) {
            case BLECommand::CONNECT:
                connection_state.connected = true;
                connection_state.advertising = false;
                break;
                
            case BLECommand::DISCONNECT:
                connection_state.connected = false;
                break;
                
            case BLECommand::MIDI_DATA:
                // Handle incoming MIDI data from host
                // For now, just forward to USB MIDI
                break;
                
            case BLECommand::HEARTBEAT:
                connection_state.last_heartbeat = millis();
                break;
                
            default:
                // Unknown command - ignore
                break;
        }
    }
}

void BLEMidController::send_command(BLECommand cmd, const uint8_t* data, uint16_t length) {
    ble_serial.write(static_cast<uint8_t>(cmd));
    
    if (data && length > 0) {
        ble_serial.write(data, length);
    }
}

void BLEMidController::handle_ble_message(const uint8_t* data, uint16_t length) {
    // Process incoming BLE MIDI message
    // This would parse the message and forward to USB MIDI or internal processing
    
    if (length >= 3) {
        uint8_t status = data[0];
        uint8_t param1 = data[1];
        uint8_t param2 = data[2];
        
        // Forward to USB MIDI for processing by main firmware
        // This is a placeholder - real implementation would integrate with MIDI library
    }
}

void BLEMidController::send_heartbeat() {
    send_command(BLECommand::HEARTBEAT);
}

void BLEMidController::update_connection_status() {
    // Check for connection timeout
    if (connection_state.connected) {
        uint32_t current_time = millis();
        if (current_time - connection_state.last_heartbeat > ble_config::SUPERVISION_TIMEOUT * 1000) {
            // Connection timed out
            connection_state.connected = false;
            connection_state.advertising = true;
            
            // Restart advertising
            start_advertising();
        }
    }
}

// ============================================================================
// Buffer Management
// ============================================================================

bool BLEMidController::buffer_write(const uint8_t* data, uint16_t length) {
    if (midi_buffer.count + length > ble_config::MIDI_BUFFER_SIZE) {
        return false; // Buffer full
    }
    
    for (uint16_t i = 0; i < length; i++) {
        midi_buffer.data[midi_buffer.head] = data[i];
        midi_buffer.head = (midi_buffer.head + 1) % ble_config::MIDI_BUFFER_SIZE;
        midi_buffer.count++;
    }
    
    return true;
}

uint16_t BLEMidController::buffer_read(uint8_t* data, uint16_t max_length) {
    uint16_t bytes_to_read = min(max_length, midi_buffer.count);
    
    for (uint16_t i = 0; i < bytes_to_read; i++) {
        data[i] = midi_buffer.data[midi_buffer.tail];
        midi_buffer.tail = (midi_buffer.tail + 1) % ble_config::MIDI_BUFFER_SIZE;
        midi_buffer.count--;
    }
    
    return bytes_to_read;
}

void BLEMidController::buffer_clear() {
    midi_buffer.head = 0;
    midi_buffer.tail = 0;
    midi_buffer.count = 0;
}

// ============================================================================
// MIDI Message Construction
// ============================================================================

uint16_t BLEMidController::construct_midi_message(uint8_t* buffer, BLEMidiMessageType type,
                                                 uint8_t param1, uint8_t param2, uint8_t channel) {
    uint8_t status = static_cast<uint8_t>(type) | (channel - 1);
    
    switch (type) {
        case BLEMidiMessageType::NOTE_OFF:
        case BLEMidiMessageType::NOTE_ON:
        case BLEMidiMessageType::POLY_AT:
        case BLEMidiMessageType::CONTROL_CHANGE:
            buffer[0] = status;
            buffer[1] = param1;
            buffer[2] = param2;
            return 3;
            
        case BLEMidiMessageType::PROGRAM_CHANGE:
        case BLEMidiMessageType::CHANNEL_AT:
            buffer[0] = status;
            buffer[1] = param1;
            return 2;
            
        case BLEMidiMessageType::PITCH_BEND:
            buffer[0] = status;
            buffer[1] = param1 & 0x7F;
            buffer[2] = (param1 >> 7) & 0x7F;
            return 3;
            
        default:
            return 0; // Unsupported message type
    }
}

// ============================================================================
// Utility Methods
// ============================================================================

void BLEMidController::send_string(const char* str) {
    ble_serial.print(str);
}

bool BLEMidController::wait_for_ack(uint32_t timeout_ms) {
    uint32_t start_time = millis();
    
    while (millis() - start_time < timeout_ms) {
        if (ble_serial.available() > 0) {
            uint8_t response = ble_serial.read();
            if (response == 0x06) { // ACK command
                return true;
            }
        }
    }
    
    return false; // Timeout
}