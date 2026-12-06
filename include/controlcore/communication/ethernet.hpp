#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::communication {

// IEEE 802.3 CRC-32 (reflected, polynomial 0xEDB88320).
[[nodiscard]] inline std::uint32_t ethernet_crc32(const std::uint8_t* data,
                                                  std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            const std::uint32_t mask =
                static_cast<std::uint32_t>(-(static_cast<std::int32_t>(crc & 1)));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

struct MacAddress {
    std::array<std::uint8_t, 6> octets{};

    [[nodiscard]] static MacAddress parse(const std::string& text) {
        MacAddress result;
        if (text.size() != 17) {
            throw std::invalid_argument("invalid MAC address length");
        }
        for (std::size_t i = 0; i < 6; ++i) {
            const std::string part = text.substr(i * 3, 2);
            char* end = nullptr;
            const unsigned long value = std::strtoul(part.c_str(), &end, 16);
            if (end == nullptr || *end != '\0' || value > 0xFF) {
                throw std::invalid_argument("invalid MAC address");
            }
            result.octets[i] = static_cast<std::uint8_t>(value);
        }
        return result;
    }

    [[nodiscard]] std::string to_string() const {
        static const char* hex = "0123456789ABCDEF";
        std::string result;
        for (std::size_t i = 0; i < 6; ++i) {
            if (i != 0) result.push_back(':');
            result.push_back(hex[octets[i] >> 4]);
            result.push_back(hex[octets[i] & 0x0F]);
        }
        return result;
    }
};

struct EthernetFrame {
    MacAddress destination;
    MacAddress source;
    std::uint16_t ether_type = 0x0800;  // IPv4
    std::vector<std::uint8_t> payload;

    [[nodiscard]] std::vector<std::uint8_t> encode() const {
        if (payload.size() > 1500) {
            throw std::invalid_argument("Ethernet payload exceeds MTU");
        }
        std::vector<std::uint8_t> frame;
        frame.reserve(14 + payload.size() + 4);
        frame.insert(frame.end(), destination.octets.begin(),
                     destination.octets.end());
        frame.insert(frame.end(), source.octets.begin(), source.octets.end());
        frame.push_back(static_cast<std::uint8_t>(ether_type >> 8));
        frame.push_back(static_cast<std::uint8_t>(ether_type & 0xFF));
        frame.insert(frame.end(), payload.begin(), payload.end());
        const std::uint32_t crc = ethernet_crc32(frame.data(), frame.size());
        frame.push_back(static_cast<std::uint8_t>(crc & 0xFF));
        frame.push_back(static_cast<std::uint8_t>((crc >> 8) & 0xFF));
        frame.push_back(static_cast<std::uint8_t>((crc >> 16) & 0xFF));
        frame.push_back(static_cast<std::uint8_t>((crc >> 24) & 0xFF));
        return frame;
    }

    [[nodiscard]] static EthernetFrame decode(
        const std::vector<std::uint8_t>& frame) {
        if (frame.size() < 18) {
            throw std::invalid_argument("Ethernet frame too short");
        }
        EthernetFrame result;
        std::copy_n(frame.begin(), 6, result.destination.octets.begin());
        std::copy_n(frame.begin() + 6, 6, result.source.octets.begin());
        result.ether_type =
            static_cast<std::uint16_t>((frame[12] << 8) | frame[13]);
        const std::size_t payload_size = frame.size() - 18;
        result.payload.assign(frame.begin() + 14,
                              frame.begin() + 14 +
                                  static_cast<std::ptrdiff_t>(payload_size));
        const std::uint32_t expected =
            ethernet_crc32(frame.data(), frame.size() - 4);
        const std::uint32_t actual =
            static_cast<std::uint32_t>(frame[frame.size() - 4]) |
            (static_cast<std::uint32_t>(frame[frame.size() - 3]) << 8) |
            (static_cast<std::uint32_t>(frame[frame.size() - 2]) << 16) |
            (static_cast<std::uint32_t>(frame[frame.size() - 1]) << 24);
        if (expected != actual) {
            throw std::invalid_argument("Ethernet FCS mismatch");
        }
        return result;
    }
};

struct Ipv4Address {
    std::array<std::uint8_t, 4> octets{};

    [[nodiscard]] static Ipv4Address parse(const std::string& text) {
        Ipv4Address result;
        std::size_t start = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            const std::size_t end =
                (i == 3) ? text.size() : text.find('.', start);
            if (end == std::string::npos) {
                throw std::invalid_argument("invalid IPv4 address");
            }
            const std::string part = text.substr(start, end - start);
            char* parse_end = nullptr;
            const unsigned long value =
                std::strtoul(part.c_str(), &parse_end, 10);
            if (parse_end == nullptr || *parse_end != '\0' || value > 255) {
                throw std::invalid_argument("invalid IPv4 address");
            }
            result.octets[i] = static_cast<std::uint8_t>(value);
            start = end + 1;
        }
        return result;
    }

    [[nodiscard]] std::string to_string() const {
        return std::to_string(octets[0]) + "." +
               std::to_string(octets[1]) + "." +
               std::to_string(octets[2]) + "." +
               std::to_string(octets[3]);
    }
};

