#pragma once

#include "ethernet.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::communication {

inline constexpr std::uint16_t kProfinetEtherType = 0x8892;
inline constexpr std::uint16_t kProfinetDcpFrameId = 0xFEFE;
inline constexpr std::uint16_t kProfinetRtFrameIdBase = 0x8000;

// PROFINET RT cyclic frame (RT_CLASS_1 subset): EtherType 0x8892, FrameID,
// IO data, cycle counter, data status and transfer status. The payload is
// exchanged on the Ethernet frame codec; raw-socket transmission and IRT
// scheduling remain physical-phase work.
struct ProfinetRtFrame {
    std::uint16_t frame_id = kProfinetRtFrameIdBase;
    std::uint16_t cycle_counter = 0;
    std::uint8_t data_status = 0x35;  // primary, valid, run
    std::uint8_t transfer_status = 0;
    std::vector<std::uint8_t> io_data;

    [[nodiscard]] std::vector<std::uint8_t> encode_payload() const {
        if (io_data.size() > 1400) {
            throw std::invalid_argument("PROFINET IO data too large");
        }
        std::vector<std::uint8_t> payload;
        payload.reserve(6 + io_data.size());
        payload.push_back(static_cast<std::uint8_t>(frame_id >> 8));
        payload.push_back(static_cast<std::uint8_t>(frame_id & 0xFF));
        payload.insert(payload.end(), io_data.begin(), io_data.end());
        payload.push_back(static_cast<std::uint8_t>(cycle_counter >> 8));
        payload.push_back(static_cast<std::uint8_t>(cycle_counter & 0xFF));
        payload.push_back(data_status);
        payload.push_back(transfer_status);
        return payload;
    }

    [[nodiscard]] EthernetFrame encode(const MacAddress& source,
                                       const MacAddress& destination)
        const {
        EthernetFrame frame;
        frame.destination = destination;
        frame.source = source;
        frame.ether_type = kProfinetEtherType;
        frame.payload = encode_payload();
        return frame;
    }

    [[nodiscard]] static ProfinetRtFrame decode(const EthernetFrame& frame) {
        if (frame.ether_type != kProfinetEtherType) {
            throw std::invalid_argument("not a PROFINET Ethernet frame");
        }
        if (frame.payload.size() < 6) {
            throw std::invalid_argument("PROFINET frame too short");
        }
        ProfinetRtFrame result;
        result.frame_id =
            static_cast<std::uint16_t>((frame.payload[0] << 8) |
                                       frame.payload[1]);
        const std::size_t data_size = frame.payload.size() - 6;
        result.io_data.assign(frame.payload.begin() + 2,
                              frame.payload.begin() +
                                  static_cast<std::ptrdiff_t>(2 + data_size));
        const std::size_t tail = 2 + data_size;
        result.cycle_counter = static_cast<std::uint16_t>(
            (frame.payload[tail] << 8) | frame.payload[tail + 1]);
        result.data_status = frame.payload[tail + 2];
        result.transfer_status = frame.payload[tail + 3];
        return result;
    }

    [[nodiscard]] bool data_valid() const noexcept {
        return (data_status & 0x04) != 0;  // DataStatus.State == Primary
    }
};

// DCP identify request/response subset. It carries station name and IPv4
// parameters, which is what the virtual PLC needs for commissioning.
struct ProfinetDcpMessage {
    std::uint16_t frame_id = kProfinetDcpFrameId;
    std::uint8_t service_id = 0x05;  // Identify
    std::uint8_t service_type = 0x00;  // Request
    std::uint32_t xid = 0;
    std::uint16_t response_delay = 0;
    std::string station_name;
    Ipv4Address ip;
    Ipv4Address netmask;
    Ipv4Address gateway;

    [[nodiscard]] std::vector<std::uint8_t> encode() const {
        std::vector<std::uint8_t> payload;
        payload.push_back(static_cast<std::uint8_t>(frame_id >> 8));
        payload.push_back(static_cast<std::uint8_t>(frame_id & 0xFF));
        payload.push_back(service_id);
        payload.push_back(service_type);
        for (int i = 3; i >= 0; --i) {
            payload.push_back(
                static_cast<std::uint8_t>((xid >> (8 * i)) & 0xFF));
        }
        payload.push_back(static_cast<std::uint8_t>(response_delay >> 8));
        payload.push_back(static_cast<std::uint8_t>(response_delay & 0xFF));
        payload.push_back(0x02);  // Option: device properties
        payload.push_back(0x02);  // Suboption: station name
        payload.push_back(static_cast<std::uint8_t>(station_name.size()));
        payload.insert(payload.end(), station_name.begin(),
                       station_name.end());
        // Pad to an even block length.
        if (station_name.size() % 2 != 0) payload.push_back(0);
        payload.push_back(0x01);  // Option: IP
        payload.push_back(0x02);  // Suboption: IP parameter
        payload.push_back(14);
        payload.push_back(0);  // block info
        payload.push_back(0);
        payload.insert(payload.end(), ip.octets.begin(), ip.octets.end());
        payload.insert(payload.end(), netmask.octets.begin(),
                       netmask.octets.end());
        payload.insert(payload.end(), gateway.octets.begin(),
                       gateway.octets.end());
        return payload;
    }

