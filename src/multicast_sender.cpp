#include "swarmbus/udp_socket.hpp"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: multicast_sender <multicast-ipv4> <port> <message...>\n";
        return 2;
    }
    try {
        const auto port = swarmbus::parse_port(argv[2]);
        std::string message = argv[3];
        for (int i = 4; i < argc; ++i) message += " " + std::string(argv[i]);
        if (message.size() > 1'200) throw std::invalid_argument("Message exceeds 1200-byte exercise limit");
        swarmbus::UdpSocket socket;
        socket.set_multicast_ttl(1);       // Keep traffic on the local network segment by default.
        socket.set_multicast_loop(true);   // Allow local subscribers to receive our own host's traffic.
        socket.send_to(argv[1], port, message);
        std::cout << "Multicast " << message.size() << " bytes to " << argv[1] << ':' << port << '\n';
    } catch (const std::exception& error) {
        std::cerr << "multicast_sender: " << error.what() << '\n';
        return 1;
    }
}
