#pragma once

#include "ethernet.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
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
        const std::uint16_t name_block_length = static_cast<std::uint16_t>(
            2u + station_name.size() + (station_name.size() % 2u));
        payload.push_back(static_cast<std::uint8_t>(name_block_length >> 8));
        payload.push_back(static_cast<std::uint8_t>(name_block_length & 0xFF));
        payload.push_back(0);  // BlockInfo
        payload.push_back(0);
        payload.insert(payload.end(), station_name.begin(),
                       station_name.end());
        // Pad to an even block length.
        if (station_name.size() % 2 != 0) payload.push_back(0);
        payload.push_back(0x01);  // Option: IP
        payload.push_back(0x02);  // Suboption: IP parameter
        payload.push_back(0x00);  // BlockLength 14 = BlockInfo + 12 bytes
        payload.push_back(0x0E);
        payload.push_back(0);  // BlockInfo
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
            if (index + 2 > payload.size()) break;
            const std::uint16_t length = static_cast<std::uint16_t>(
                (payload[index] << 8) | payload[index + 1]);
            index += 2;
            const std::size_t block_end =
                std::min(payload.size(), index + length);
            if (option == 0x02 && suboption == 0x02) {
                // Skip BlockInfo; the station name follows it.
                const std::size_t value_start = std::min(block_end, index + 2);
                result.station_name.assign(
                    payload.begin() + static_cast<std::ptrdiff_t>(value_start),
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

enum class ProfinetDiagnosisSeverity : std::uint8_t { Maintenance, Fault };

[[nodiscard]] inline const char* profinet_severity_name(
    ProfinetDiagnosisSeverity value) noexcept {
    return value == ProfinetDiagnosisSeverity::Fault ? "fault" : "maintenance";
}

struct ProfinetDiagnosis {
    std::uint16_t channel = 0;
    std::uint16_t error_type = 0x0001;  // manufacturer-specific
    ProfinetDiagnosisSeverity severity = ProfinetDiagnosisSeverity::Fault;
    std::string text;
};

enum class ProfinetAlarmType : std::uint8_t {
    Diagnosis,
    Process,
    Pull,
    Plug
};

struct ProfinetAlarm {
    ProfinetAlarmType type = ProfinetAlarmType::Diagnosis;
    std::uint16_t sequence = 0;
    std::uint16_t channel = 0;
    ProfinetDiagnosis diagnosis;
};

struct ProfinetDeviceConfig {
    std::uint16_t frame_id = kProfinetRtFrameIdBase;
    std::size_t input_size = 8;   // bytes produced by the device
    std::size_t output_size = 8;  // bytes consumed from the controller
    std::int64_t watchdog_ns = 100'000'000;
    std::vector<std::uint8_t> safe_output;
    std::string station_name = "device";
    Ipv4Address ip = Ipv4Address::parse("192.168.0.10");
    Ipv4Address netmask = Ipv4Address::parse("255.255.255.0");
    Ipv4Address gateway = Ipv4Address::parse("192.168.0.1");
    MacAddress station_mac = MacAddress::parse("02:00:00:00:00:10");
    MacAddress controller_mac = MacAddress::parse("02:00:00:00:00:01");

    void validate() const {
        if (input_size == 0 || output_size == 0) {
            throw std::invalid_argument("invalid PROFINET IO size");
        }
        if (input_size > 1440 || output_size > 1440) {
            throw std::invalid_argument("PROFINET IO data exceeds frame");
        }
        if (watchdog_ns <= 0) {
            throw std::invalid_argument("invalid PROFINET watchdog");
        }
        if (!safe_output.empty() && safe_output.size() != output_size) {
            throw std::invalid_argument("PROFINET safe output size mismatch");
        }
        if (station_name.empty() || station_name.size() > 240) {
            throw std::invalid_argument("invalid PROFINET station name");
        }
        if (ip.octets[0] == 0) {
            throw std::invalid_argument("invalid PROFINET IP address");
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
        // 0x35 = primary / valid / run. Bit 0x80 is used as the virtual
        // problem indicator while the device has an active diagnosis; it is
        // a virtual-lab convention, not a conformance claim.
        frame.data_status =
            static_cast<std::uint8_t>(diagnosis_.empty() ? 0x35 : 0x35 | 0x80);
        frame.io_data = input_image_;
        last_produce_ns_ = now_ns;
        return frame;
    }

    // DCP responder: Identify (0x05) returns the commissioned identity,
    // Set (0x04) applies a new station name and/or IP parameters, and Hello
    // (0x06) answers with Identify. Requests with an unexpected XID are
    // ignored rather than answered with stale identities.
    [[nodiscard]] std::optional<ProfinetDcpMessage> handle_dcp(
        const ProfinetDcpMessage& request, std::uint32_t expected_xid) {
        if (request.frame_id != kProfinetDcpFrameId ||
            request.service_type != 0x00) {
            return std::nullopt;
        }
        if (expected_xid != 0 && request.xid != expected_xid) {
            return std::nullopt;
        }
        if (request.service_id == 0x04) {
            if (!request.station_name.empty()) {
                if (request.station_name.size() > 240) return std::nullopt;
                config_.station_name = request.station_name;
            }
            if (request.ip.octets[0] != 0) {
                config_.ip = request.ip;
                config_.netmask = request.netmask;
                config_.gateway = request.gateway;
            }
            ++set_requests_;
        } else if (request.service_id != 0x05 &&
                   request.service_id != 0x06) {
            return std::nullopt;
        }
        ProfinetDcpMessage response;
        response.service_id = 0x05;
        response.service_type = 0x01;
        response.xid = request.xid;
        response.station_name = config_.station_name;
        response.ip = config_.ip;
        response.netmask = config_.netmask;
        response.gateway = config_.gateway;
        return response;
    }

    void raise_diagnosis(ProfinetDiagnosis diagnosis) {
        diagnosis_.push_back(diagnosis);
        ProfinetAlarm alarm;
        alarm.type = ProfinetAlarmType::Diagnosis;
        alarm.sequence = alarm_sequence_++;
        alarm.channel = diagnosis.channel;
        alarm.diagnosis = diagnosis;
        alarms_.push_back(alarm);
    }

    void clear_diagnosis() { diagnosis_.clear(); }

    [[nodiscard]] const std::vector<ProfinetDiagnosis>& diagnosis() const noexcept {
        return diagnosis_;
    }
    [[nodiscard]] std::vector<ProfinetAlarm> take_alarms() {
        std::vector<ProfinetAlarm> result;
        result.swap(alarms_);
        return result;
    }
    [[nodiscard]] std::uint64_t set_requests() const noexcept {
        return set_requests_;
    }
    [[nodiscard]] const std::string& station_name() const noexcept {
        return config_.station_name;
    }
    [[nodiscard]] const Ipv4Address& ip_address() const noexcept {
        return config_.ip;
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
    std::vector<ProfinetDiagnosis> diagnosis_;
    std::vector<ProfinetAlarm> alarms_;
    std::uint16_t alarm_sequence_ = 0;
    std::uint64_t set_requests_ = 0;
};

// PROFINET IO controller (RT_CLASS_1 virtual subset). It produces cyclic
// output frames and consumes device input frames. The virtual network below
// connects it to one device; no raw Ethernet or IRT is implied.
struct ProfinetControllerConfig {
    std::uint16_t frame_id = kProfinetRtFrameIdBase;
    std::size_t output_size = 8;
    std::size_t input_size = 8;
    std::int64_t watchdog_ns = 100'000'000;
    MacAddress controller_mac = MacAddress::parse("02:00:00:00:00:01");
    MacAddress device_mac = MacAddress::parse("02:00:00:00:00:10");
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
    void consume_alarm(const ProfinetAlarm& alarm) { alarms_.push_back(alarm); }
    [[nodiscard]] const std::vector<ProfinetAlarm>& alarms() const noexcept {
        return alarms_;
    }

private:
    ProfinetControllerConfig config_;
    std::vector<std::uint8_t> output_image_;
    std::vector<std::uint8_t> input_image_;
    std::vector<ProfinetAlarm> alarms_;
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
        for (const ProfinetAlarm& alarm : device_.take_alarms()) {
            controller_.consume_alarm(alarm);
        }
        return consumed && received;
    }

    [[nodiscard]] ProfinetDcpMessage commission(
        const std::string& station_name, const Ipv4Address& ip,
        const Ipv4Address& netmask, const Ipv4Address& gateway) const {
        return device_.dcp_identify(station_name, ip, netmask, gateway);
    }

    // Commissioning exchange: Set applies name/IP, Identify reads them back.
    [[nodiscard]] std::optional<ProfinetDcpMessage> dcp(
        const ProfinetDcpMessage& request, std::uint32_t expected_xid = 0) {
        return device_.handle_dcp(request, expected_xid);
    }

private:
    ProfinetIoController& controller_;
    ProfinetIoDevice& device_;
};

// RT/IRT timing model. Execution of the schedule is real (it is evaluated
// against the virtual monotonic clock) but it is temporal emulation: it does
// not claim wire-level determinism, hardware timestamping or an IRT-capable
// controller. RT_CLASS_1 uses an isochronous cycle; RT_CLASS_3_IRT reserves a
// band inside that cycle.
enum class ProfinetRtClass : std::uint8_t { RtClass1, RtClass3Irt };

struct ProfinetCycleTiming {
    std::int64_t send_clock_ns = 1'000'000;  // 1 ms
    std::uint16_t reduction_ratio = 1;
    std::int64_t irt_band_ns = 0;  // 0 for RT_CLASS_1
    ProfinetRtClass rt_class = ProfinetRtClass::RtClass1;
    std::int64_t watchdog_factor = 3;

    void validate() const {
        if (send_clock_ns <= 0 || reduction_ratio == 0 ||
            watchdog_factor <= 0) {
            throw std::invalid_argument("invalid PROFINET cycle timing");
        }
        if (rt_class == ProfinetRtClass::RtClass3Irt &&
            (irt_band_ns <= 0 || irt_band_ns >= cycle_ns())) {
            throw std::invalid_argument("invalid PROFINET IRT band");
        }
        if (rt_class == ProfinetRtClass::RtClass1 && irt_band_ns != 0) {
            throw std::invalid_argument(
                "RT_CLASS_1 does not reserve an IRT band");
        }
    }

    [[nodiscard]] std::int64_t cycle_ns() const noexcept {
        return send_clock_ns * static_cast<std::int64_t>(reduction_ratio);
    }
    [[nodiscard]] std::int64_t watchdog_ns() const noexcept {
        return cycle_ns() * watchdog_factor;
    }
};

class ProfinetCycleScheduler {
public:
    explicit ProfinetCycleScheduler(ProfinetCycleTiming timing)
        : timing_(timing) {
        timing_.validate();
    }

    [[nodiscard]] std::int64_t cycle_index(std::int64_t now_ns) const noexcept {
        return now_ns / timing_.cycle_ns();
    }
    [[nodiscard]] bool at_boundary(std::int64_t now_ns) const noexcept {
        return now_ns % timing_.cycle_ns() == 0;
    }
    [[nodiscard]] std::int64_t phase_ns(std::int64_t now_ns) const noexcept {
        const std::int64_t remainder = now_ns % timing_.cycle_ns();
        return remainder < 0 ? remainder + timing_.cycle_ns() : remainder;
    }
    [[nodiscard]] std::int64_t jitter_ns(std::int64_t now_ns) const noexcept {
        return phase_ns(now_ns);
    }
    [[nodiscard]] bool in_irt_band(std::int64_t now_ns) const noexcept {
        return timing_.rt_class == ProfinetRtClass::RtClass3Irt &&
               phase_ns(now_ns) < timing_.irt_band_ns;
    }
    // Records a missed send instant. It reports the number of whole cycles
    // skipped without synthesising a frame, so the caller can apply its
    // watchdog/safe-output policy.
    std::uint64_t observe(std::int64_t now_ns) {
        if (!started_) {
            started_ = true;
            last_cycle_ = cycle_index(now_ns);
            return 0;
        }
        const std::int64_t current = cycle_index(now_ns);
        std::uint64_t missed = 0;
        if (current > last_cycle_ + 1) {
            missed = static_cast<std::uint64_t>(current - last_cycle_ - 1);
            missed_cycles_ += missed;
        }
        if (current > last_cycle_) last_cycle_ = current;
        return missed;
    }

    [[nodiscard]] const ProfinetCycleTiming& timing() const noexcept {
        return timing_;
    }
    [[nodiscard]] std::uint64_t missed_cycles() const noexcept {
        return missed_cycles_;
    }

private:
    ProfinetCycleTiming timing_;
    std::int64_t last_cycle_ = 0;
    bool started_ = false;
    std::uint64_t missed_cycles_ = 0;
};

}  // namespace controlcore::communication
