#pragma once

#include "../communication/modbus_tcp.hpp"
#include "../communication/opcua.hpp"
#include "../communication/profinet.hpp"
#include "../integration/family_bench.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::platform {

enum class PlatformKind : std::uint8_t { Esp32S3, PlcS7_1200G2 };

[[nodiscard]] inline const char* platform_name(PlatformKind kind) noexcept {
    switch (kind) {
        case PlatformKind::Esp32S3: return "ESP32-S3";
        case PlatformKind::PlcS7_1200G2: return "SIMATIC S7-1200 G2";
    }
    return "unknown";
}

struct PlatformConfig {
    PlatformKind kind = PlatformKind::Esp32S3;
    std::string name = "controller";
    std::int64_t scan_period_ns = 1'000'000;
    std::int64_t watchdog_ns = 50'000'000;
    std::uint16_t modbus_port = 1502;
    std::uint16_t profinet_frame_id = 0x8000;
    double maximum_speed_rpm = 3000.0;

    void validate() const {
        if (scan_period_ns <= 0 || watchdog_ns <= 0) {
            throw std::invalid_argument("invalid platform timing");
        }
        if ((scan_period_ns % 1'000'000) != 0) {
            throw std::invalid_argument(
                "platform scan period must be a whole millisecond");
        }
        if (!(maximum_speed_rpm > 0.0)) {
            throw std::invalid_argument("invalid platform speed limit");
        }
    }
};

// Modbus holding register map shared with the OPC UA address space.
namespace register_map {
inline constexpr std::uint16_t kCommandWord = 0;
inline constexpr std::uint16_t kSpeedReference = 1;
inline constexpr std::uint16_t kPositionReference = 2;
inline constexpr std::uint16_t kMode = 3;
inline constexpr std::uint16_t kHeartbeat = 4;
inline constexpr std::uint16_t kStateCode = 0;
inline constexpr std::uint16_t kSpeedActual = 1;
inline constexpr std::uint16_t kCurrentActual = 2;
inline constexpr std::uint16_t kPositionActual = 3;
inline constexpr std::uint16_t kFaultFlags = 4;
inline constexpr std::uint16_t kScanCount = 5;
inline constexpr std::uint16_t kWatchdogOk = 6;
}  // namespace register_map

inline constexpr std::uint16_t kCommandEnable = 0x0001;
inline constexpr std::uint16_t kCommandStart = 0x0002;
inline constexpr std::uint16_t kCommandStop = 0x0004;
inline constexpr std::uint16_t kCommandReset = 0x0008;

// Virtual ESP32-S3 or S7-1200 G2 controller. The scan cycle, process image,
// watchdog and network endpoints are simulated; the controlled axis is a real
// FamilyBench (B6-B8 plant plus B14/B15/B16 control). Commands enter through
// Modbus TCP, OPC UA or PROFINET and are never injected below the platform.
class VirtualController {
public:
    VirtualController(PlatformConfig config, integration::FamilyBench* bench)
        : config_(std::move(config)),
          bench_(bench),
          bank_(32, 16),
          modbus_(bank_),
          opcua_space_(),
          opcua_(opcua_space_),
          profinet_(profinet_config()) {
        config_.validate();
        initialize_opcua();
    }

