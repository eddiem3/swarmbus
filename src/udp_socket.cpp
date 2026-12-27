#include "swarmbus/udp_socket.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <unistd.h>

namespace swarmbus {
namespace {
[[noreturn]] void throw_errno(const char* operation) {
    throw std::system_error(errno, std::generic_category(), operation);
}

in_addr parse_ipv4(std::string_view text) {
    in_addr result{};
    const std::string owned{text};
    if (::inet_pton(AF_INET, owned.c_str(), &result) != 1) {
        throw std::invalid_argument("Invalid IPv4 address: " + owned);
    }
    return result;
}
} // namespace

UdpSocket::UdpSocket() {
    fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd_ < 0) throw_errno("socket");
}

UdpSocket::~UdpSocket() {
    if (fd_ >= 0) ::close(fd_);
}

UdpSocket::UdpSocket(UdpSocket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}

UdpSocket& UdpSocket::operator=(UdpSocket&& other) noexcept {
    if (this != &other) {
        if (fd_ >= 0) ::close(fd_);
        fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
}

void UdpSocket::bind_any(std::uint16_t port, bool reuse_address) {
    if (reuse_address) {
        const int enabled = 1;
        if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) < 0)
            throw_errno("setsockopt(SO_REUSEADDR)");
    }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(fd_, reinterpret_cast<const sockaddr*>(&local), sizeof(local)) < 0)
        throw_errno("bind");
}

void UdpSocket::set_receive_timeout(int seconds, int microseconds) {
    if (seconds < 0 || microseconds < 0 || microseconds >= 1'000'000)
        throw std::invalid_argument("Invalid receive timeout");
    timeval timeout{};
    timeout.tv_sec = seconds;
    timeout.tv_usec = microseconds;
    if (::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
        throw_errno("setsockopt(SO_RCVTIMEO)");
}

void UdpSocket::set_multicast_ttl(std::uint8_t ttl) {
    const unsigned char value = ttl;
    if (::setsockopt(fd_, IPPROTO_IP, IP_MULTICAST_TTL, &value, sizeof(value)) < 0)
        throw_errno("setsockopt(IP_MULTICAST_TTL)");
}

void UdpSocket::set_multicast_loop(bool enabled) {
    const unsigned char value = enabled ? 1U : 0U;
    if (::setsockopt(fd_, IPPROTO_IP, IP_MULTICAST_LOOP, &value, sizeof(value)) < 0)
        throw_errno("setsockopt(IP_MULTICAST_LOOP)");
}

void UdpSocket::join_multicast(std::string_view group, std::string_view interface_address) {
    ip_mreq request{};
    request.imr_multiaddr = parse_ipv4(group);
    request.imr_interface = parse_ipv4(interface_address);
    if (!IN_MULTICAST(ntohl(request.imr_multiaddr.s_addr)))
        throw std::invalid_argument("Group address is not IPv4 multicast");
    if (::setsockopt(fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP, &request, sizeof(request)) < 0)
        throw_errno("setsockopt(IP_ADD_MEMBERSHIP)");
}

void UdpSocket::send_to(std::string_view address, std::uint16_t port, std::string_view payload) const {
    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(port);
    destination.sin_addr = parse_ipv4(address);
    const auto sent = ::sendto(fd_, payload.data(), payload.size(), 0,
                               reinterpret_cast<const sockaddr*>(&destination), sizeof(destination));
    if (sent < 0) throw_errno("sendto");
    if (static_cast<std::size_t>(sent) != payload.size())
        throw std::runtime_error("UDP send was unexpectedly partial");
}

std::string UdpSocket::receive_from(std::size_t max_bytes, std::string* sender_address,
                                    std::uint16_t* sender_port) const {
    if (max_bytes == 0 || max_bytes > 65'507)
        throw std::invalid_argument("Receive buffer must be in [1, 65507]");
    std::string buffer(max_bytes, '\0');
    sockaddr_in sender{};
    socklen_t sender_length = sizeof(sender);
    const auto received = ::recvfrom(fd_, buffer.data(), buffer.size(), 0,
                                     reinterpret_cast<sockaddr*>(&sender), &sender_length);
    if (received < 0) throw_errno("recvfrom");
    buffer.resize(static_cast<std::size_t>(received));
    if (sender_address) *sender_address = endpoint_text(sender);
    if (sender_port) *sender_port = ntohs(sender.sin_port);
    return buffer;
}

std::uint16_t parse_port(const char* text) {
    if (text == nullptr || *text == '\0') throw std::invalid_argument("Port is required");
    std::size_t consumed = 0;
    const std::string value{text};
    const unsigned long parsed = std::stoul(value, &consumed);
    if (consumed != value.size() || parsed == 0 || parsed > std::numeric_limits<std::uint16_t>::max())
        throw std::invalid_argument("Port must be an integer in [1, 65535]");
    return static_cast<std::uint16_t>(parsed);
}

std::string endpoint_text(const sockaddr_in& address) {
    char text[INET_ADDRSTRLEN]{};
    if (::inet_ntop(AF_INET, &address.sin_addr, text, sizeof(text)) == nullptr)
        throw_errno("inet_ntop");
    return text;
}

} // namespace swarmbus
