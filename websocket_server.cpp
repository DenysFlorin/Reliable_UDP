#include "websocket_server.h"
#include <iostream>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <openssl/sha.h>
#include <cstring>

// Global WebSocket state
static std::vector<int> ws_clients;
static std::mutex ws_mutex;
static int ws_server_fd = -1;
static std::thread* ws_server_thread = nullptr;

// Base64 encoding for WebSocket handshake
std::string base64_encode(const unsigned char* buffer, size_t length) {
    static const char* base64_chars = 
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    std::string ret;
    int i = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    while (length--) {
        char_array_3[i++] = *(buffer++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for(i = 0; i < 4; i++)
                ret += base64_chars[char_array_4[i]];
            i = 0;
        }
    }

    if (i) {
        for(int j = i; j < 3; j++)
            char_array_3[j] = '\0';

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);

        for (int j = 0; j < i + 1; j++)
            ret += base64_chars[char_array_4[j]];

        while(i++ < 3)
            ret += '=';
    }

    return ret;
}

// WebSocket frame encoding
void ws_send_frame(int client_fd, const std::string& message) {
    std::vector<unsigned char> frame;
    
    frame.push_back(0x81);
    
    size_t len = message.length();
    if (len <= 125) {
        frame.push_back(len);
    } else if (len <= 65535) {
        frame.push_back(126);
        frame.push_back((len >> 8) & 0xFF);
        frame.push_back(len & 0xFF);
    }
    
    for (char c : message) {
        frame.push_back(c);
    }
    
    send(client_fd, frame.data(), frame.size(), 0);
}

// FIX #5: Improved broadcast with proper lock scope
void ws_broadcast(const std::string& message) {
    std::lock_guard<std::mutex> lock(ws_mutex);
    
    auto it = ws_clients.begin();
    while (it != ws_clients.end()) {
        if (send(*it, "", 0, MSG_NOSIGNAL) < 0) {
            close(*it);
            it = ws_clients.erase(it);
        } else {
            ws_send_frame(*it, message);
            ++it;
        }
    }
}

// Send JSON event to visualizer
void send_event(const std::string& type, const std::string& data) {
    std::stringstream ss;
    ss << "{\"type\":\"" << type << "\"," << data << "}";
    std::string message = ss.str();
    std::cout << "[WebSocket] Broadcasting: " << message << std::endl;
    ws_broadcast(message);
}

// WebSocket server thread
static void websocket_server() {
    ws_server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(ws_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(WS_PORT);
    
    if (bind(ws_server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "WebSocket server already running (this is OK)" << std::endl;
        return;
    }
    
    listen(ws_server_fd, 5);
    
    std::cout << "WebSocket server listening on port " << WS_PORT << std::endl;
    
    while (true) {
        int client_fd = accept(ws_server_fd, nullptr, nullptr);
        if (client_fd < 0) break;
        
        char buffer[4096];
        int bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            close(client_fd);
            continue;
        }
        
        buffer[bytes] = '\0';
        std::string request(buffer);
        
        size_t key_pos = request.find("Sec-WebSocket-Key: ");
        if (key_pos != std::string::npos) {
            key_pos += 19;
            size_t key_end = request.find("\r\n", key_pos);
            std::string key = request.substr(key_pos, key_end - key_pos);
            
            key += "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
            unsigned char hash[SHA_DIGEST_LENGTH];
            SHA1((unsigned char*)key.c_str(), key.length(), hash);
            std::string accept = base64_encode(hash, SHA_DIGEST_LENGTH);
            
            std::stringstream response;
            response << "HTTP/1.1 101 Switching Protocols\r\n"
                    << "Upgrade: websocket\r\n"
                    << "Connection: Upgrade\r\n"
                    << "Sec-WebSocket-Accept: " << accept << "\r\n\r\n";
            
            send(client_fd, response.str().c_str(), response.str().length(), 0);
            
            // FIX #5: Properly guard client list modification
            {
                std::lock_guard<std::mutex> lock(ws_mutex);
                ws_clients.push_back(client_fd);
                std::cout << "WebSocket client connected (total: " << ws_clients.size() << ")" << std::endl;
            }
        } else {
            close(client_fd);
        }
    }
}

// Start WebSocket server (only once)
void start_websocket_server() {
    static bool started = false;
    static std::mutex start_mutex;
    
    std::lock_guard<std::mutex> lock(start_mutex);
    if (!started) {
        started = true;
        ws_server_thread = new std::thread(websocket_server);
        ws_server_thread->detach();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}