    [[nodiscard]] const PlatformConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] PlatformKind kind() const noexcept { return config_.kind; }

    [[nodiscard]] std::vector<std::uint8_t> handle_modbus(
        const std::vector<std::uint8_t>& request) {
        mark_command_activity();
        return modbus_.handle(request);
    }

    [[nodiscard]] std::vector<std::uint8_t> handle_opcua(
        const std::vector<std::uint8_t>& request) {
        const std::vector<std::uint8_t> response = opcua_.handle(request);
        sync_opcua_to_registers();
        mark_command_activity();
        return response;
    }

    [[nodiscard]] communication::ModbusRegisterBank& registers() noexcept {
        return bank_;
    }
    [[nodiscard]] communication::opcua::AddressSpace& opcua_space() noexcept {
        return opcua_space_;
    }
    [[nodiscard]] communication::ProfinetIoDevice& profinet() noexcept {
        return profinet_;
    }
    [[nodiscard]] communication::ModbusTcpServer& modbus_server() noexcept {
        return modbus_;
    }
    [[nodiscard]] communication::opcua::Server& opcua_server() noexcept {
        return opcua_;
    }

    // One controller scan. Commands are latched from the process image before
    // the axis advances, so the response corresponds to that scan.
    void tick(std::int64_t now_ns) {
        apply_process_image(now_ns);
        if (bench_ != nullptr) {
            bench_->advance_ms(
                static_cast<int>(config_.scan_period_ns / 1'000'000));
        }
        ++scan_count_;
        profinet_.tick(now_ns);
        update_process_image(now_ns);
        check_watchdog(now_ns);
    }

    void advance_ms(int milliseconds) {
        if (milliseconds < 0) {
            throw std::invalid_argument("advance requires non-negative ms");
        }
        const int scan_ms =
            static_cast<int>(config_.scan_period_ns / 1'000'000);
        int remaining = milliseconds;
        while (remaining >= scan_ms) {
            tick(next_time_ns_);
            next_time_ns_ += config_.scan_period_ns;
            remaining -= scan_ms;
        }
    }

    [[nodiscard]] std::uint16_t state_code() const noexcept {
        return bank_.input(register_map::kStateCode);
    }
    [[nodiscard]] double speed_rpm() const noexcept {
        return static_cast<double>(bank_.input(register_map::kSpeedActual)) /
               10.0;
    }
    [[nodiscard]] bool watchdog_ok() const noexcept {
        return bank_.input(register_map::kWatchdogOk) != 0;
    }
    [[nodiscard]] std::uint64_t scan_count() const noexcept {
        return scan_count_;
    }
    [[nodiscard]] communication::ProfinetRtFrame produce_profinet(
        std::int64_t now_ns) {
        return profinet_.produce(now_ns);
    }
    [[nodiscard]] bool consume_profinet(
        const communication::ProfinetRtFrame& frame, std::int64_t now_ns) {
        const bool accepted = profinet_.consume(frame, now_ns);
        if (accepted && profinet_.data_valid()) {
            // Output image: command word (2), speed reference x10 (2).
            const auto& image = profinet_.output_image();
            if (image.size() >= 4) {
                const std::uint16_t command = static_cast<std::uint16_t>(
                    (image[0] << 8) | image[1]);
                const std::uint16_t speed = static_cast<std::uint16_t>(
                    (image[2] << 8) | image[3]);
                bank_.set_holding(register_map::kCommandWord, command);
                bank_.set_holding(register_map::kSpeedReference, speed);
                mark_command_activity();
            }
        }
        return accepted;
    }

    void set_bench(integration::FamilyBench* bench) noexcept { bench_ = bench; }