struct Ipv4Header {
    std::uint8_t protocol = 17;  // UDP
    Ipv4Address source;
    Ipv4Address destination;
    std::uint16_t identification = 0;
    std::uint8_t ttl = 64;
    std::vector<std::uint8_t> payload;

    [[nodiscard]] static std::uint16_t checksum(
        const std::uint8_t* data, std::size_t size) {
        std::uint32_t sum = 0;
        for (std::size_t i = 0; i + 1 < size; i += 2) {
            sum += static_cast<std::uint32_t>((data[i] << 8) | data[i + 1]);
        }
        if (size % 2 != 0) sum += static_cast<std::uint32_t>(data[size - 1] << 8);
        while ((sum >> 16) != 0) sum = (sum & 0xFFFFu) + (sum >> 16);
        return static_cast<std::uint16_t>(~sum & 0xFFFFu);
    }

    [[nodiscard]] std::vector<std::uint8_t> encode() const {
        if (payload.size() > 65535 - 20) {
            throw std::invalid_argument("IPv4 payload too large");
        }
        std::vector<std::uint8_t> packet(20 + payload.size(), 0);
        packet[0] = 0x45;  // IPv4, 5-word header
        const std::uint16_t total =
            static_cast<std::uint16_t>(20 + payload.size());
        packet[2] = static_cast<std::uint8_t>(total >> 8);
        packet[3] = static_cast<std::uint8_t>(total & 0xFF);
        packet[4] = static_cast<std::uint8_t>(identification >> 8);
        packet[5] = static_cast<std::uint8_t>(identification & 0xFF);
        packet[6] = 0x40;  // Don't fragment
        packet[8] = ttl;
        packet[9] = protocol;
        std::copy(source.octets.begin(), source.octets.end(),
                  packet.begin() + 12);
        std::copy(destination.octets.begin(), destination.octets.end(),
                  packet.begin() + 16);
        const std::uint16_t sum = checksum(packet.data(), 20);
        packet[10] = static_cast<std::uint8_t>(sum >> 8);
        packet[11] = static_cast<std::uint8_t>(sum & 0xFF);
        std::copy(payload.begin(), payload.end(), packet.begin() + 20);
        return packet;
    }

    [[nodiscard]] static Ipv4Header decode(
        const std::vector<std::uint8_t>& packet) {
        if (packet.size() < 20 || (packet[0] >> 4) != 4) {
            throw std::invalid_argument("invalid IPv4 packet");
        }
        const std::size_t header_size =
            static_cast<std::size_t>(packet[0] & 0x0F) * 4;
        if (header_size < 20 || packet.size() < header_size) {
            throw std::invalid_argument("invalid IPv4 header size");
        }
        const std::uint16_t total =
            static_cast<std::uint16_t>((packet[2] << 8) | packet[3]);
        if (total < header_size || packet.size() < total) {
            throw std::invalid_argument("invalid IPv4 total length");
        }
        const std::uint16_t expected =
            static_cast<std::uint16_t>((packet[10] << 8) | packet[11]);
        std::vector<std::uint8_t> header(packet.begin(),
                                         packet.begin() +
                                             static_cast<std::ptrdiff_t>(
                                                 header_size));
        header[10] = header[11] = 0;
        if (checksum(header.data(), header.size()) != expected) {
            throw std::invalid_argument("IPv4 header checksum mismatch");
        }
        Ipv4Header result;
        result.protocol = packet[9];
        result.identification =
            static_cast<std::uint16_t>((packet[4] << 8) | packet[5]);
        result.ttl = packet[8];
        std::copy_n(packet.begin() + 12, 4, result.source.octets.begin());
        std::copy_n(packet.begin() + 16, 4,
                    result.destination.octets.begin());
        result.payload.assign(packet.begin() +
                                  static_cast<std::ptrdiff_t>(header_size),
                              packet.begin() +
                                  static_cast<std::ptrdiff_t>(total));
        return result;
    }
};

