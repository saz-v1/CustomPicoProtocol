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

1. **Header (3 bytes)**:
   - **START_BYTE (1 byte)**: Marks the beginning of a packet (0xAA)
   - **LENGTH (1 byte)**: Indicates the length of the payload
   - **TYPE (1 byte)**: Specifies the packet type

2. **Payload (variable length)**:
   - Contains the actual message data

3. **Checksum (1 byte)**:
   - Simple XOR of all previous bytes in the packet
   - Used to detect transmission errors

### Packet Types

- **PKT_TYPE_DATA (0x01)**: Contains actual message data
- **PKT_TYPE_ACK (0x02)**: Acknowledgement packet

### Communication Flow

1. Pico sends a DATA packet
2. PC receives and validates the packet
3. PC automatically sends an ACK packet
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
// Initialize the USB serial protocol
void protocol_init(void);

// Send a packet with the specified type and payload
bool protocol_send(uint8_t type, const uint8_t* payload, uint8_t length);

// Receive a packet and validate it
bool protocol_receive(uint8_t* type, uint8_t* payload, uint8_t* length);
```

### Python Implementation (PC)

The PC implementation handles:
- Automatic detection of the Pico's USB port
- Receiving and validating packets
- Sending acknowledgments
- Error handling and recovery

## Testing Methodology

### Testing Scenarios

1. **Basic Communication**:
   - Sending and receiving simple messages
   - Verifying correct message content

2. **Variable Message Lengths**:
   - Testing with messages of different lengths
   - Ensuring proper handling of short and long messages

3. **Error Handling**:
   - Testing behavior when transmission errors occur
   - Verifying checksum validation

4. **Reliability**:
   - Long-running tests to ensure stable communication
   - Testing reconnection scenarios

### Test Results

- The protocol successfully transmits messages of various lengths
- Checksum validation correctly detects transmission errors
- ACK mechanism ensures reliable delivery
- Automatic port detection simplifies setup

### Challenges Encountered

1. **USB Port Detection**:
   - Challenge: Identifying the correct USB port for the Pico
   - Solution: Implemented automatic detection based on device description

2. **Synchronization**:
   - Challenge: Ensuring proper timing between sending and receiving
   - Solution: Implemented a simple request-acknowledgment flow

3. **Error Recovery**:
   - Challenge: Handling transmission errors gracefully
   - Solution: Added checksum validation and error reporting

## Usage Guide

### Setting Up the Pico

1. Connect the Raspberry Pi Pico to your PC via USB
2. Upload the compiled firmware to the Pico
3. The Pico will automatically start sending messages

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