private:
    [[nodiscard]] communication::ProfinetDeviceConfig profinet_config() const {
        communication::ProfinetDeviceConfig config;
        config.frame_id = config_.profinet_frame_id;
        config.input_size = 8;
        config.output_size = 8;
        config.watchdog_ns = config_.watchdog_ns;
        config.safe_output = {0, 0, 0, 0, 0, 0, 0, 0};
        return config;
    }

    void initialize_opcua() {
        using namespace communication::opcua;
        opcua_space_.add_variable(NodeId::numeric_id(2, 1), "CommandWord",
                                  Variant::make_uint32(0), true);
        opcua_space_.add_variable(NodeId::numeric_id(2, 2), "SpeedReferenceRpm",
                                  Variant::make_double(0.0), true);
        opcua_space_.add_variable(NodeId::numeric_id(2, 3), "StateCode",
                                  Variant::make_uint32(0), false);
        opcua_space_.add_variable(NodeId::numeric_id(2, 4), "SpeedActualRpm",
                                  Variant::make_double(0.0), false);
        opcua_space_.add_variable(NodeId::numeric_id(2, 5), "CurrentActualA",
                                  Variant::make_double(0.0), false);
        opcua_space_.add_variable(NodeId::numeric_id(2, 6), "FaultFlags",
                                  Variant::make_uint32(0), false);
        opcua_space_.add_variable(NodeId::numeric_id(2, 7), "WatchdogOk",
                                  Variant::make_bool(true), false);
    }

    void sync_opcua_to_registers() {
        using namespace communication::opcua;
        Variant value;
        std::uint32_t status = 0;
        if (opcua_space_.read(NodeId::numeric_id(2, 1), value, status) &&
            value.type == Variant::Type::UInt32) {
            bank_.set_holding(register_map::kCommandWord,
                              static_cast<std::uint16_t>(value.uint32_value));
        }
        if (opcua_space_.read(NodeId::numeric_id(2, 2), value, status) &&
            value.type == Variant::Type::Double) {
            const double clamped =
                std::clamp(value.double_value, -config_.maximum_speed_rpm,
                           config_.maximum_speed_rpm);
            bank_.set_holding(register_map::kSpeedReference,
                              static_cast<std::uint16_t>(
                                  std::lround(std::abs(clamped) * 10.0)) |
                                  (clamped < 0.0 ? 0x8000 : 0));
        }
    }

    void mark_command_activity() noexcept {
        last_command_ns_ = now_ns_;
        has_command_ = true;
    }

    void apply_process_image(std::int64_t now_ns) {
        now_ns_ = now_ns;
        const std::uint16_t command = bank_.holding(register_map::kCommandWord);
        const bool enable = (command & kCommandEnable) != 0;
        const bool start = (command & kCommandStart) != 0;
        const bool stop = (command & kCommandStop) != 0;
        const bool reset = (command & kCommandReset) != 0;
        if (command != last_command_word_) {
            last_command_ns_ = now_ns;
            last_command_word_ = command;
            has_command_ = true;
            watchdog_fault_ = false;
        }
        if (bank_.holding(register_map::kSpeedReference) != last_speed_word_) {
            last_command_ns_ = now_ns;
            last_speed_word_ = bank_.holding(register_map::kSpeedReference);
            has_command_ = true;
        }
        if (bank_.holding(register_map::kHeartbeat) != last_heartbeat_word_) {
            last_command_ns_ = now_ns;
            last_heartbeat_word_ = bank_.holding(register_map::kHeartbeat);
            has_command_ = true;
        }
        if (bench_ == nullptr) return;

        if (reset && !reset_previous_) bench_->reset();
        if (stop && !stop_previous_) bench_->stop();
        if (enable && !enable_previous_) bench_->enable();
        if (start && !start_previous_) {
            const std::uint16_t word =
                bank_.holding(register_map::kSpeedReference);
            const bool negative = (word & 0x8000) != 0;
            const double magnitude = static_cast<double>(word & 0x7FFF) / 10.0;
            bench_->start_speed(negative ? -magnitude : magnitude);
        }
        reset_previous_ = reset;
        stop_previous_ = stop;
        enable_previous_ = enable;
        start_previous_ = start;
    }

    void update_process_image(std::int64_t now_ns) {
        (void)now_ns;
        if (bench_ != nullptr) {
            const integration::FamilyBenchSnapshot state = bench_->snapshot();
            bank_.set_input(register_map::kStateCode,
                            static_cast<std::uint16_t>(state.state));
            bank_.set_input(
                register_map::kSpeedActual,
                static_cast<std::uint16_t>(static_cast<std::int16_t>(
                    std::lround(std::clamp(state.speed_rpm, -3000.0, 3000.0) *
                                10.0))));
            bank_.set_input(
                register_map::kCurrentActual,
                static_cast<std::uint16_t>(static_cast<std::uint16_t>(
                    std::lround(std::clamp(state.current_a, 0.0, 65.0) *
                                100.0))));
            bank_.set_input(
                register_map::kPositionActual,
                static_cast<std::uint16_t>(static_cast<std::int16_t>(
                    std::lround(std::clamp(state.position_rad, -30.0, 30.0) *
                                1000.0))));
            std::uint16_t flags = 0;
            if (state.protection_trip) flags |= 0x01;
            if (state.protection_latched) flags |= 0x02;
            if (state.family_latched) flags |= 0x04;
            if (state.state == state::State::Fault) flags |= 0x08;
            bank_.set_input(register_map::kFaultFlags, flags);
        }
        bank_.set_input(register_map::kScanCount,
                        static_cast<std::uint16_t>(scan_count_ & 0xFFFF));
        bank_.set_input(register_map::kWatchdogOk, watchdog_ok_ ? 1 : 0);

        // Mirror the read-only process image into OPC UA.
        using namespace communication::opcua;
        std::uint32_t status = 0;
        (void)status;
        (void)opcua_space_.force_update(
            NodeId::numeric_id(2, 3),
            Variant::make_uint32(bank_.input(register_map::kStateCode)));
        (void)opcua_space_.force_update(
            NodeId::numeric_id(2, 4),
            Variant::make_double(
                static_cast<double>(bank_.input(register_map::kSpeedActual)) /
                10.0));
        (void)opcua_space_.force_update(
            NodeId::numeric_id(2, 5),
            Variant::make_double(
                static_cast<double>(bank_.input(register_map::kCurrentActual)) /
                100.0));
        (void)opcua_space_.force_update(
            NodeId::numeric_id(2, 6),
            Variant::make_uint32(bank_.input(register_map::kFaultFlags)));
        (void)opcua_space_.force_update(NodeId::numeric_id(2, 7),
                                        Variant::make_bool(watchdog_ok_));

        // PROFINET input image: state, speed x10, current x100, flags.
        auto& image = profinet_.input_image();
        if (image.size() >= 8) {
            const std::uint16_t speed =
                bank_.input(register_map::kSpeedActual);
            const std::uint16_t current =
                bank_.input(register_map::kCurrentActual);
            image = {static_cast<std::uint8_t>(
                         bank_.input(register_map::kStateCode) >> 8),
                     static_cast<std::uint8_t>(
                         bank_.input(register_map::kStateCode) & 0xFF),
                     static_cast<std::uint8_t>(speed >> 8),
                     static_cast<std::uint8_t>(speed & 0xFF),
                     static_cast<std::uint8_t>(current >> 8),
                     static_cast<std::uint8_t>(current & 0xFF),
                     static_cast<std::uint8_t>(
                         bank_.input(register_map::kFaultFlags) >> 8),
                     static_cast<std::uint8_t>(
                         bank_.input(register_map::kFaultFlags) & 0xFF)};
        }
    }

    void check_watchdog(std::int64_t now_ns) {
        if (bench_ == nullptr) return;
        if (watchdog_fault_) {
            watchdog_ok_ = false;
            return;
        }
        const bool active = bench_->snapshot().state == state::State::Running ||
                            bench_->snapshot().state == state::State::Enabled;
        if (!active) {
            watchdog_ok_ = true;
            return;
        }
        const bool expired =
            has_command_ && now_ns - last_command_ns_ > config_.watchdog_ns;
        if (expired) {
            watchdog_fault_ = true;
            watchdog_ok_ = false;
            bench_->stop();
        } else {
            watchdog_ok_ = true;
        }
    }

    PlatformConfig config_;
    integration::FamilyBench* bench_ = nullptr;
    communication::ModbusRegisterBank bank_;
    communication::ModbusTcpServer modbus_;
    communication::opcua::AddressSpace opcua_space_;
    communication::opcua::Server opcua_;
    communication::ProfinetIoDevice profinet_;
    std::uint64_t scan_count_ = 0;
    std::int64_t now_ns_ = 0;
    std::int64_t next_time_ns_ = 0;
    std::int64_t last_command_ns_ = 0;
    std::uint16_t last_command_word_ = 0;
    std::uint16_t last_speed_word_ = 0;
    std::uint16_t last_heartbeat_word_ = 0;
    bool enable_previous_ = false;
    bool start_previous_ = false;
    bool stop_previous_ = false;
    bool reset_previous_ = false;
    bool watchdog_ok_ = true;
    bool has_command_ = false;
    bool watchdog_fault_ = false;
};

