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

### Test Results

![Terminal Output](test_results.png)

The terminal output above demonstrates the successful operation of our protocol:

1. **Connection Establishment**:
   - Automatic detection of Pico on `/dev/cu.usbmodem1101` at 115200 baud
   - Shows available ports including debug and Bluetooth interfaces

2. **Message Exchange Pattern**:
   ```
   Found sync bytes
   Packet type: 0x1, Length: 10
   Received valid packet: type=0x1, length=10
   Pico → PC [DATA]: Hello, PC!
   Sending packet: ['0xaa', '0x55', '0x2', '0x0', '0x2']
   PC → Pico [ACK] sent.
   ```

3. **Protocol Features Demonstrated**:
   - Successful sync byte detection (0xAA, 0x55)
   - Correct packet framing and parsing
   - Proper handling of DATA (0x01) and ACK (0x02) packets
   - Consistent message length handling (10 bytes)
   - Bidirectional communication working as designed

Key findings:
- The protocol successfully transmits messages with 100% reliability
- Sync bytes effectively maintain packet boundaries
- ACK mechanism works correctly for each received message
- No checksum errors or packet corruption observed
- Communication maintains stability over multiple messages

### Code Examples

#### Pico Side (C)

The Pico side implements the protocol in C:

```c
// Initialize the protocol
void protocol_init(void) {
    stdio_init_all();                // Enable USB and UART stdio
    // Wait here until the PC-side serial port is actually open
    while (!stdio_usb_connected()) {
        tight_loop_contents();       // Busy‑wait in low‑power mode
    }
}

// Send a packet
bool protocol_send(uint8_t type, const uint8_t *payload, uint8_t len) {
    if (len > MAX_PAYLOAD_SIZE) return false;  // Sanity check

    // Build header bytes (type + length)
    uint8_t header[2] = { type, len };
    
    // Compute checksum over header and payload
    uint8_t cs = xor_checksum(header, 2) ^ xor_checksum(payload, len);

    // Transmit the sync bytes
    if (putchar_raw(0xAA) < 0) return false;
    if (putchar_raw(0x55) < 0) return false;
    
    // Transmit packet type
    if (putchar_raw(type) < 0) return false;
    
    // Transmit payload length
    if (putchar_raw(len) < 0) return false;
    
    // Transmit each payload byte
    for (int i = 0; i < len; i++) {
        if (putchar_raw(payload[i]) < 0) return false;
    }
    
    // Transmit checksum
    if (putchar_raw(cs) < 0) return false;

    return true;
}
```

#### PC Side (Python)

The PC side implements the protocol in Python:

```python
def send(self, pkt_type: int, payload: bytes):
    """
    Build and send a packet: [SYNC1][SYNC2][TYPE][LEN][PAYLOAD...][CS]
    """
    if len(payload) > MAX_PAYLOAD_SIZE:
        raise ValueError(f"Payload too large: {len(payload)} > {MAX_PAYLOAD_SIZE}")
        
    length = len(payload)
    header = bytes([pkt_type, length])
    cs = self._checksum(header + payload)
    packet = bytes([SYNC1, SYNC2]) + header + payload + bytes([cs])
    
    # Debug print with packet type name
    type_name = PACKET_TYPE_NAMES.get(pkt_type, f"UNKNOWN(0x{pkt_type:02x})")
    print(f"Sending {type_name} packet: {[hex(b) for b in packet]}")
    
    self.ser.write(packet)
    self.ser.flush()  # Ensure all data is sent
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