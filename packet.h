#ifndef PACKET_H
#define PACKET_H

#include <cstdint>
#include <cstring>
#include <algorithm>

// Configuration constants
const int MAX_PAYLOAD_SIZE = 1024;
const int HEADER_SIZE = 14;
const int MAX_PACKET_SIZE = HEADER_SIZE + MAX_PAYLOAD_SIZE;

// Flag definitions
const uint16_t FLAG_SYN = 0x01;
const uint16_t FLAG_FIN = 0x02;
const uint16_t FLAG_ACK = 0x04;
const uint16_t FLAG_DATA = 0x08;

// Packet header structure (14 bytes)
struct PacketHeader {
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t flags;
    uint16_t payload_length;
    uint16_t checksum;
} __attribute__((packed));

// Complete packet structure
class Packet {
public:
    PacketHeader header;
    unsigned char payload[MAX_PAYLOAD_SIZE];  // Changed to unsigned char
    
    Packet();
    
    uint16_t calculateChecksum() const;
    void setChecksum();
    bool verifyChecksum() const;
    
    int serialize(char* buffer) const;
    static Packet deserialize(const char* buffer, int length);
};

#endif // PACKET_H