// Architecture A: ESP32-S3 owns the axis and exposes Modbus TCP/OPC UA.
// Architecture B: S7-1200 G2 owns the axis with PROFINET cyclic IO plus
// Modbus TCP/OPC UA. Architecture C: the PLC supervises and the ESP32 executes;
// the heartbeat contract forces the ESP32 to stop if the PLC disappears.
class IndependentArchitecture {
public:
    IndependentArchitecture(PlatformConfig config,
                            integration::FamilyBench& bench)
        : controller_(std::move(config), &bench) {}

    [[nodiscard]] VirtualController& controller() noexcept {
        return controller_;
    }
    void advance_ms(int milliseconds) { controller_.advance_ms(milliseconds); }

private:
    VirtualController controller_;
};

struct HybridConfig {
    PlatformConfig plc;
    PlatformConfig esp32;
    std::int64_t heartbeat_timeout_ns = 50'000'000;
};

class HybridArchitecture {
public:
    HybridArchitecture(HybridConfig config, integration::FamilyBench& bench)
        : plc_(std::move(config.plc), nullptr),
          esp32_(std::move(config.esp32), &bench),
          heartbeat_timeout_ns_(config.heartbeat_timeout_ns) {
        if (heartbeat_timeout_ns_ <= 0) {
            throw std::invalid_argument("invalid hybrid heartbeat timeout");
        }
        plc_.registers().set_holding(register_map::kCommandWord, 0);
    }

