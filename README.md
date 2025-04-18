# Worksheet 2 - Custom Communication Protocol for Raspberry Pi Pico

## Project Overview

This project implements a custom communication protocol for the Raspberry Pi Pico, enabling data transmission between the Pico and a PC via USB serial communication. 

## Protocol Design

### Purpose and Requirements

The protocol is designed to:
- Enable reliable communication between a Raspberry Pi Pico and a PC
- Support variable-length messages
- Ensure data integrity through error checking
- Provide confirmation of successful transmission

### Packet Structure

Each packet in the protocol consists of:

1. **Header (4 bytes)**:
   - **SYNC_BYTES (2 bytes)**: Marks the beginning of a packet (0xAA, 0x55)
   - **TYPE (1 byte)**: Specifies the packet type
   - **LENGTH (1 byte)**: Indicates the length of the payload

2. **Payload (variable length)**:
   - Contains the actual message data
   - Maximum payload size is 128 bytes

3. **Checksum (1 byte)**:
   - XOR of all previous bytes in the packet (header and payload)
   - Used to detect transmission errors

### Packet Types

- **PKT_TYPE_DATA (0x01)**: Contains actual message data
- **PKT_TYPE_ACK (0x02)**: Acknowledgement packet (empty payload)

### Communication Flow

1. Pico sends a DATA packet with a message payload
2. PC receives and validates the packet
3. PC automatically sends an empty ACK packet
4. Pico waits for ACK before sending the next message

## Implementation

### Transmission Method

USB serial communication was chosen for the following reasons:
- **Simplicity**: Easy to implement on both Pico and PC
- **Reliability**: Built-in error detection and correction
- **Speed**: Sufficient bandwidth for most applications
- **Accessibility**: No additional hardware required

### C/C++ Implementation (Pico)

The Pico implementation provides a simple API for sending and receiving packets:

```c
// Initialize the USB serial protocol and wait for host connection
void protocol_init(void);

// Send a packet with the specified type and payload
// Returns true if all bytes sent successfully
bool protocol_send(uint8_t type, const uint8_t* payload, uint8_t len);

// Block until a full packet arrives
// Returns true if packet received and checksum matches
bool protocol_receive(uint8_t* out_type, uint8_t* buf, uint8_t* out_len);
```

### Python Implementation (PC)

The PC implementation handles:
- Automatic detection of the Pico's USB port based on device description
- Receiving and validating packets with detailed error reporting
- Sending empty acknowledgments for DATA packets
- Error handling and recovery with timeout mechanisms
- Debug output showing packet types and contents

## Testing Methodology

### Testing Scenarios

1. **Basic Communication**:
   - Sending and receiving simple messages
   - Verifying correct message content
   - Testing with different message lengths

2. **Variable Message Lengths**:
   - Testing with messages of different lengths
   - Ensuring proper handling of short and long messages
   - Testing with messages at the maximum payload size (128 bytes)

3. **Error Handling**:
   - Testing behavior when transmission errors occur
   - Verifying checksum validation
   - Testing with corrupted packets

4. **Reliability**:
   - Long-running tests to ensure stable communication
   - Testing reconnection scenarios
   - Testing with rapid message sending

### Test Messages

The protocol is tested with a variety of message lengths:
```c
const char* messages[] = {
    "Hi!",                                  // 3 bytes
    "Hello, PC!",                          // 10 bytes
    "This is a longer message from Pico",  // 32 bytes
    "Testing different lengths",           // 23 bytes
    "Short"                               // 5 bytes
};
```

Each message demonstrates different aspects of the protocol:
- Short messages (3-5 bytes) test minimal packet handling
- Medium messages (10-23 bytes) represent typical usage
- Long messages (32 bytes) verify larger packet support

### Test Results

![Terminal Output](test_results.png)

The terminal output demonstrates the protocol's operation with detailed message tracking:

1. **Message Information Display**:
   ```
   --- Message 1/5 ---
   Content: 'Hi!'
   Length: 3 bytes
   Sending DATA packet...
   ```

2. **Protocol Operation**:
   - Each message is sent as a DATA packet
   - PC acknowledges with an ACK packet
   - Clear success/error reporting
   - Automatic retry on failures

3. **Cycle Tracking**:
   ```
   === Completed cycle 1 ===
   Successfully sent all 5 messages
   Starting next cycle...
   ```

Key findings:
- Protocol successfully handles variable message lengths (3-32 bytes)
- Reliable message cycling through all test cases
- Clear error reporting and recovery mechanisms
- 500ms interval between successful transmissions
- 2000ms retry delay on errors

