#include "protocol.h"    // Includes protocol API definitions
#include <stdio.h>       
#include <string.h>      
#include "pico/stdlib.h"

// Array of test messages to demonstrate different message lengths
const char* messages[] = {
    "Hi!",                                  // 3 bytes
    "Hello, PC!",                          // 10 bytes
    "This is a longer message from Pico",  // 32 bytes
    "Testing different lengths",           // 23 bytes
    "Short"                               // 5 bytes
};
#define NUM_MESSAGES (sizeof(messages) / sizeof(messages[0]))

// Function to print message details
void print_message_info(int index, const char* msg) {
    printf("\n--- Message %d/%d ---\n", index + 1, (int)NUM_MESSAGES);
    printf("Content: '%s'\n", msg);
    printf("Length: %d bytes\n", (int)strlen(msg));
}

int main() {
    // Initialize the USB serial protocol
    protocol_init();
    printf("\nProtocol initialized - Starting message cycle test\n");
    printf("Will cycle through %d different messages\n", (int)NUM_MESSAGES);

    int msg_index = 0;  // Keep track of which message to send next
    int cycle_count = 0; // Keep track of how many complete cycles we've done

    while (1) {  // Main communication loop
        // Get the next message to send from our array
        const char *msg = messages[msg_index];
        print_message_info(msg_index, msg);

        // Send a DATA packet containing our message
        printf("Sending DATA packet...\n");
        bool send_ok = protocol_send(PKT_TYPE_DATA,
                      (const uint8_t*)msg,
                      strlen(msg));

        if (!send_ok) {
            printf("ERROR: Failed to send message\n");
            sleep_ms(2000);  // Wait longer on error
            continue;        // Try the same message again
        }

        // Prepare variables to receive the ACK packet
        uint8_t type;
        uint8_t buf[128];
        uint8_t len;

        // Wait for ACK with timeout
        printf("Waiting for ACK...\n");
        if (protocol_receive(&type, buf, &len) && type == PKT_TYPE_ACK) {
            printf("SUCCESS: Received ACK from PC\n");
            
            // Move to next message
            msg_index = (msg_index + 1) % NUM_MESSAGES;
            
            // If we've completed a cycle, print a summary
            if (msg_index == 0) {
                cycle_count++;
                printf("\n=== Completed cycle %d ===\n", cycle_count);
                printf("Successfully sent all %d messages\n", (int)NUM_MESSAGES);
                printf("Starting next cycle...\n\n");
            }
        } else {
            printf("ERROR: Failed to get ACK\n");
            sleep_ms(2000);  // Wait longer on error
            continue;        // Try the same message again
        }

        // Wait before sending next message
        // Shorter delay for better demonstration
        sleep_ms(500);
    }

    return 0;
}