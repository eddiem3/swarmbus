#include "swarmbus/udp_socket.hpp"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: unicast_receiver <port>\n";
        return 2;
    }
    try {
        const auto port = swarmbus::parse_port(argv[1]);
        swarmbus::UdpSocket socket;
        socket.bind_any(port);
        std::cout << "Listening on 0.0.0.0:" << port << " (Ctrl-C to stop)\n";
        for (;;) {
            std::string sender;
            std::uint16_t sender_port{};
            const auto message = socket.receive_from(1'200, &sender, &sender_port);
            std::cout << "Received " << message.size() << " bytes from " << sender << ':' << sender_port
                      << " | " << message << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "unicast_receiver: " << error.what() << '\n';
        return 1;
    }
}
