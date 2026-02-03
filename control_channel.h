#ifndef CONTROL_CHANNEL_H
#define CONTROL_CHANNEL_H

#include <string>
#include <sys/socket.h>
#include <netinet/in.h>

/**
 * Control Channel for sending visualization events
 * Uses UDP to send events from sender to receiver's WebSocket server
 */

const int CONTROL_PORT = 8766; // Different from WebSocket port

class ControlSender {
private:
    int sockfd;
    struct sockaddr_in receiver_addr;
    
public:
    ControlSender(const char* receiver_ip, int port = CONTROL_PORT);
    ~ControlSender();
    
    /**
     * Send event to receiver for visualization
     * @param type Event type (e.g., "packet_sent")
     * @param data JSON data
     */
    void sendEvent(const std::string& type, const std::string& data);
};

class ControlReceiver {
private:
    int sockfd;
    struct sockaddr_in addr;
    
public:
    ControlReceiver(int port = CONTROL_PORT);
    ~ControlReceiver();
    
    /**
     * Receive and broadcast control events
     * Should be called in a separate thread
     */
    void receiveEvents();
};

#endif // CONTROL_CHANNEL_H