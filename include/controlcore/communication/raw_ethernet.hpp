#pragma once

#include "ethernet.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>

namespace controlcore::communication {

// Real, frame-preserving Ethernet transport over a local AF_UNIX datagram
// socket pair. Complete Ethernet II frames (including FCS) are sent as single
// datagrams, so frame boundaries and the CRC are exercised by the protocol
// stack. This is not a NIC raw socket: transmission on a physical interface
// requires AF_PACKET/BPF privileges and hardware.
class RawEthernetLink {
public:
    RawEthernetLink() {
        if (::socketpair(AF_UNIX, SOCK_DGRAM, 0, fds_) != 0) {
            throw std::runtime_error("raw Ethernet socketpair failed: " +
                                     std::string(std::strerror(errno)));
        }
    }
    RawEthernetLink(const RawEthernetLink&) = delete;
    RawEthernetLink& operator=(const RawEthernetLink&) = delete;
    ~RawEthernetLink() { close(); }

    [[nodiscard]] bool send_a(const EthernetFrame& frame) {
        return send_frame(fds_[0], frame);
    }
    [[nodiscard]] bool send_b(const EthernetFrame& frame) {
        return send_frame(fds_[1], frame);
    }
    [[nodiscard]] std::optional<EthernetFrame> receive_a() {
        return receive_frame(fds_[0]);
    }
    [[nodiscard]] std::optional<EthernetFrame> receive_b() {
        return receive_frame(fds_[1]);
    }

    void close() noexcept {
        for (int& fd : fds_) {
            if (fd >= 0) {
                ::close(fd);
                fd = -1;
            }
        }
    }

private:
    static bool send_frame(int fd, const EthernetFrame& frame) {
        const std::vector<std::uint8_t> bytes = frame.encode();
        const ssize_t sent = ::send(fd, bytes.data(), bytes.size(), 0);
        return sent == static_cast<ssize_t>(bytes.size());
    }

    static std::optional<EthernetFrame> receive_frame(int fd) {
        std::vector<std::uint8_t> buffer(2048);
        const ssize_t received =
            ::recv(fd, buffer.data(), buffer.size(), 0);
        if (received <= 0) return std::nullopt;
        buffer.resize(static_cast<std::size_t>(received));
        try {
            return EthernetFrame::decode(buffer);
        } catch (const std::exception&) {
            return std::nullopt;  // corrupt/truncated frame is discarded
        }
    }

    int fds_[2] = {-1, -1};
};

struct RawEthernetCapability {
    bool available = false;
    std::string reason;
};

// Probes whether the process can open a kernel raw/Ethernet socket. Failure is
// a normal outcome of the virtual laboratory (unprivileged or unsupported
// platform); callers must fall back to the frame-preserving local link.
[[nodiscard]] inline RawEthernetCapability probe_kernel_raw_ethernet() {
#if defined(__linux__)
    const int fd = ::socket(AF_INET, SOCK_RAW, 17 /* IPPROTO_UDP */);
    if (fd >= 0) {
        ::close(fd);
        return {true, "kernel raw socket available"};
    }
    return {false, std::string("kernel raw socket unavailable: ") +
                       std::strerror(errno)};
#else
    return {false,
            "kernel raw Ethernet requires privileged AF_PACKET (Linux) or "
            "BPF (macOS); the virtual phase uses the frame-preserving local "
            "datagram link only"};
#endif
}

}  // namespace controlcore::communication
