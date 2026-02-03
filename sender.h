#ifndef SENDER_H
#define SENDER_H

#include "packet.h"
#include "timer.h"
#include "control_channel.h"
#include <netinet/in.h>
#include <map>
#include <cstdint>
#include <condition_variable>
#include <memory>

// Sender configuration
const int WINDOW_SIZE = 8;
const int TIMEOUT_MS = 500;
const int MAX_WAIT_ITERATIONS = 100;

class ReliableUDPSender {
private:
    int sockfd;
    struct sockaddr_in receiver_addr;
    
    uint32_t base;
    uint32_t next_seq_num;
    
    std::map<uint32_t, Packet> sent_packets;
    std::map<uint32_t, Timer> timers;
    
    // Control channel for visualization events
    std::unique_ptr<ControlSender> control_channel;
    
    // FIX #3: Synchronization primitives for efficient waiting
    std::mutex window_mutex;
    std::condition_variable window_cv;
    
    void sendPacket(const Packet& pkt);
    void receiveAcks();
    void handleAck(uint32_t ack_num);
    void checkTimeouts();
    void updateVisualizer();
    void sendVisualizerEvent(const std::string& type, const std::string& data);
    
public:
    ReliableUDPSender(const char* receiver_ip, int receiver_port);
    ~ReliableUDPSender();
    
    void sendData(const char* data, int length);
};

#endif // SENDER_H