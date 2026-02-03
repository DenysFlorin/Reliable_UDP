#include "sender.h"
#include "websocket_server.h"
#include "control_channel.h"
#include <iostream>
#include <sstream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <cstring>

ReliableUDPSender::ReliableUDPSender(const char* receiver_ip, int receiver_port) {
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(1);
    }
    
    // Bind sender to receive ACKs
    struct sockaddr_in sender_addr;
    memset(&sender_addr, 0, sizeof(sender_addr));
    sender_addr.sin_family = AF_INET;
    sender_addr.sin_addr.s_addr = INADDR_ANY;
    sender_addr.sin_port = htons(0);
    
    if (bind(sockfd, (struct sockaddr*)&sender_addr, sizeof(sender_addr)) < 0) {
        perror("Sender bind failed");
        exit(1);
    }
    
    socklen_t addr_len = sizeof(sender_addr);
    getsockname(sockfd, (struct sockaddr*)&sender_addr, &addr_len);
    std::cout << "Sender bound to port " << ntohs(sender_addr.sin_port) << std::endl;
    
    memset(&receiver_addr, 0, sizeof(receiver_addr));
    receiver_addr.sin_family = AF_INET;
    receiver_addr.sin_port = htons(receiver_port);
    inet_pton(AF_INET, receiver_ip, &receiver_addr.sin_addr);
    
    base = 0;
    next_seq_num = 0;
    
    // Initialize control channel for visualization events
    control_channel = std::make_unique<ControlSender>(receiver_ip, CONTROL_PORT);
    
    updateVisualizer();
}

ReliableUDPSender::~ReliableUDPSender() {
    close(sockfd);
}

void ReliableUDPSender::sendData(const char* data, int length) {
    int offset = 0;
    
    while (offset < length) {
        // Use condition variable instead of busy wait
        {
            std::unique_lock<std::mutex> lock(window_mutex);
            window_cv.wait_for(lock, std::chrono::milliseconds(10), [this] {
                return next_seq_num < base + WINDOW_SIZE;
            });
        }
        
        receiveAcks();
        checkTimeouts();
        
        if (next_seq_num >= base + WINDOW_SIZE) {
            continue; // Window still full, try again
        }
        
        Packet pkt;
        pkt.header.seq_num = next_seq_num;
        pkt.header.flags = FLAG_DATA;
        
        int chunk_size = std::min(MAX_PAYLOAD_SIZE, length - offset);
        memcpy(pkt.payload, data + offset, chunk_size);
        pkt.header.payload_length = chunk_size;
        pkt.setChecksum();
        
        sendPacket(pkt);
        
        {
            std::lock_guard<std::mutex> lock(window_mutex);
            sent_packets[next_seq_num] = pkt;
            timers[next_seq_num].start();
        }
        
        std::cout << "Sent packet " << next_seq_num << std::endl;
        
        // Send event via control channel (not WebSocket directly)
        std::stringstream ss;
        ss << "\"seq\":" << next_seq_num << ",\"status\":\"sent\"";
        sendVisualizerEvent("packet_sent", ss.str());
        
        next_seq_num++;
        offset += chunk_size;
        
        updateVisualizer();
        
        // FIX: Reduced delay from 1000ms to 100ms for better performance
        // Remove this line entirely for maximum throughput, or keep small delay for visualization
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Improved wait for all ACKs with timeout
    std::cout << "Waiting for all ACKs..." << std::endl;
    auto start_wait = std::chrono::steady_clock::now();
    const auto max_wait = std::chrono::seconds(30); // 30 second timeout
    
    while (base < next_seq_num) {
        receiveAcks();
        checkTimeouts();
        
        auto elapsed = std::chrono::steady_clock::now() - start_wait;
        if (elapsed > max_wait) {
            std::cerr << "Warning: Timeout waiting for all ACKs. "
                      << "Base: " << base << ", Next: " << next_seq_num << std::endl;
            break;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    
    std::cout << "Transfer complete. Base: " << base << ", Next: " << next_seq_num << std::endl;
}

void ReliableUDPSender::sendPacket(const Packet& pkt) {
    char buffer[MAX_PACKET_SIZE];
    int size = pkt.serialize(buffer);
    sendto(sockfd, buffer, size, 0, 
           (struct sockaddr*)&receiver_addr, sizeof(receiver_addr));
}

void ReliableUDPSender::receiveAcks() {
    fd_set readfds;
    struct timeval tv;
    
    FD_ZERO(&readfds);
    FD_SET(sockfd, &readfds);
    tv.tv_sec = 0;
    tv.tv_usec = 10000;
    
    int activity = select(sockfd + 1, &readfds, NULL, NULL, &tv);
    
    if (activity > 0 && FD_ISSET(sockfd, &readfds)) {
        char buffer[MAX_PACKET_SIZE];
        struct sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);
        
        int len = recvfrom(sockfd, buffer, MAX_PACKET_SIZE, 0,
                          (struct sockaddr*)&from_addr, &from_len);
        
        if (len >= HEADER_SIZE) {
            Packet ack = Packet::deserialize(buffer, len);
            
            if ((ack.header.flags & FLAG_ACK) && ack.verifyChecksum()) {
                std::cout << "ACK received for packet " << ack.header.ack_num << std::endl;
                handleAck(ack.header.ack_num);
            } else {
                std::cout << "Received invalid ACK" << std::endl;
            }
        }
    }
}

void ReliableUDPSender::handleAck(uint32_t ack_num) {
    std::lock_guard<std::mutex> lock(window_mutex);
    
    std::cout << "Handling ACK for packet " << ack_num << std::endl;
    
    if (sent_packets.find(ack_num) != sent_packets.end()) {
        sent_packets.erase(ack_num);
        timers.erase(ack_num);
        
        std::stringstream ss;
        ss << "\"seq\":" << ack_num;
        sendVisualizerEvent("packet_acked", ss.str());
    }
    
    // Slide window
    while (sent_packets.find(base) == sent_packets.end() && base < next_seq_num) {
        base++;
    }
    
    updateVisualizer();
    window_cv.notify_all(); // Wake up sender thread
}

void ReliableUDPSender::checkTimeouts() {
    std::lock_guard<std::mutex> lock(window_mutex);
    
    for (auto it = timers.begin(); it != timers.end(); ) {
        uint32_t seq = it->first;
        Timer& timer = it->second;
        
        if (timer.isExpired(TIMEOUT_MS)) {
            std::cout << "Timeout for packet " << seq << ", retransmitting" << std::endl;
            
            if (sent_packets.find(seq) != sent_packets.end()) {
                sendPacket(sent_packets[seq]);
                timer.start();
                
                std::stringstream ss;
                ss << "\"seq\":" << seq;
                sendVisualizerEvent("packet_timeout", ss.str());
                
                updateVisualizer();
            }
            ++it;
        } else {
            ++it;
        }
    }
}

void ReliableUDPSender::updateVisualizer() {
    std::stringstream ss;
    ss << "\"base\":" << base << ",\"next\":" << next_seq_num 
       << ",\"windowSize\":" << WINDOW_SIZE;
    sendVisualizerEvent("sender_state", ss.str());
}

void ReliableUDPSender::sendVisualizerEvent(const std::string& type, const std::string& data) {
    if (control_channel) {
        control_channel->sendEvent(type, data);
    }
}