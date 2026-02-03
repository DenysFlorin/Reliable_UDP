#include "receiver.h"
#include "sender.h"  // For WINDOW_SIZE constant
#include "websocket_server.h"
#include <iostream>
#include <sstream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <cstring>

ReliableUDPReceiver::ReliableUDPReceiver(int port) {
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(1);
    }
    
    memset(&receiver_addr, 0, sizeof(receiver_addr));
    receiver_addr.sin_family = AF_INET;
    receiver_addr.sin_addr.s_addr = INADDR_ANY;
    receiver_addr.sin_port = htons(port);
    
    if (bind(sockfd, (struct sockaddr*)&receiver_addr, 
             sizeof(receiver_addr)) < 0) {
        perror("Bind failed");
        exit(1);
    }
    
    expected_seq = 0;
    
    // FIX #4: Initialize and start control channel receiver
    std::cout << "Starting control channel receiver..." << std::endl;
    control_receiver = std::make_unique<ControlReceiver>(CONTROL_PORT);
    control_thread = std::make_unique<std::thread>(
        &ControlReceiver::receiveEvents, control_receiver.get()
    );
    
    updateVisualizer();
}

ReliableUDPReceiver::~ReliableUDPReceiver() {
    // FIX #4: Properly join control channel thread
    if (control_thread && control_thread->joinable()) {
        std::cout << "Stopping control channel..." << std::endl;
        // Note: ControlReceiver::receiveEvents() runs indefinitely
        // In production, you'd want a stop flag
        control_thread->detach();  // Detach for now
    }
    close(sockfd);
}

std::vector<char> ReliableUDPReceiver::receiveData() {
    std::vector<char> data;
    
    while (true) {
        char buffer[MAX_PACKET_SIZE];
        struct sockaddr_in sender_addr;
        socklen_t addr_len = sizeof(sender_addr);
        
        int len = recvfrom(sockfd, buffer, MAX_PACKET_SIZE, 0,
                          (struct sockaddr*)&sender_addr, &addr_len);
        
        if (len >= HEADER_SIZE) {
            Packet pkt = Packet::deserialize(buffer, len);
            
            if (!pkt.verifyChecksum()) {
                std::cout << "Corrupted packet, discarding" << std::endl;
                continue;
            }
            
            if (pkt.header.flags & FLAG_DATA) {
                handleDataPacket(pkt, data, sender_addr);
            }
            
            if (pkt.header.flags & FLAG_FIN) {
                sendAck(pkt.header.seq_num, sender_addr);
                break;
            }
        }
    }
    
    return data;
}

void ReliableUDPReceiver::handleDataPacket(const Packet& pkt, 
                                           std::vector<char>& data,
                                           const struct sockaddr_in& src_addr) {
    uint32_t seq = pkt.header.seq_num;
    
    // Test case with random package loss
    // if (rand() % 100 < 10) {
    //     std::cout << "Simulating packet loss for seq " << seq << std::endl;
    //     return;  // Drop packet
    // }

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                                                

    std::cout << "Received packet " << seq << " (expected: " << expected_seq << ")" 
              << " from " << inet_ntoa(src_addr.sin_addr) << ":" 
              << ntohs(src_addr.sin_port) << std::endl;
    
    std::stringstream ss;
    ss << "\"seq\":" << seq;
    send_event("packet_received", ss.str());
    
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    
    // Always send ACK to the correct sender address
    sendAck(seq, src_addr);
    
    // Check if duplicate (already delivered)
    if (seq < expected_seq) {
        std::cout << "Duplicate packet " << seq << ", ignoring" << std::endl;
        return;
    }
    
    // Buffer packet if out of order
    if (seq > expected_seq) {
        if (recv_buffer.find(seq) == recv_buffer.end()) {
            recv_buffer[seq] = pkt;
            std::cout << "Buffered out-of-order packet " << seq << std::endl;
            
            std::stringstream ss2;
            ss2 << "\"seq\":" << seq;
            send_event("packet_buffered", ss2.str());
        }
    }
    // Deliver if in order
    else if (seq == expected_seq) {
        deliverPacket(pkt, data);
        expected_seq++;
        
        std::stringstream ack_ss;
        ack_ss << "\"seq\":" << seq;
        send_event("packet_acked", ack_ss.str());
        
        // Deliver buffered consecutive packets
        while (recv_buffer.find(expected_seq) != recv_buffer.end()) {
            deliverPacket(recv_buffer[expected_seq], data);
            
            std::stringstream ack_ss2;
            ack_ss2 << "\"seq\":" << expected_seq;
            send_event("packet_acked", ack_ss2.str());
            
            recv_buffer.erase(expected_seq);
            expected_seq++;
        }
    }
    
    // Update sender state in visualizer
    std::stringstream state_ss;
    state_ss << "\"base\":" << expected_seq << ",\"next\":" << (expected_seq + 1) 
             << ",\"windowSize\":" << WINDOW_SIZE;
    send_event("sender_state", state_ss.str());
    
    updateVisualizer();
}

void ReliableUDPReceiver::deliverPacket(const Packet& pkt, std::vector<char>& data) {
    data.insert(data.end(), pkt.payload, 
               pkt.payload + pkt.header.payload_length);
    std::cout << "Delivered packet " << pkt.header.seq_num << std::endl;
    
    std::stringstream ss;
    ss << "\"seq\":" << pkt.header.seq_num;
    send_event("packet_delivered", ss.str());
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

void ReliableUDPReceiver::sendAck(uint32_t ack_num, 
                                  const struct sockaddr_in& dest_addr) {
    Packet ack_pkt;
    ack_pkt.header.ack_num = ack_num;
    ack_pkt.header.flags = FLAG_ACK;
    ack_pkt.header.payload_length = 0;
    ack_pkt.setChecksum();
    
    char buffer[MAX_PACKET_SIZE];
    int size = ack_pkt.serialize(buffer);
    
    ssize_t sent = sendto(sockfd, buffer, size, 0, 
                         (struct sockaddr*)&dest_addr, sizeof(dest_addr));
    
    if (sent < 0) {
        perror("ACK send failed");
    } else {
        std::cout << "Sent ACK for packet " << ack_num 
                  << " to " << inet_ntoa(dest_addr.sin_addr) 
                  << ":" << ntohs(dest_addr.sin_port) << std::endl;
    }
}

void ReliableUDPReceiver::updateVisualizer() {
    std::stringstream ss;
    ss << "\"expected\":" << expected_seq;
    send_event("receiver_state", ss.str());
}