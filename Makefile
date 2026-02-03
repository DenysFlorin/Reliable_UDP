CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
LDFLAGS = -lssl -lcrypto

SOURCES = main.cpp sender.cpp receiver.cpp packet.cpp timer.cpp \
          control_channel.cpp websocket_server.cpp
HEADERS = sender.h receiver.h packet.h timer.h control_channel.h \
          websocket_server.h protocol.h
OBJECTS = $(SOURCES:.cpp=.o)
TARGET = reliable_udp

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean