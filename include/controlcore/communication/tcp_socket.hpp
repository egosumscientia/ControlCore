#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::communication {

// Minimal blocking TCP transport for the virtual laboratory. It is a real
// POSIX socket on loopback; it is not a production server (single connection,
// no TLS, no reconnect policy). The protocol layer owns framing and timeouts.
class TcpConnection {
public:
    explicit TcpConnection(int fd = -1) : fd_(fd) {}
    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;
    TcpConnection(TcpConnection&& other) noexcept : fd_(other.fd_) {
        other.fd_ = -1;
    }
    TcpConnection& operator=(TcpConnection&& other) noexcept {
        if (this != &other) {
            close();
            fd_ = other.fd_;
            other.fd_ = -1;
        }
        return *this;
    }
    ~TcpConnection() { close(); }

    [[nodiscard]] bool valid() const noexcept { return fd_ >= 0; }

    bool send_all(const std::vector<std::uint8_t>& data) {
        std::size_t sent = 0;
        while (sent < data.size()) {
            const ssize_t result =
                ::send(fd_, data.data() + sent, data.size() - sent, 0);
            if (result <= 0) return false;
            sent += static_cast<std::size_t>(result);
        }
        return true;
    }

    // Reads up to max_bytes. An empty optional means error or orderly close.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> receive(
        std::size_t max_bytes = 8192) {
        std::vector<std::uint8_t> buffer(max_bytes);
        const ssize_t result = ::recv(fd_, buffer.data(), buffer.size(), 0);
        if (result <= 0) return std::nullopt;
        buffer.resize(static_cast<std::size_t>(result));
        return buffer;
    }

    void close() noexcept {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

private:
    int fd_ = -1;
};

class TcpListener {
public:
    TcpListener(const std::string& address, std::uint16_t port,
                int backlog = 1) {
        fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (fd_ < 0) throw std::runtime_error("socket creation failed");
        int reuse = 1;
        (void)::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &reuse,
                           sizeof(reuse));
        sockaddr_in local{};
        local.sin_family = AF_INET;
        local.sin_port = htons(port);
        if (::inet_pton(AF_INET, address.c_str(), &local.sin_addr) != 1) {
            close();
            throw std::invalid_argument("invalid listener address");
        }
        if (::bind(fd_, reinterpret_cast<sockaddr*>(&local),
                   sizeof(local)) != 0) {
            close();
            throw std::runtime_error("bind failed: " +
                                     std::string(std::strerror(errno)));
        }
        if (::listen(fd_, backlog) != 0) {
            close();
            throw std::runtime_error("listen failed");
        }
        socklen_t length = sizeof(local);
        if (::getsockname(fd_, reinterpret_cast<sockaddr*>(&local),
                          &length) == 0) {
            port_ = ntohs(local.sin_port);
        }
    }

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    ~TcpListener() { close(); }

    [[nodiscard]] std::uint16_t port() const noexcept { return port_; }

    [[nodiscard]] std::optional<TcpConnection> accept_one() {
        const int client = ::accept(fd_, nullptr, nullptr);
        if (client < 0) return std::nullopt;
        return TcpConnection(client);
    }

    void close() noexcept {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

private:
    int fd_ = -1;
    std::uint16_t port_ = 0;
};

[[nodiscard]] inline std::optional<TcpConnection> tcp_connect(
    const std::string& address, std::uint16_t port) {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return std::nullopt;
    sockaddr_in remote{};
    remote.sin_family = AF_INET;
    remote.sin_port = htons(port);
    if (::inet_pton(AF_INET, address.c_str(), &remote.sin_addr) != 1 ||
        ::connect(fd, reinterpret_cast<sockaddr*>(&remote),
                  sizeof(remote)) != 0) {
        ::close(fd);
        return std::nullopt;
    }
    return TcpConnection(fd);
}

}  // namespace controlcore::communication
