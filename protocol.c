// protocol.c
#include "protocol.h"      
#include <stdio.h>         
#include "pico/stdlib.h"  

#define SYNC_BYTES {0xAA, 0x55}  // Two-byte sync pattern
#define MAX_PAYLOAD_SIZE 128

/**
 * Initialize the USB serial interface.
 * - Calls stdio_init_all() to route stdio over USB CDC
 * - Waits until the host PC opens the port (stdio_usb_connected())
 */
void protocol_init(void) {
    stdio_init_all();                // Enable USB and UART stdio
    // Wait here until the PC-side serial port is actually open
    while (!stdio_usb_connected()) {
        tight_loop_contents();       // Busy‑wait in low‑power mode
    }
}

/**
 * Compute an XOR checksum over a byte array.
 * @param data Pointer to the bytes to checksum
 * @param len  Number of bytes
 * @return     XOR of all bytes
 */
static uint8_t xor_checksum(const uint8_t *data, size_t len) {
    uint8_t cs = 0;
    for (size_t i = 0; i < len; i++) {
        cs ^= data[i];              // XOR each byte into cs
    }
    return cs;
}

/**
 * Send a packet over USB serial.
 * Packet format: [SYNC1][SYNC2][TYPE][LEN][PAYLOAD...][CHECKSUM]
 * @param type    Packet type ID (e.g. data or ack)
 * @param payload Pointer to payload data
 * @param len     Length of payload in bytes
 * @return        true if all bytes sent successfully; false otherwise
 */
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

/**
 * Receive a packet from USB serial.
 * Blocks until a full packet is read or a timeout/error occurs.
 * @param out_type Pointer to store received packet type
 * @param buf      Buffer to store received payload
 * @param out_len  Pointer to store payload length
 * @return         true if packet received and checksum matches; false on error
 */
bool protocol_receive(uint8_t *out_type, uint8_t *buf, uint8_t *out_len) {
    int ch;
    uint8_t sync1, sync2;
    
    // 1) Wait for sync bytes
    do {
        // Read first sync byte
        ch = getchar_timeout_us(100000);  // wait up to 100 ms
        if (ch < 0) return false;         // timeout or no data
        sync1 = (uint8_t)ch;
        
        // Read second sync byte
        ch = getchar_timeout_us(100000);
        if (ch < 0) return false;
        sync2 = (uint8_t)ch;
        
    } while (sync1 != 0xAA || sync2 != 0x55);

    // 2) Read packet type and length
    int t = getchar_timeout_us(100000);
    int l = getchar_timeout_us(100000);
    if (t < 0 || l < 0) return false;     // timeout or error
    
    // Validate length
    if (l > MAX_PAYLOAD_SIZE) return false;

    *out_type = (uint8_t)t;               // store type
    *out_len  = (uint8_t)l;               // store length

    // 3) Read payload bytes
    for (int i = 0; i < *out_len; i++) {
        int b = getchar_timeout_us(100000);
        if (b < 0) return false;          // timeout/error
        buf[i] = (uint8_t)b;
    }

    // 4) Read received checksum
    int c = getchar_timeout_us(100000);
    if (c < 0) return false;              // timeout/error

    // 5) Compute checksum over received header+payload
    uint8_t cs = xor_checksum((uint8_t[]){*out_type, *out_len}, 2)
               ^ xor_checksum(buf, *out_len);

    // 6) Compare computed vs received checksum
    return cs == (uint8_t)c;
}
