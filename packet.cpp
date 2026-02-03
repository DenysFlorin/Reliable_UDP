#include "packet.h"

Packet::Packet() {
    memset(&header, 0, sizeof(PacketHeader));
    memset(payload, 0, MAX_PAYLOAD_SIZE);
}

uint16_t Packet::calculateChecksum() const {
    uint32_t sum = 0;
    
    sum += header.seq_num >> 16;
    sum += header.seq_num & 0xFFFF;
    sum += header.ack_num >> 16;
    sum += header.ack_num & 0xFFFF;
    sum += header.flags;
    sum += header.payload_length;
    
    // FIX #2: Cast to unsigned char to prevent sign extension
    for (int i = 0; i < header.payload_length; i += 2) {
        if (i + 1 < header.payload_length) {
            sum += (static_cast<uint16_t>(payload[i]) << 8) | 
                   static_cast<uint16_t>(payload[i + 1]);
        } else {
            sum += static_cast<uint16_t>(payload[i]) << 8;
        }
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return ~sum;
}

void Packet::setChecksum() {
    header.checksum = 0;
    header.checksum = calculateChecksum();
}

bool Packet::verifyChecksum() const {
    uint16_t saved = header.checksum;
    const_cast<Packet*>(this)->header.checksum = 0;
    uint16_t calculated = calculateChecksum();
    const_cast<Packet*>(this)->header.checksum = saved;
    return saved == calculated;
}

int Packet::serialize(char* buffer) const {
    memcpy(buffer, &header, HEADER_SIZE);
    memcpy(buffer + HEADER_SIZE, payload, header.payload_length);
    return HEADER_SIZE + header.payload_length;
}

Packet Packet::deserialize(const char* buffer, int length) {
    Packet pkt;
    memcpy(&pkt.header, buffer, HEADER_SIZE);
    int payload_len = std::min((int)pkt.header.payload_length, 
                               length - HEADER_SIZE);
    memcpy(pkt.payload, buffer + HEADER_SIZE, payload_len);
    return pkt;
}