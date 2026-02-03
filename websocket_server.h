#ifndef WEBSOCKET_SERVER_H
#define WEBSOCKET_SERVER_H

#include <string>
#include <vector>
#include <mutex>
#include <thread>

// WebSocket configuration
const int WS_PORT = 8765;

// WebSocket server functionality
void start_websocket_server();
void ws_broadcast(const std::string& message);
void send_event(const std::string& type, const std::string& data);

// Base64 encoding for WebSocket handshake
std::string base64_encode(const unsigned char* buffer, size_t length);

// WebSocket frame encoding
void ws_send_frame(int client_fd, const std::string& message);

#endif // WEBSOCKET_SERVER_H