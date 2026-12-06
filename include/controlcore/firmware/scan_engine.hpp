#pragma once

#include "controlcore/communication/process_image.hpp"
#include "controlcore/firmware/transport_governor.hpp"

#include <cstdint>
#include <stdexcept>

namespace controlcore::firmware {

// Portable firmware scan: transport supervision, input validity gating and
// process-image serialisation. It does not implement motion regulation,
// protection thresholds or the state machine; those remain owned by the
// portable C++20 core. The SCL port mirrors exactly these rules and nothing
// else.
class ScanEngine {
public:
    struct Config {
        std::int64_t watchdog_ns = 50'000'000;
        std::uint16_t maximum_speed_word = 30'000;  // 3000.0 rpm at x10
    };

    struct Input {
        std::int64_t now_ns = 0;
        std::uint16_t command_word = 0;
        std::uint16_t speed_reference = 0;
        std::uint16_t heartbeat = 0;
        uint16_t input_status = 0;
        bool axis_active = false;
        bool inputs_valid = true;
        bool persistence_ok = true;
        bool protection_trip = false;
    };

    struct Output {
        std::uint16_t command_word = 0;
        std::uint16_t speed_reference = 0;
        std::uint16_t fault_flags = 0;
        bool watchdog_ok = true;
        bool stop_requested = false;
        bool safe_state = true;
        std::uint64_t scan_count = 0;
    };

    explicit ScanEngine(Config config)
        : config_(config), governor_(config.watchdog_ns) {
        if (config_.maximum_speed_word == 0) {
            throw std::invalid_argument(
                "scan engine requires a positive speed limit");
        }
    }

    Output tick(const Input& input) {
        const bool command_changed =
            governor_.observe(TransportGovernor::Observation{
                input.now_ns, input.command_word, input.speed_reference,
                input.heartbeat});

        std::uint16_t faults = 0;
        if (!input.inputs_valid) {
            faults |= communication::process_image::kFaultInput;
        }
        if (!input.persistence_ok) {
            faults |= communication::process_image::kFaultPersistence;
        }
        if (input.protection_trip) {
            faults |= communication::process_image::kFaultProtection;
        }
        const std::uint16_t magnitude =
            static_cast<std::uint16_t>(input.speed_reference & 0x7FFFu);
        if (magnitude > config_.maximum_speed_word) {
            faults |= communication::process_image::kFaultInput;
        }

        const TransportGovernor::Decision decision =
            governor_.evaluate(input.axis_active, input.now_ns);
        if (!decision.watchdog_ok) {
            faults |= communication::process_image::kFaultWatchdog;
        }

        // Any gating condition latches the safe state. The latch is released
        // only by a new command word once every condition has cleared, so the
        // axis cannot resume from a stale enable/start order.
        if (faults != 0) safety_latched_ = true;
        if (command_changed && faults == 0) safety_latched_ = false;

        Output output;
        output.fault_flags = faults;
        output.watchdog_ok = decision.watchdog_ok;
        output.command_word = input.command_word;
        output.speed_reference = input.speed_reference;
        if (faults != 0 || safety_latched_ || decision.stop_requested) {
            output.command_word = 0;
            output.speed_reference = 0;
            output.stop_requested = true;
            output.safe_state = true;
        } else {
            output.safe_state =
                (input.command_word &
                 (communication::process_image::kCommandEnable |
                  communication::process_image::kCommandStart)) == 0;
        }
        output.scan_count = ++scan_count_;
        return output;
    }

    [[nodiscard]] bool safety_latched() const noexcept {
        return safety_latched_;
    }
    [[nodiscard]] const Config& config() const noexcept { return config_; }
    [[nodiscard]] std::uint64_t scan_count() const noexcept {
        return scan_count_;
    }

private:
    Config config_;
    TransportGovernor governor_;
    bool safety_latched_ = false;
    std::uint64_t scan_count_ = 0;
};

}  // namespace controlcore::firmware
