#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

// Packet framing constants
#define SYNC1 0xAA
#define SYNC2 0x55
#define MAX_PAYLOAD_SIZE 128

typedef enum {
    PKT_TYPE_DATA = 0x01,
    PKT_TYPE_ACK  = 0x02
} packet_type_t;

// Initialize USB‑serial (CDC) and wait for host
void protocol_init(void);

// Send one packet: returns true on success
bool protocol_send(uint8_t type, const uint8_t *payload, uint8_t len);

// Block until one full packet arrives; returns true if checksum OK
bool protocol_receive(uint8_t *out_type, uint8_t *buf, uint8_t *out_len);

#endif // PROTOCOL_H