    [[nodiscard]] VirtualController& plc() noexcept { return plc_; }
    [[nodiscard]] VirtualController& esp32() noexcept { return esp32_; }

    void fail_heartbeat(bool failed) noexcept { heartbeat_failed_ = failed; }

    void tick(std::int64_t now_ns) {
        // PLC process image -> ESP32 command registers (architecture C link).
        if (!heartbeat_failed_) {
            esp32_.registers().set_holding(
                register_map::kCommandWord,
                plc_.registers().holding(register_map::kCommandWord));
            esp32_.registers().set_holding(
                register_map::kSpeedReference,
                plc_.registers().holding(register_map::kSpeedReference));
            plc_.registers().set_holding(
                register_map::kHeartbeat,
                static_cast<std::uint16_t>(heartbeat_++));
            esp32_.registers().set_holding(
                register_map::kHeartbeat,
                plc_.registers().holding(register_map::kHeartbeat));
        }
        plc_.tick(now_ns);
        esp32_.tick(now_ns);
        // Feedback to the PLC process image.
        for (std::uint16_t i = 0; i < 7; ++i) {
            plc_.registers().set_input(
                i, esp32_.registers().input(i));
        }
        if (heartbeat_failed_) {
            plc_.registers().set_input(register_map::kWatchdogOk, 0);
        }
    }

    void advance_ms(int milliseconds) {
        const int scan_ms =
            static_cast<int>(esp32_.config().scan_period_ns / 1'000'000);
        int remaining = milliseconds;
        while (remaining >= scan_ms) {
            tick(now_ns_);
            now_ns_ += esp32_.config().scan_period_ns;
            remaining -= scan_ms;
        }
    }

    [[nodiscard]] bool heartbeat_failed() const noexcept {
        return heartbeat_failed_;
    }

private:
    VirtualController plc_;
    VirtualController esp32_;
    std::int64_t heartbeat_timeout_ns_;
    std::uint16_t heartbeat_ = 0;
    std::int64_t now_ns_ = 0;
    bool heartbeat_failed_ = false;
};

}  // namespace controlcore::platform
