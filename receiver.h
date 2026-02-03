#ifndef RECEIVER_H
#define RECEIVER_H

#include "packet.h"
#include "control_channel.h"
#include <netinet/in.h>
#include <map>
#include <vector>
#include <cstdint>
#include <memory>
#include <thread>

class ReliableUDPReceiver {
private:
    int sockfd;
    struct sockaddr_in receiver_addr;
    
    uint32_t expected_seq;
    std::map<uint32_t, Packet> recv_buffer;
    
    // Control channel receiver for sender's visualization events
    std::unique_ptr<ControlReceiver> control_receiver;
    std::unique_ptr<std::thread> control_thread;
    
    void handleDataPacket(const Packet& pkt, std::vector<char>& data, 
                         const struct sockaddr_in& src_addr);
    void deliverPacket(const Packet& pkt, std::vector<char>& data);
    void sendAck(uint32_t ack_num, const struct sockaddr_in& dest_addr);
    void updateVisualizer();
    void startControlChannel();
    
public:
    ReliableUDPReceiver(int port);
    ~ReliableUDPReceiver();
    
    std::vector<char> receiveData();
};

#endif // RECEIVER_H