#ifndef PROTOCOL_H
#define PROTOCOL_H

/**
 * Protocol Configuration Header
 * Shared constants between sender and receiver
 * 
 * This ensures both sides of the protocol use the same parameters
 */

// ============================================================================
// WINDOW AND TIMEOUT PARAMETERS
// ============================================================================

// Maximum number of unacknowledged packets allowed in flight
const int WINDOW_SIZE = 8;

// Timeout in milliseconds before retransmitting an unacknowledged packet
const int TIMEOUT_MS = 500;

// ============================================================================
// PACKET SIZE PARAMETERS
// ============================================================================

// Maximum payload size per packet (in bytes)
const int MAX_PAYLOAD_SIZE = 1024;

// Size of packet header (in bytes)
const int HEADER_SIZE = 14;

// Maximum total packet size (header + payload)
const int MAX_PACKET_SIZE = HEADER_SIZE + MAX_PAYLOAD_SIZE;

// ============================================================================
// PORT CONFIGURATION
// ============================================================================

// Port for WebSocket server (browser connects here)
const int WS_PORT = 8765;

// Port for control channel (sender -> receiver visualization events)
const int CONTROL_PORT = 8766;

// ============================================================================
// PROTOCOL FLAGS
// ============================================================================

const uint16_t FLAG_SYN = 0x01;   // Synchronization (connection establishment)
const uint16_t FLAG_FIN = 0x02;   // Finish (connection termination)
const uint16_t FLAG_ACK = 0x04;   // Acknowledgment
const uint16_t FLAG_DATA = 0x08;  // Data packet

#endif // PROTOCOL_H