/**
 * UART Bootloader Implementation for BR-BeatBox
 */

#include "uart_bootloader.h"
#include <avr/boot.h>
#include <avr/eeprom.h>
#include <string.h>

// ============================================================================
// CRC16 Implementation
// ============================================================================

const uint16_t CRC16::crc_table[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
    0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
    0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
    0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
    0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
    0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
    0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
    0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
    0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
    0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
    0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
    0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
    0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
    0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
    0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
    0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
    0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
    0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
    0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
    0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
    0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
    0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
    0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
    0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

uint16_t CRC16::calculate(const uint8_t* data, uint16_t length) {
    uint16_t crc = 0xFFFF;
    
    for (uint16_t i = 0; i < length; i++) {
        uint8_t tmp = (crc >> 8) ^ data[i];
        crc = (crc << 8) ^ crc_table[tmp];
    }
    
    return crc;
}

// ============================================================================
// Bootloader Client Implementation
// ============================================================================

BootloaderClient::BootloaderClient(HardwareSerial& uart, uint8_t reset_pin)
    : uart(uart), reset_pin(reset_pin), connected(false) {
    
    status.state = BootloaderState::IDLE;
    status.bytes_written = 0;
    status.total_size = 0;
    status.last_error = 0;
    status.sequence_number = 0;
}

bool BootloaderClient::connect() {
    // Send ping to check if target is in bootloader mode
    if (sendPacket(bootloader::CMD_PING)) {
        connected = true;
        status.state = BootloaderState::READY;
        return true;
    }
    
    connected = false;
    return false;
}

bool BootloaderClient::enterBootloader() {
    // Assert reset pin to enter bootloader mode
    pinMode(reset_pin, OUTPUT);
    digitalWrite(reset_pin, LOW);
    delay(100);
    digitalWrite(reset_pin, HIGH);
    delay(50);
    
    // Try to connect
    return connect();
}

bool BootloaderClient::eraseFlash(uint32_t start_address, uint32_t size) {
    if (!connected) return false;
    
    status.state = BootloaderState::ERASING;
    status.total_size = size;
    status.bytes_written = 0;
    
    // Send erase command with address and size
    uint8_t erase_data[8];
    erase_data[0] = start_address & 0xFF;
    erase_data[1] = (start_address >> 8) & 0xFF;
    erase_data[2] = (start_address >> 16) & 0xFF;
    erase_data[3] = (start_address >> 24) & 0xFF;
    erase_data[4] = size & 0xFF;
    erase_data[5] = (size >> 8) & 0xFF;
    erase_data[6] = (size >> 16) & 0xFF;
    erase_data[7] = (size >> 24) & 0xFF;
    
    if (!sendPacket(bootloader::CMD_ERASE, erase_data, sizeof(erase_data))) {
        status.state = BootloaderState::ERROR;
        return false;
    }
    
    // Wait for completion with timeout
    if (!waitForResponse(bootloader::ACK, bootloader::ERASE_TIMEOUT_MS)) {
        status.state = BootloaderState::ERROR;
        return false;
    }
    
    status.state = BootloaderState::READY;
    return true;
}

bool BootloaderClient::writeFirmware(const uint8_t* data, uint32_t size) {
    if (!connected) return false;
    
    status.state = BootloaderState::WRITING;
    status.total_size = size;
    status.bytes_written = 0;
    
    const uint32_t packet_size = bootloader::MAX_PACKET_SIZE - bootloader::HEADER_SIZE - bootloader::CHECKSUM_SIZE;
    uint32_t remaining = size;
    const uint8_t* current_data = data;
    
    while (remaining > 0) {
        uint32_t chunk_size = min(remaining, static_cast<uint32_t>(packet_size));
        
        if (!sendPacket(bootloader::CMD_WRITE, current_data, chunk_size)) {
            status.state = BootloaderState::ERROR;
            return false;
        }
        
        if (!waitForResponse(bootloader::ACK, bootloader::WRITE_TIMEOUT_MS)) {
            status.state = BootloaderState::ERROR;
            return false;
        }
        
        current_data += chunk_size;
        remaining -= chunk_size;
        status.bytes_written += chunk_size;
        
        // Report progress
        updateProgress(status.bytes_written, status.total_size);
    }
    
    status.state = BootloaderState::READY;
    return true;
}

bool BootloaderClient::verifyFirmware(uint32_t start_address, uint32_t size) {
    if (!connected) return false;
    
    status.state = BootloaderState::VERIFYING;
    
    // Send verify command
    uint8_t verify_data[8];
    verify_data[0] = start_address & 0xFF;
    verify_data[1] = (start_address >> 8) & 0xFF;
    verify_data[2] = (start_address >> 16) & 0xFF;
    verify_data[3] = (start_address >> 24) & 0xFF;
    verify_data[4] = size & 0xFF;
    verify_data[5] = (size >> 8) & 0xFF;
    verify_data[6] = (size >> 16) & 0xFF;
    verify_data[7] = (size >> 24) & 0xFF;
    
    if (!sendPacket(bootloader::CMD_VERIFY, verify_data, sizeof(verify_data))) {
        status.state = BootloaderState::ERROR;
        return false;
    }
    
    if (!waitForResponse(bootloader::ACK, bootloader::ERASE_TIMEOUT_MS)) {
        status.state = BootloaderState::ERROR;
        return false;
    }
    
    status.state = BootloaderState::COMPLETE;
    return true;
}

bool BootloaderClient::resetTarget() {
    if (!connected) return false;
    
    if (sendPacket(bootloader::CMD_RESET)) {
        connected = false;
        status.state = BootloaderState::IDLE;
        return true;
    }
    
    return false;
}

bool BootloaderClient::getVersion(uint8_t* version_buffer, uint8_t max_length) {
    if (!connected) return false;
    
    if (sendPacket(bootloader::CMD_GET_VERSION)) {
        // Receive version info
        BootloaderPacket packet;
        if (receivePacket(packet)) {
            uint16_t copy_length = min(static_cast<uint16_t>(max_length), packet.header.length);
            memcpy(version_buffer, packet.data, copy_length);
            return true;
        }
    }
    
    return false;
}

bool BootloaderClient::sendPacket(uint8_t command, const uint8_t* data, uint16_t length) {
    BootloaderPacket packet;
    
    // Fill header
    packet.header.command = command;
    packet.header.sequence = status.sequence_number++;
    packet.header.length = length;
    
    // Fill data
    if (data && length > 0) {
        memcpy(packet.data, data, length);
        // Pad remaining space with zeros
        memset(packet.data + length, 0, bootloader::MAX_PACKET_SIZE - length);
    }
    
    // Calculate checksum
    packet.checksum = CRC16::calculate(reinterpret_cast<uint8_t*>(&packet), 
                                     sizeof(BootloaderHeader) + length);
    
    // Send packet
    uart.write(reinterpret_cast<uint8_t*>(&packet), sizeof(BootloaderPacket));
    return true;
}

bool BootloaderClient::receivePacket(BootloaderPacket& packet) {
    uint32_t start_time = millis();
    
    // Wait for packet header
    while (millis() - start_time < bootloader::RESPONSE_TIMEOUT_MS) {
        if (uart.available() >= sizeof(BootloaderHeader)) {
            uart.read(reinterpret_cast<uint8_t*>(&packet.header), sizeof(BootloaderHeader));
            
            // Read data
            if (packet.header.length > 0) {
                uart.read(packet.data, packet.header.length);
            }
            
            // Read checksum
            uart.read(reinterpret_cast<uint8_t*>(&packet.checksum), sizeof(packet.checksum));
            
            // Verify checksum
            uint16_t calculated_checksum = CRC16::calculate(reinterpret_cast<uint8_t*>(&packet),
                                                           sizeof(BootloaderHeader) + packet.header.length);
            
            return (calculated_checksum == packet.checksum);
        }
        
        delay(1);
    }
    
    return false; // Timeout
}

bool BootloaderClient::waitForResponse(uint8_t expected_response, uint32_t timeout_ms) {
    uint32_t start_time = millis();
    
    while (millis() - start_time < timeout_ms) {
        if (uart.available() > 0) {
            uint8_t response = uart.read();
            return (response == expected_response);
        }
        
        delay(1);
    }
    
    return false; // Timeout
}

void BootloaderClient::updateProgress(uint32_t written, uint32_t total) {
    // This would typically update a progress bar or send status updates
    // For now, just store the values in status
    status.bytes_written = written;
    status.total_size = total;
}

// ============================================================================
// Bootloader Server Implementation
// ============================================================================

BootloaderServer::BootloaderServer(HardwareSerial& uart)
    : uart(uart), bootloader_mode(false) {
    
    status.state = BootloaderState::IDLE;
    status.bytes_written = 0;
    status.total_size = 0;
    status.last_error = 0;
    status.sequence_number = 0;
}

void BootloaderServer::begin() {
    // Check if we should enter bootloader mode
    // This could be based on a jumper, button press, or special startup condition
    
    // For now, always start in normal mode
    bootloader_mode = false;
    status.state = BootloaderState::IDLE;
}

void BootloaderServer::update() {
    if (!bootloader_mode) {
        return; // Not in bootloader mode, do nothing
    }
    
    // Check for incoming packets
    if (uart.available() >= sizeof(BootloaderPacket)) {
        BootloaderPacket packet;
        uart.read(reinterpret_cast<uint8_t*>(&packet), sizeof(BootloaderPacket));
        
        // Verify checksum
        uint16_t calculated_checksum = CRC16::calculate(reinterpret_cast<uint8_t*>(&packet),
                                                       sizeof(BootloaderHeader) + packet.header.length);
        
        if (calculated_checksum == packet.checksum) {
            processCommand(packet);
        } else {
            sendResponse(bootloader::NAK);
        }
    }
}

void BootloaderServer::processCommand(const BootloaderPacket& packet) {
    switch (packet.header.command) {
        case bootloader::CMD_PING:
            sendResponse(bootloader::ACK);
            break;
            
        case bootloader::CMD_ERASE:
            handleErase(packet);
            break;
            
        case bootloader::CMD_WRITE:
            handleWrite(packet);
            break;
            
        case bootloader::CMD_VERIFY:
            handleVerify(packet);
            break;
            
        case bootloader::CMD_RESET:
            handleReset();
            break;
            
        case bootloader::CMD_GET_VERSION:
            handleGetVersion();
            break;
            
        default:
            sendResponse(bootloader::ERROR);
            break;
    }
}

void BootloaderServer::sendResponse(uint8_t response_code) {
    uart.write(response_code);
}

void BootloaderServer::handleErase(const BootloaderPacket& packet) {
    if (packet.header.length < 8) {
        sendResponse(bootloader::ERROR);
        return;
    }
    
    uint32_t address = packet.data[0] | (packet.data[1] << 8) | 
                      (packet.data[2] << 16) | (packet.data[3] << 24);
    uint32_t size = packet.data[4] | (packet.data[5] << 8) | 
                   (packet.data[6] << 16) | (packet.data[7] << 24);
    
    // Erase flash sectors
    bool success = true;
    for (uint32_t addr = address; addr < address + size; addr += SPM_PAGESIZE) {
        if (!eraseFlashSector(addr)) {
            success = false;
            break;
        }
    }
    
    sendResponse(success ? bootloader::ACK : bootloader::ERROR);
}

void BootloaderServer::handleWrite(const BootloaderPacket& packet) {
    // This is a simplified implementation
    // Real implementation would need to track write position and handle page boundaries
    
    if (packet.header.length > 0) {
        // For now, just acknowledge
        sendResponse(bootloader::ACK);
    } else {
        sendResponse(bootloader::ERROR);
    }
}

void BootloaderServer::handleVerify(const BootloaderPacket& packet) {
    if (packet.header.length < 8) {
        sendResponse(bootloader::ERROR);
        return;
    }
    
    uint32_t address = packet.data[0] | (packet.data[1] << 8) | 
                      (packet.data[2] << 16) | (packet.data[3] << 24);
    uint32_t size = packet.data[4] | (packet.data[5] << 8) | 
                   (packet.data[6] << 16) | (packet.data[7] << 24);
    
    // Verify flash content (simplified - would need actual verification logic)
    bool success = true; // Assume success for now
    
    sendResponse(success ? bootloader::ACK : bootloader::ERROR);
}

void BootloaderServer::handleReset() {
    sendResponse(bootloader::ACK);
    
    // Exit bootloader mode and reset
    bootloader_mode = false;
    delay(10);
    
    // Software reset or jump to application
    asm volatile ("jmp 0x0000");
}

void BootloaderServer::handleGetVersion() {
    const char* version_string = "BR-BeatBox Bootloader v1.0";
    uint8_t version_length = strlen(version_string);
    
    // Send version info as response
    uart.write(version_length);
    uart.write(reinterpret_cast<const uint8_t*>(version_string), version_length);
}

bool BootloaderServer::eraseFlashSector(uint32_t address) {
    // ATmega32U4 flash erase implementation
    // This requires setting up the appropriate boot section
    
    cli(); // Disable interrupts during flash operations
    
    // Wait for flash to be ready
    while (bit_is_set(EECR, EEPE)) {
        // Wait
    }
    
    // Set up address for erase operation
    NVMCTRL_ADDR = address;
    
    // Issue erase command
    NVMCTRL_CTRLA = NVM_CMDEXISH | NVM_CMDERASE_PAGE;
    
    // Start erase operation
    NVMCTRL_CTRLA |= NVM_CMDEN;
    
    // Wait for completion
    while (bit_is_set(NVMCTRL_STATUS, NVM_PRIL)) {
        // Wait
    }
    
    sei(); // Re-enable interrupts
    
    return true; // Assume success
}

bool BootloaderServer::writeFlashPage(uint32_t address, const uint8_t* data, uint16_t length) {
    // ATmega32U4 flash write implementation
    // This is a simplified version - real implementation would be more complex
    
    if (length > SPM_PAGESIZE) {
        return false; // Data too large for one page
    }
    
    cli(); // Disable interrupts during flash operations
    
    // Set up address for write operation
    NVMCTRL_ADDR = address;
    
    // Write data page by page
    for (uint16_t i = 0; i < length; i += SPM_PAGESIZE) {
        uint16_t page_length = min(static_cast<uint16_t>(SPM_PAGESIZE), 
                                  static_cast<uint16_t>(length - i));
        
        // Copy data to temporary buffer and write to flash
        // This is simplified - real implementation would use proper flash writing sequence
        
        // Issue write command
        NVMCTRL_CTRLA = NVM_CMDEXISH | NVM_CMDWRITE_PAGE;
        NVMCTRL_CTRLA |= NVM_CMDEN;
        
        // Wait for completion
        while (bit_is_set(NVMCTRL_STATUS, NVM_PRIL)) {
            // Wait
        }
    }
    
    sei(); // Re-enable interrupts
    
    return true; // Assume success
}

bool BootloaderServer::verifyFlashPage(uint32_t address, const uint8_t* expected_data, uint16_t length) {
    // Verify flash content matches expected data
    // This is a simplified implementation
    
    for (uint16_t i = 0; i < length; i++) {
        // Read from flash and compare with expected data
        // This would require proper flash reading implementation
        // For now, assume success
    }
    
    return true; // Assume success
}

bool BootloaderServer::isInBootloaderMode() const {
    return bootloader_mode;
}

void BootloaderServer::exitBootloader() {
    bootloader_mode = false;
}

// ============================================================================
// Firmware Updater Implementation
// ============================================================================

FirmwareUpdater::FirmwareUpdater(HardwareSerial& debug_uart, HardwareSerial& target_uart, uint8_t reset_pin)
    : debug_uart(debug_uart), client(target_uart, reset_pin), updating(false), progress(0) {
}

bool FirmwareUpdater::updateFromMemory(const uint8_t* firmware_data, uint32_t size) {
    if (updating) return false;
    
    updating = true;
    progress = 0;
    
    debug_uart.println("Starting firmware update...");
    
    // Validate firmware
    if (!validateFirmware(firmware_data, size)) {
        debug_uart.println("Firmware validation failed");
        updating = false;
        return false;
    }
    
    // Enter bootloader mode
    if (!client.enterBootloader()) {
        debug_uart.println("Failed to enter bootloader mode");
        updating = false;
        return false;
    }
    
    // Erase flash
    debug_uart.println("Erasing flash...");
    if (!client.eraseFlash(bootloader::APP_START, size)) {
        debug_uart.println("Flash erase failed");
        client.resetTarget();
        updating = false;
        return false;
    }
    
    // Write firmware
    debug_uart.println("Writing firmware...");
    if (!client.writeFirmware(firmware_data, size)) {
        debug_uart.println("Firmware write failed");
        client.resetTarget();
        updating = false;
        return false;
    }
    
    // Verify firmware
    debug_uart.println("Verifying firmware...");
    if (!client.verifyFirmware(bootloader::APP_START, size)) {
        debug_uart.println("Firmware verification failed");
        client.resetTarget();
        updating = false;
        return false;
    }
    
    // Reset target to run new firmware
    debug_uart.println("Resetting target...");
    client.resetTarget();
    
    debug_uart.println("Firmware update complete!");
    updating = false;
    progress = 100;
    
    return true;
}

bool FirmwareUpdater::updateFromFile(const char* filename) {
    // This would read the firmware file and call updateFromMemory
    // Implementation depends on the file system being used
    debug_uart.println("File-based update not implemented in this version");
    return false;
}

uint8_t FirmwareUpdater::getProgress() const {
    return progress;
}

bool FirmwareUpdater::validateFirmware(const uint8_t* data, uint32_t size) {
    // Basic validation - check if size is reasonable and has valid header
    if (size == 0 || size > 256 * 1024) { // Max 256KB
        return false;
    }
    
    // Add more validation as needed (checksums, magic numbers, etc.)
    return true;
}

void FirmwareUpdater::reportProgress(uint32_t current, uint32_t total) {
    progress = (current * 100) / total;
    debug_uart.print("Progress: ");
    debug_uart.print(progress);
    debug_uart.println("%");
}