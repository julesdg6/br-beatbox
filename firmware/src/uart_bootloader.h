/**
 * UART Bootloader Protocol for BR-BeatBox
 * 
 * Lightweight bootloader protocol for firmware updates via UART.
 * Designed to work with ESP32 as the upload master.
 */

#ifndef UART_BOOTLOADER_H
#define UART_BOOTLOADER_H

#include <Arduino.h>

// ============================================================================
// Protocol Constants
// ============================================================================

namespace bootloader {
    // Protocol commands
    constexpr uint8_t CMD_PING = 0x01;
    constexpr uint8_t CMD_ERASE = 0x02;
    constexpr uint8_t CMD_WRITE = 0x03;
    constexpr uint8_t CMD_VERIFY = 0x04;
    constexpr uint8_t CMD_RESET = 0x05;
    constexpr uint8_t CMD_GET_VERSION = 0x06;
    constexpr uint8_t CMD_ENTER_BOOTLOADER = 0x10;
    
    // Response codes
    constexpr uint8_t ACK = 0x06;
    constexpr uint8_t NAK = 0x15;
    constexpr uint8_t READY = 0x18;
    constexpr uint8_t ERROR = 0x13;
    
    // Packet structure
    constexpr uint8_t MAX_PACKET_SIZE = 256;
    constexpr uint8_t HEADER_SIZE = 4;  // CMD + SEQ + LEN(2)
    constexpr uint8_t CHECKSUM_SIZE = 2;
    
    // Timing
    constexpr uint32_t RESPONSE_TIMEOUT_MS = 1000;
    constexpr uint32_t ERASE_TIMEOUT_MS = 10000;
    constexpr uint32_t WRITE_TIMEOUT_MS = 100;
    
    // Memory layout for ATmega32U4
    constexpr uint32_t FLASH_START = 0x0000;
    constexpr uint32_t BOOTLOADER_SIZE = 512;  // Reserve first 512 bytes
    constexpr uint32_t APP_START = BOOTLOADER_SIZE;
}

// ============================================================================
// Packet Structures
// ============================================================================

struct __attribute__((packed)) BootloaderHeader {
    uint8_t command;
    uint8_t sequence;
    uint16_t length;  // Data length (little endian)
};

struct __attribute__((packed)) BootloaderPacket {
    BootloaderHeader header;
    uint8_t data[bootloader::MAX_PACKET_SIZE];
    uint16_t checksum;  // CRC16-CCITT
};

// ============================================================================
// Bootloader State
// ============================================================================

enum class BootloaderState : uint8_t {
    IDLE,
    READY,
    ERASING,
    WRITING,
    VERIFYING,
    COMPLETE,
    ERROR
};

struct BootloaderStatus {
    BootloaderState state;
    uint32_t bytes_written;
    uint32_t total_size;
    uint8_t last_error;
    uint8_t sequence_number;
};

// ============================================================================
// CRC16 Implementation
// ============================================================================

class CRC16 {
public:
    static uint16_t calculate(const uint8_t* data, uint16_t length);
    
private:
    static const uint16_t crc_table[256];
};

// ============================================================================
// Bootloader Client (for ESP32)
// ============================================================================

class BootloaderClient {
public:
    BootloaderClient(HardwareSerial& uart, uint8_t reset_pin);
    
    // Initialize connection to target
    bool connect();
    
    // Enter bootloader mode on target
    bool enterBootloader();
    
    // Erase flash memory
    bool eraseFlash(uint32_t start_address, uint32_t size);
    
    // Write firmware data
    bool writeFirmware(const uint8_t* data, uint32_t size);
    
    // Verify written data
    bool verifyFirmware(uint32_t start_address, uint32_t size);
    
    // Reset target to run new firmware
    bool resetTarget();
    
    // Get target version info
    bool getVersion(uint8_t* version_buffer, uint8_t max_length);
    
    // Get current status
    BootloaderStatus getStatus() const { return status; }
    
    // Check if connected
    bool isConnected() const { return connected; }

private:
    HardwareSerial& uart;
    uint8_t reset_pin;
    BootloaderStatus status;
    bool connected;
    
    // Internal methods
    bool sendPacket(uint8_t command, const uint8_t* data = nullptr, uint16_t length = 0);
    bool receivePacket(BootloaderPacket& packet);
    bool waitForResponse(uint8_t expected_response, uint32_t timeout_ms);
    uint8_t calculateChecksum(const uint8_t* data, uint16_t length);
    
    // Progress tracking
    void updateProgress(uint32_t written, uint32_t total);
};

// ============================================================================
// Bootloader Server (for ATmega32U4)
// ============================================================================

class BootloaderServer {
public:
    BootloaderServer(HardwareSerial& uart);
    
    // Initialize bootloader
    void begin();
    
    // Main loop - call frequently
    void update();
    
    // Check if in bootloader mode
    bool isInBootloaderMode() const;
    
    // Force exit bootloader mode
    void exitBootloader();

private:
    HardwareSerial& uart;
    BootloaderStatus status;
    bool bootloader_mode;
    
    // Internal methods
    void processCommand(const BootloaderPacket& packet);
    void sendResponse(uint8_t response_code);
    void handleErase(const BootloaderPacket& packet);
    void handleWrite(const BootloaderPacket& packet);
    void handleVerify(const BootloaderPacket& packet);
    void handleReset();
    void handleGetVersion();
    
    // Flash memory operations
    bool eraseFlashSector(uint32_t address);
    bool writeFlashPage(uint32_t address, const uint8_t* data, uint16_t length);
    bool verifyFlashPage(uint32_t address, const uint8_t* expected_data, uint16_t length);
};

// ============================================================================
// Firmware Update Manager
// ============================================================================

class FirmwareUpdater {
public:
    FirmwareUpdater(HardwareSerial& debug_uart, HardwareSerial& target_uart, uint8_t reset_pin);
    
    // Update firmware from file or memory
    bool updateFromMemory(const uint8_t* firmware_data, uint32_t size);
    bool updateFromFile(const char* filename);
    
    // Get update progress (0-100)
    uint8_t getProgress() const;
    
    // Check if update is in progress
    bool isUpdating() const { return updating; }

private:
    HardwareSerial& debug_uart;
    BootloaderClient client;
    bool updating;
    uint8_t progress;
    
    // Internal methods
    bool validateFirmware(const uint8_t* data, uint32_t size);
    void reportProgress(uint32_t current, uint32_t total);
};

#endif // UART_BOOTLOADER_H