    [[nodiscard]] static ProfinetDcpMessage decode(
        const std::vector<std::uint8_t>& payload) {
        if (payload.size() < 4) {
            throw std::invalid_argument("DCP message too short");
        }
        ProfinetDcpMessage result;
        result.frame_id =
            static_cast<std::uint16_t>((payload[0] << 8) | payload[1]);
        if (result.frame_id != kProfinetDcpFrameId) {
            throw std::invalid_argument("not a DCP frame");
        }
        result.service_id = payload[2];
        result.service_type = payload[3];
        std::size_t index = 4;
        if (payload.size() >= 10) {
            result.xid = 0;
            for (int i = 0; i < 4; ++i) {
                result.xid = (result.xid << 8) | payload[index++];
            }
            result.response_delay =
                static_cast<std::uint16_t>((payload[index] << 8) |
                                           payload[index + 1]);
            index += 2;
        }
        while (index + 2 <= payload.size()) {
            const std::uint8_t option = payload[index++];
            const std::uint8_t suboption = payload[index++];
            if (index >= payload.size()) break;
            const std::uint8_t length = payload[index++];
            const std::size_t block_end =
                std::min(payload.size(), index + length);
            if (option == 0x02 && suboption == 0x02) {
                result.station_name.assign(
                    payload.begin() + static_cast<std::ptrdiff_t>(index),
                    payload.begin() +
                        static_cast<std::ptrdiff_t>(block_end));
                while (!result.station_name.empty() &&
                       result.station_name.back() == '\0') {
                    result.station_name.pop_back();
                }
            } else if (option == 0x01 && suboption == 0x02 &&
                       length >= 14) {
                std::copy_n(payload.begin() +
                                static_cast<std::ptrdiff_t>(index + 2),
                            4, result.ip.octets.begin());
                std::copy_n(payload.begin() +
                                static_cast<std::ptrdiff_t>(index + 6),
                            4, result.netmask.octets.begin());
                std::copy_n(payload.begin() +
                                static_cast<std::ptrdiff_t>(index + 10),
                            4, result.gateway.octets.begin());
            }
            index = block_end;
            if (length % 2 != 0) ++index;
        }
        return result;
    }
};

struct ProfinetDeviceConfig {
    std::uint16_t frame_id = kProfinetRtFrameIdBase;
    std::size_t input_size = 8;   // bytes produced by the device
    std::size_t output_size = 8;  // bytes consumed from the controller
    std::int64_t watchdog_ns = 100'000'000;
    std::vector<std::uint8_t> safe_output;

    void validate() const {
        if (input_size == 0 || output_size == 0) {
            throw std::invalid_argument("invalid PROFINET IO size");
        }
        if (watchdog_ns <= 0) {
            throw std::invalid_argument("invalid PROFINET watchdog");
        }
        if (!safe_output.empty() && safe_output.size() != output_size) {
            throw std::invalid_argument("PROFINET safe output size mismatch");
        }
    }
};

// PROFINET IO device. It produces cyclic frames from its input image and
// consumes controller output frames. Loss of cyclic traffic invalidates the
// data status and applies the configured safe output.
class ProfinetIoDevice {
public:
    explicit ProfinetIoDevice(ProfinetDeviceConfig config)
        : config_(std::move(config)),
          input_image_(config_.input_size, 0),
          output_image_(config_.output_size, 0),
          safe_output_(config_.safe_output.empty()
                           ? std::vector<std::uint8_t>(config_.output_size, 0)
                           : config_.safe_output) {
        config_.validate();
    }

    [[nodiscard]] ProfinetRtFrame produce(std::int64_t now_ns) {
        ProfinetRtFrame frame;
        frame.frame_id = config_.frame_id;
        frame.cycle_counter = static_cast<std::uint16_t>(cycle_++);
        frame.data_status = 0x35;
        frame.io_data = input_image_;
        last_produce_ns_ = now_ns;
        return frame;
    }

    bool consume(const ProfinetRtFrame& frame, std::int64_t now_ns) {
        if (frame.frame_id != config_.frame_id) return false;
        if (frame.io_data.size() != config_.output_size) return false;
        if (last_consume_ns_ != 0 &&
            frame.cycle_counter == last_cycle_counter_) {
            return false;  // duplicate cycle
        }
        last_cycle_counter_ = frame.cycle_counter;
        last_consume_ns_ = now_ns;
        output_image_ = frame.io_data;
        data_valid_ = frame.data_valid();
        if (!data_valid_) apply_safe_output();
        return true;
    }

    // Watchdog: a missing cyclic frame invalidates the data and applies the
    // safe output. It never holds the last command silently.
    void tick(std::int64_t now_ns) {
        if (last_consume_ns_ != 0 &&
            now_ns - last_consume_ns_ > config_.watchdog_ns) {
            data_valid_ = false;
            apply_safe_output();
        }
    }

