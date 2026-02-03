#include "sender.h"
#include "receiver.h"
#include "websocket_server.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage:" << std::endl;
        std::cout << "  Sender: " << argv[0] << " send <receiver_ip> <port>" << std::endl;
        std::cout << "  Receiver: " << argv[0] << " recv <port>" << std::endl;
        return 1;
    }
    
    // Start WebSocket server (both sender and receiver will use it)
    start_websocket_server();
    
    std::string mode = argv[1];
    
    if (mode == "send" && argc == 4) {
        const char* receiver_ip = argv[2];
        int port = std::stoi(argv[3]);
        
        std::cout << "Starting sender..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        ReliableUDPSender sender(receiver_ip, port);
        
        // Create test data
        std::string test_data;
        for (int i = 0; i < 50; i++) {
            test_data += "Packet " + std::to_string(i) + 
                        ": Testing Selective Repeat protocol with reliable delivery. ";
        }
        
        std::cout << "Sending " << test_data.length() << " bytes of data..." << std::endl;
        sender.sendData(test_data.c_str(), test_data.length());
        std::cout << "All data sent successfully!" << std::endl;
        
        std::cout << "Keeping connection alive for visualizer..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
    } else if (mode == "recv" && argc == 3) {
        int port = std::stoi(argv[2]);
        
        std::cout << "Starting receiver..." << std::endl;
        
        ReliableUDPReceiver receiver(port);
        std::cout << "Receiver listening on port " << port << std::endl;
        
        std::vector<char> data = receiver.receiveData();
        std::cout << "\nReceived data (" << data.size() << " bytes):" << std::endl;
        std::cout << std::string(data.begin(), data.end()) << std::endl;
        
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
    } else {
        std::cout << "Invalid arguments" << std::endl;
        return 1;
    }
    
    return 0;
}