#include "control_channel.h"
#include "websocket_server.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>

// ControlSender Implementation
ControlSender::ControlSender(const char* receiver_ip, int port) {
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Control socket creation failed");
        exit(1);
    }
    
    memset(&receiver_addr, 0, sizeof(receiver_addr));
    receiver_addr.sin_family = AF_INET;
    receiver_addr.sin_port = htons(port);
    inet_pton(AF_INET, receiver_ip, &receiver_addr.sin_addr);
    
    std::cout << "Control channel sender initialized to " 
              << receiver_ip << ":" << port << std::endl;
}

ControlSender::~ControlSender() {
    close(sockfd);
}

void ControlSender::sendEvent(const std::string& type, const std::string& data) {
    // Create JSON message
    std::stringstream ss;
    ss << "{\"type\":\"" << type << "\"," << data << "}";
    std::string message = ss.str();
    
    // Send via UDP
    ssize_t sent = sendto(sockfd, message.c_str(), message.length(), 0,
                         (struct sockaddr*)&receiver_addr, sizeof(receiver_addr));
    
    if (sent < 0) {
        perror("Control event send failed");
    } else {
        std::cout << "[Control] Sent event: " << message << std::endl;
    }
}

// ControlReceiver Implementation
ControlReceiver::ControlReceiver(int port) {
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Control receiver socket creation failed");
        exit(1);
    }
    
    // Set socket to non-blocking for graceful shutdown
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("Control receiver bind failed");
        exit(1);
    }
    
    std::cout << "Control channel receiver listening on port " << port << std::endl;
}

ControlReceiver::~ControlReceiver() {
    close(sockfd);
}

void ControlReceiver::receiveEvents() {
    char buffer[4096];
    
    while (true) {
        fd_set readfds;
        struct timeval tv;
        
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        tv.tv_sec = 0;
        tv.tv_usec = 100000; // 100ms timeout
        
        int activity = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        
        if (activity > 0 && FD_ISSET(sockfd, &readfds)) {
            struct sockaddr_in from_addr;
            socklen_t from_len = sizeof(from_addr);
            
            ssize_t len = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0,
                                  (struct sockaddr*)&from_addr, &from_len);
            
            if (len > 0) {
                buffer[len] = '\0';
                std::string message(buffer);
                
                std::cout << "[Control] Received event: " << message << std::endl;
                
                // Broadcast to WebSocket clients
                ws_broadcast(message);
            }
        }
    }
}