struct UdpDatagram {
    std::uint16_t source_port = 0;
    std::uint16_t destination_port = 0;
    std::vector<std::uint8_t> payload;

    [[nodiscard]] std::vector<std::uint8_t> encode(
        const Ipv4Address& source, const Ipv4Address& destination) const {
        (void)source;
        (void)destination;
        const std::size_t length = 8 + payload.size();
        if (length > 65535) throw std::invalid_argument("UDP payload too large");
        std::vector<std::uint8_t> result(length, 0);
        result[0] = static_cast<std::uint8_t>(source_port >> 8);
        result[1] = static_cast<std::uint8_t>(source_port & 0xFF);
        result[2] = static_cast<std::uint8_t>(destination_port >> 8);
        result[3] = static_cast<std::uint8_t>(destination_port & 0xFF);
        result[4] = static_cast<std::uint8_t>(length >> 8);
        result[5] = static_cast<std::uint8_t>(length & 0xFF);
        std::copy(payload.begin(), payload.end(), result.begin() + 8);
        // Checksum is optional for IPv4; emit zero, which is spec-compliant.
        return result;
    }

    [[nodiscard]] static UdpDatagram decode(
        const std::vector<std::uint8_t>& datagram) {
        if (datagram.size() < 8) throw std::invalid_argument("UDP too short");
        const std::size_t length =
            static_cast<std::size_t>((datagram[4] << 8) | datagram[5]);
        if (length != datagram.size()) {
            throw std::invalid_argument("UDP length mismatch");
        }
        UdpDatagram result;
        result.source_port =
            static_cast<std::uint16_t>((datagram[0] << 8) | datagram[1]);
        result.destination_port =
            static_cast<std::uint16_t>((datagram[2] << 8) | datagram[3]);
        result.payload.assign(datagram.begin() + 8, datagram.end());
        return result;
    }
};

struct TcpSegment {
    static constexpr std::uint8_t kFin = 0x01;
    static constexpr std::uint8_t kSyn = 0x02;
    static constexpr std::uint8_t kRst = 0x04;
    static constexpr std::uint8_t kPsh = 0x08;
    static constexpr std::uint8_t kAck = 0x10;

    std::uint16_t source_port = 0;
    std::uint16_t destination_port = 0;
    std::uint32_t sequence = 0;
    std::uint32_t acknowledgement = 0;
    std::uint8_t flags = 0;
    std::uint16_t window = 4096;
    std::vector<std::uint8_t> payload;

    [[nodiscard]] std::vector<std::uint8_t> encode(
        const Ipv4Address& source, const Ipv4Address& destination) const {
        (void)source;
        (void)destination;
        std::vector<std::uint8_t> result(20 + payload.size(), 0);
        result[0] = static_cast<std::uint8_t>(source_port >> 8);
        result[1] = static_cast<std::uint8_t>(source_port & 0xFF);
        result[2] = static_cast<std::uint8_t>(destination_port >> 8);
        result[3] = static_cast<std::uint8_t>(destination_port & 0xFF);
        for (int i = 0; i < 4; ++i) {
            result[4 + i] = static_cast<std::uint8_t>(sequence >> (24 - 8 * i));
            result[8 + i] =
                static_cast<std::uint8_t>(acknowledgement >> (24 - 8 * i));
        }
        result[12] = 0x50;  // 5-word header
        result[13] = flags;
        result[14] = static_cast<std::uint8_t>(window >> 8);
        result[15] = static_cast<std::uint8_t>(window & 0xFF);
        std::copy(payload.begin(), payload.end(), result.begin() + 20);
        return result;
    }
};

}  // namespace controlcore::communication
