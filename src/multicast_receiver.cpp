#include "swarmbus/udp_socket.hpp"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 3 || argc > 4) {
        std::cerr << "Usage: multicast_receiver <multicast-ipv4> <port> [interface-ipv4]\n"
                  << "Use 0.0.0.0 as interface to let the OS select the default interface.\n";
        return 2;
    }
    try {
        const auto port = swarmbus::parse_port(argv[2]);
        const std::string interface_address = argc == 4 ? argv[3] : "0.0.0.0";
        swarmbus::UdpSocket socket;
        socket.bind_any(port, true);
        socket.join_multicast(argv[1], interface_address);
        std::cout << "Joined " << argv[1] << " on interface " << interface_address
                  << ", listening on UDP port " << port << " (Ctrl-C to stop)\n";
        for (;;) {
            std::string sender;
            std::uint16_t sender_port{};
            const auto message = socket.receive_from(1'200, &sender, &sender_port);
            std::cout << "Received " << message.size() << " bytes from " << sender << ':' << sender_port
                      << " | " << message << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "multicast_receiver: " << error.what() << '\n';
        return 1;
    }
}