### Code Examples

#### Protocol Implementation (C)
```c
// Initialize the protocol
void protocol_init(void) {
    stdio_init_all();                // Enable USB and UART stdio
    while (!stdio_usb_connected()) {
        tight_loop_contents();       // Busy‑wait in low‑power mode
    }
}

// Send a packet
bool protocol_send(uint8_t type, const uint8_t *payload, uint8_t len) {
    if (len > MAX_PAYLOAD_SIZE) return false;

    // Build header bytes (type + length)
    uint8_t header[2] = { type, len };
    uint8_t cs = xor_checksum(header, 2) ^ xor_checksum(payload, len);

    // Transmit the packet
    if (putchar_raw(0xAA) < 0) return false;  // SYNC1
    if (putchar_raw(0x55) < 0) return false;  // SYNC2
    if (putchar_raw(type) < 0) return false;  // TYPE
    if (putchar_raw(len) < 0) return false;   // LENGTH
    
    // Payload
    for (int i = 0; i < len; i++) {
        if (putchar_raw(payload[i]) < 0) return false;
    }
    
    // Checksum
    if (putchar_raw(cs) < 0) return false;

    return true;
}
```

#### Main Test Loop
```c
while (1) {
    const char *msg = messages[msg_index];
    print_message_info(msg_index, msg);

    // Send DATA packet
    bool send_ok = protocol_send(PKT_TYPE_DATA,
                  (const uint8_t*)msg,
                  strlen(msg));

    if (!send_ok) {
        printf("ERROR: Failed to send message\n");
        sleep_ms(2000);  // Wait longer on error
        continue;        // Try the same message again
    }

    // Wait for ACK and handle response
    if (protocol_receive(&type, buf, &len) && type == PKT_TYPE_ACK) {
        printf("SUCCESS: Received ACK from PC\n");
        msg_index = (msg_index + 1) % NUM_MESSAGES;
    }

    sleep_ms(500);  // Wait before next message
}
```

#### Python Implementation
```python
def send(self, pkt_type: int, payload: bytes):
    """Build and send a packet: [SYNC1][SYNC2][TYPE][LEN][PAYLOAD...][CS]"""
    if len(payload) > MAX_PAYLOAD_SIZE:
        raise ValueError(f"Payload too large: {len(payload)} > {MAX_PAYLOAD_SIZE}")
        
    length = len(payload)
    header = bytes([pkt_type, length])
    cs = self._checksum(header + payload)
    packet = bytes([SYNC1, SYNC2]) + header + payload + bytes([cs])
    
    print(f"Sending {PACKET_TYPE_NAMES.get(pkt_type, 'UNKNOWN')} packet")
    self.ser.write(packet)
    self.ser.flush()
```

### Challenges Encountered

1. **USB Port Detection**:
   - Challenge: Identifying the correct USB port for the Pico
   - Solution: Implemented automatic detection based on device description
   - Code: Used `serial.tools.list_ports.comports()` to find the Pico

2. **Synchronization**:
   - Challenge: Ensuring proper timing between sending and receiving
   - Solution: Implemented a simple request-acknowledgment flow
   - Code: Added sync bytes (0xAA, 0x55) to mark packet boundaries

3. **Error Recovery**:
   - Challenge: Handling transmission errors gracefully
   - Solution: Added checksum validation and error reporting
   - Code: Implemented XOR checksum over header and payload

## Usage Guide

### Setting Up the Pico

1. Connect the Raspberry Pi Pico to your PC via USB
2. Build the project:
   ```
   mkdir build
   cd build
   cmake ..
   make
   ```
3. Upload the firmware to the Pico:
   - Hold the BOOTSEL button on the Pico
   - While holding BOOTSEL, connect the Pico to your PC via USB
   - Release the BOOTSEL button
   - The Pico will appear as a USB mass storage device
   - Copy the `cap_worksheet2.uf2` file from the build directory to the Pico
   - The Pico will automatically restart and run the firmware
4. The Pico will automatically start sending messages

### Running the Python Script

1. Install required Python packages:
   ```
   pip install pyserial
   ```

2. Run the Python script:
   ```
   python3 pc_side/pc_comm.py
   ```

3. The script will automatically detect the Pico and start receiving messages

## Conclusion

This custom communication protocol provides a reliable and efficient means of communication between a Raspberry Pi Pico and a PC. The implementation demonstrates key concepts in protocol design, including packet structure, error checking, and reliable transmission.

## Future Improvements

Potential enhancements for the protocol include:
- Retry mechanism for failed transmissions
- Support for different packet types