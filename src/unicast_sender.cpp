#include "swarmbus/udp_socket.hpp"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: unicast_sender <receiver-ipv4> <port> <message...>\n";
        return 2;
    }
    try {
        const auto port = swarmbus::parse_port(argv[2]);
        std::string message = argv[3];
        for (int i = 4; i < argc; ++i) message += " " + std::string(argv[i]);
        if (message.size() > 1'200) throw std::invalid_argument("Message exceeds 1200-byte exercise limit");
        swarmbus::UdpSocket socket;
        socket.send_to(argv[1], port, message);
        std::cout << "Sent " << message.size() << " bytes to " << argv[1] << ':' << port << '\n';
    } catch (const std::exception& error) {
        std::cerr << "unicast_sender: " << error.what() << '\n';
        return 1;
    }
}
