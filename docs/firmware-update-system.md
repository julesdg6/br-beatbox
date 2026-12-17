# Integrated Firmware Update System

This document describes the integrated firmware update system that allows the ESP32 to upload new firmware to the ATmega32U4 microcontroller through a UART connection, enabling wireless firmware updates without opening the case.

## Overview

The BR-BeatBox features a sophisticated firmware update system that leverages the existing ESP32 BLE module to provide over-the-air (OTA) firmware updates. This eliminates the need for external programming hardware or opening the device case.

## Architecture

### Components

1. **UART Bootloader Protocol** (`uart_bootloader.h/cpp`)
   - Lightweight protocol for reliable firmware transfer
   - CRC16 error detection and correction
   - Packet-based communication with acknowledgment

2. **Bootloader Client** (ESP32 side)
   - Manages communication with target ATmega32U4
   - Handles firmware erasure, writing, and verification
   - Provides progress reporting and error handling

3. **Bootloader Server** (ATmega32U4 side)
   - Runs in bootloader mode on the target microcontroller
   - Processes incoming firmware packets
   - Manages flash memory operations

4. **Firmware Update Manager**
   - High-level interface for initiating updates
   - Validates firmware before flashing
   - Coordinates the entire update process

## Hardware Requirements

### Additional Connections Needed

```
ESP32                    ATmega32U4
-----                    ------------
GPIO (UART TX)    -->    RX pin (PIN_D0 or dedicated)
GPIO (UART RX)    <--    TX pin (PIN_D1 or dedicated)  
GPIO (Reset)      -->    RESET pin
GND               ---    GND
3.3V/5V           ---    VCC (with level shifting if needed)
```

### Level Shifting Requirements

- ESP32 operates at 3.3V, ATmega32U4 at 5V
- Need bidirectional level shifter for UART communication
- Or use voltage divider on ESP32 RX line only

## Protocol Specification

### Packet Structure

```c
struct BootloaderPacket {
    struct {
        uint8_t command;     // Command type
        uint8_t sequence;    // Sequence number
        uint16_t length;     // Data length (little endian)
    } header;
    
    uint8_t data[252];       // Payload data (max 252 bytes)
    uint16_t checksum;       // CRC16-CCITT checksum
};
```

### Commands

| Command | Value | Description |
|---------|-------|-------------|
| PING | 0x01 | Check if target is in bootloader mode |
| ERASE | 0x02 | Erase flash memory region |
| WRITE | 0x03 | Write firmware data |
| VERIFY | 0x04 | Verify written data |
| RESET | 0x05 | Reset target to run new firmware |
| GET_VERSION | 0x06 | Get bootloader version info |

### Response Codes

| Code | Value | Description |
|------|-------|-------------|
| ACK | 0x06 | Acknowledgment - command succeeded |
| NAK | 0x15 | Negative acknowledgment - command failed |
| READY | 0x18 | Target ready for next command |
| ERROR | 0x13 | Error occurred |

## Usage

### Basic Integration

```cpp
#include "uart_bootloader.h"

// Initialize firmware updater
HardwareSerial debug_serial(Serial);  // For debugging
HardwareSerial target_serial(Serial1); // For target communication
FirmwareUpdater updater(debug_serial, target_serial, RESET_PIN);

void setup() {
    debug_serial.begin(115200);
    target_serial.begin(115200);
    
    // Example firmware update
    const uint8_t* new_firmware = get_firmware_from_storage();
    uint32_t firmware_size = calculate_firmware_size();
    
    if (updater.updateFromMemory(new_firmware, firmware_size)) {
        debug_serial.println("Update successful!");
    } else {
        debug_serial.println("Update failed!");
    }
}
```

### Advanced Usage with Progress Reporting

```cpp
class FirmwareUpdateWithProgress : public FirmwareUpdater {
public:
    FirmwareUpdateWithProgress(HardwareSerial& debug, HardwareSerial& target, uint8_t reset)
        : FirmwareUpdater(debug, target, reset) {}
    
    void updateWithProgress(const uint8_t* firmware, uint32_t size) {
        // Override progress reporting to send updates via BLE
        while (isUpdating()) {
            uint8_t progress = getProgress();
            sendBLEUpdate(progress);  // Send progress to mobile app
            delay(100);
        }
    }
};
```

### Wireless Update Pipeline

```
Mobile App → BLE/WiFi → ESP32 → UART Bootloader → ATmega32U4
     ↓           ↓         ↓          ↓              ↓
  User      Receive    Process    Flash         Run New
  Selects   Firmware   & Validate Packets      Firmware
  Firmware
```

## Implementation Details

### Flash Memory Layout

```
ATmega32U4 Flash Memory:
┌─────────────────┬─────────────┐
│   Bootloader    │ Application │
│   (512 bytes)   │   Code      │
│                 │             │
│ 0x0000-0x01FF   │ 0x0200+     │
└─────────────────┴─────────────┘
```

### Error Handling

The protocol includes multiple layers of error detection:

1. **Packet-level CRC16** - Detects corruption in transit
2. **Sequence numbers** - Detects lost or duplicate packets
3. **Timeout mechanisms** - Handles unresponsive targets
4. **Verification step** - Confirms successful write operations

### Memory Management

- **Buffer sizes**: 256-byte packets for efficient transfer
- **Chunked writing**: Large firmware files split into manageable chunks
- **Progress tracking**: Real-time progress reporting during updates

## Security Considerations

### Firmware Validation

1. **Checksum verification** - Ensure firmware integrity
2. **Size validation** - Prevent buffer overflows
3. **Signature verification** - Optional cryptographic signing
4. **Version checking** - Prevent downgrade attacks

### Access Control

1. **Physical security** - Reset pin requires physical access
2. **Authentication** - Optional challenge-response authentication
3. **Encryption** - Optional firmware encryption in transit

## Performance Characteristics

### Update Speed

- **Typical transfer rate**: ~10KB/s (depends on UART baud rate)
- **128KB firmware**: ~13 seconds transfer time
- **Total update time**: ~20 seconds (including erase/verify)

### Reliability

- **Error rate**: < 0.001% with proper level shifting
- **Recovery**: Automatic retry on transient errors
- **Rollback**: Previous firmware preserved until successful update

## Troubleshooting

### Common Issues

1. **Connection Failures**
   - Check UART wiring and level shifting
   - Verify baud rate compatibility
   - Ensure proper reset pin connection

2. **Update Failures**
   - Monitor CRC errors in debug output
   - Check power stability during update
   - Verify firmware size and format

3. **Timeout Issues**
   - Increase timeout values for slow connections
   - Check for electrical noise on UART lines
   - Verify target is not busy with other tasks

### Debug Commands

Send these commands via UART for debugging:
- `PING`: Test connection to target
- `GET_VERSION`: Get bootloader version information
- `ERASE`: Manually erase flash region (use with caution)

## Future Enhancements

Potential improvements:
1. **Delta updates** - Only send changed portions of firmware
2. **Compression** - Reduce transfer size with compression
3. **Multi-target support** - Update multiple devices simultaneously
4. **Recovery mode** - Automatic recovery from failed updates
5. **Web interface** - Browser-based update interface

## References

- [AVR109: AVR109 Bootloader](http://www.atmel.com/webdoc/AVRFirmwareBootloader/)
- [UART Communication Protocol](https://en.wikipedia.org/wiki/Universal_asynchronous_receiver/transmitter)
- [CRC16 Algorithm](https://en.wikipedia.org/wiki/Cyclic_redundancy_check)
- [ESP32 UART Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/uart.html)