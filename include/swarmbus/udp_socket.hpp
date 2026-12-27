#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <netinet/in.h>

namespace swarmbus {

// Owns one POSIX UDP socket. Copying is disabled to prevent double-close.
class UdpSocket {
public:
    UdpSocket();
    ~UdpSocket();
    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;
    UdpSocket(UdpSocket&& other) noexcept;
    UdpSocket& operator=(UdpSocket&& other) noexcept;

    void bind_any(std::uint16_t port, bool reuse_address = false);
    void set_receive_timeout(int seconds, int microseconds = 0);
    void set_multicast_ttl(std::uint8_t ttl);
    void set_multicast_loop(bool enabled);
    void join_multicast(std::string_view group, std::string_view interface_address = "0.0.0.0");
    void send_to(std::string_view address, std::uint16_t port, std::string_view payload) const;
    [[nodiscard]] std::string receive_from(std::size_t max_bytes, std::string* sender_address = nullptr,
                                           std::uint16_t* sender_port = nullptr) const;

private:
    int fd_{-1};
};

[[nodiscard]] std::uint16_t parse_port(const char* text);
[[nodiscard]] std::string endpoint_text(const sockaddr_in& address);

} // namespace swarmbus
