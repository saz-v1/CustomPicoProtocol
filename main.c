#include "protocol.h"    // Includes protocol API definitions
#include <stdio.h>       
#include <string.h>      
#include "pico/stdlib.h"

// Array of test messages to demonstrate different message lengths
// These messages will be sent in sequence, cycling back to the start
const char* messages[] = {
    "Hi!",                    // Short message
    "Hello, PC!",            // Medium message
    "This is a longer message from Pico",  // Long message
    "Testing different lengths",  // Another medium message
    "Short"                  // Back to a short message
};
#define NUM_MESSAGES (sizeof(messages) / sizeof(messages[0]))

int main() {
    // Initialize the USB serial protocol
    // This sets up stdio over USB (CDC) and blocks until the host PC
    // opens the USB port, ensuring we're ready to communicate
    protocol_init();
    printf("Protocol initialized\n");

    int msg_index = 0;  // Keep track of which message to send next

    while (1) {  // Main communication loop
        // Get the next message to send from our array
        const char *msg = messages[msg_index];
        printf("Sending message %d: %s\n", msg_index + 1, msg);

        // Send a DATA packet containing our message
        // PKT_TYPE_DATA (0x01) indicates this is a data packet
        // The protocol layer will:
        // 1. Add the packet header (START_BYTE, length, type)
        // 2. Calculate and append the checksum
        // 3. Send the complete packet over USB
        bool send_ok = protocol_send(PKT_TYPE_DATA,
                      (const uint8_t*)msg,          // pointer to payload bytes
                      strlen(msg));                 // payload length

        if (!send_ok) {
            printf("Failed to send message\n");
        } else {
            printf("Message sent successfully\n");
        }

        // Prepare variables to receive the ACK packet
        uint8_t type;          // will hold packet type (should be PKT_TYPE_ACK)
        uint8_t buf[128];      // buffer for incoming payload (not used for ACK)
        uint8_t len;           // will hold length of incoming payload

        // Wait for a packet and verify it's an ACK
        // The protocol_receive function:
        // 1. Waits for a START_BYTE
        // 2. Reads the packet length and type
        // 3. Reads the payload
        // 4. Verifies the checksum
        printf("Waiting for ACK...\n");
        if (protocol_receive(&type, buf, &len)  // receive and checksum-verify
            && type == PKT_TYPE_ACK) {         // check packet type
            // If we got a valid ACK, the PC successfully received our message
            printf("Received ACK from PC!\n");
        } else {
            // If we didn't get an ACK, something went wrong
            // This could be due to:
            // - Transmission error
            // - PC not running the Python script
            // - USB connection issues
            printf("Failed to get ACK\n");
        }

        // Move to next message, wrapping around to the start if needed
        msg_index = (msg_index + 1) % NUM_MESSAGES;

        // Wait a second before sending the next message
        // This gives time for the USB buffers to clear
        // and makes the output easier to read
        sleep_ms(1000);
    }

    return 0;
}