    [[nodiscard]] const std::vector<std::uint8_t>& output_image() const noexcept {
        return output_image_;
    }
    [[nodiscard]] bool data_valid() const noexcept { return data_valid_; }
    [[nodiscard]] std::vector<std::uint8_t>& input_image() noexcept {
        return input_image_;
    }
    [[nodiscard]] const ProfinetDeviceConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] std::uint64_t lost_cycles() const noexcept {
        return lost_cycles_;
    }

    [[nodiscard]] ProfinetDcpMessage dcp_identify(
        const std::string& station_name, const Ipv4Address& ip,
        const Ipv4Address& netmask, const Ipv4Address& gateway) const {
        ProfinetDcpMessage message;
        message.service_id = 0x05;
        message.service_type = 0x01;  // response
        message.station_name = station_name;
        message.ip = ip;
        message.netmask = netmask;
        message.gateway = gateway;
        return message;
    }

private:
    void apply_safe_output() {
        if (output_image_ != safe_output_) ++lost_cycles_;
        output_image_ = safe_output_;
    }

    ProfinetDeviceConfig config_;
    std::vector<std::uint8_t> input_image_;
    std::vector<std::uint8_t> output_image_;
    std::vector<std::uint8_t> safe_output_;
    std::uint16_t cycle_ = 0;
    std::uint16_t last_cycle_counter_ = 0;
    std::int64_t last_produce_ns_ = 0;
    std::int64_t last_consume_ns_ = 0;
    bool data_valid_ = false;
    std::uint64_t lost_cycles_ = 0;
};

// PROFINET IO controller (RT_CLASS_1 virtual subset). It produces cyclic
// output frames and consumes device input frames. The virtual network below
// connects it to one device; no raw Ethernet or IRT is implied.
struct ProfinetControllerConfig {
    std::uint16_t frame_id = kProfinetRtFrameIdBase;
    std::size_t output_size = 8;
    std::size_t input_size = 8;
    std::int64_t watchdog_ns = 100'000'000;
};

class ProfinetIoController {
public:
    explicit ProfinetIoController(ProfinetControllerConfig config)
        : config_(config),
          output_image_(config.output_size, 0),
          input_image_(config.input_size, 0) {
        if (config_.output_size == 0 || config_.input_size == 0 ||
            config_.watchdog_ns <= 0) {
            throw std::invalid_argument("invalid PROFINET controller config");
        }
    }

    [[nodiscard]] ProfinetRtFrame produce(std::int64_t now_ns) {
        ProfinetRtFrame frame;
        frame.frame_id = config_.frame_id;
        frame.cycle_counter = cycle_++;
        frame.data_status = 0x35;
        frame.io_data = output_image_;
        last_produce_ns_ = now_ns;
        return frame;
    }

    bool consume(const ProfinetRtFrame& frame, std::int64_t now_ns) {
        if (frame.frame_id != config_.frame_id) return false;
        if (frame.io_data.size() != config_.input_size) return false;
        last_consume_ns_ = now_ns;
        input_image_ = frame.io_data;
        data_valid_ = frame.data_valid();
        return true;
    }

    void tick(std::int64_t now_ns) {
        if (last_consume_ns_ != 0 &&
            now_ns - last_consume_ns_ > config_.watchdog_ns) {
            data_valid_ = false;
        }
    }

    [[nodiscard]] std::vector<std::uint8_t>& output_image() noexcept {
        return output_image_;
    }
    [[nodiscard]] const std::vector<std::uint8_t>& input_image() const noexcept {
        return input_image_;
    }
    [[nodiscard]] bool data_valid() const noexcept { return data_valid_; }
    [[nodiscard]] const ProfinetControllerConfig& config() const noexcept {
        return config_;
    }

private:
    ProfinetControllerConfig config_;
    std::vector<std::uint8_t> output_image_;
    std::vector<std::uint8_t> input_image_;
    std::uint16_t cycle_ = 0;
    bool data_valid_ = false;
    std::int64_t last_produce_ns_ = 0;
    std::int64_t last_consume_ns_ = 0;
};

// Virtual PROFINET link. It performs the cyclic exchange and DCP identify
// in-process so both endpoints are real protocol implementations, not a
// predefined result. Raw-socket transmission remains a physical-phase gap.
class ProfinetVirtualNetwork {
public:
    ProfinetVirtualNetwork(ProfinetIoController& controller,
                           ProfinetIoDevice& device)
        : controller_(controller), device_(device) {}

    bool exchange(std::int64_t now_ns) {
        const ProfinetRtFrame output = controller_.produce(now_ns);
        const bool consumed = device_.consume(output, now_ns);
        const ProfinetRtFrame input = device_.produce(now_ns);
        const bool received = controller_.consume(input, now_ns);
        controller_.tick(now_ns);
        device_.tick(now_ns);
        return consumed && received;
    }

    [[nodiscard]] ProfinetDcpMessage commission(
        const std::string& station_name, const Ipv4Address& ip,
        const Ipv4Address& netmask, const Ipv4Address& gateway) const {
        return device_.dcp_identify(station_name, ip, netmask, gateway);
    }

private:
    ProfinetIoController& controller_;
    ProfinetIoDevice& device_;
};

}  // namespace controlcore::communication
