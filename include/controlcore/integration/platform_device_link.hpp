#pragma once

#include "controlcore/firmware/scan_engine.hpp"
#include "controlcore/integration/device_backend.hpp"
#include "controlcore/integration/process_image_applier.hpp"

#include <cstdint>
#include <stdexcept>

namespace controlcore::integration {

// Software integration between the portable firmware scan and a device
// backend. The same link runs the virtual laboratory today and an HIL/real
// backend later; only the backend changes. Communications, acquisition,
// actuation, command handling, protections and safe response are exercised
// through one path, without duplicating the family or protection algorithms.
class PlatformDeviceLink {
public:
    struct Config {
        firmware::ScanEngine::Config scan;
        int scan_ms = 1;
    };

    PlatformDeviceLink(Config config, AxisDeviceBackend& device)
        : config_(config), device_(device), engine_(config.scan) {
        if (config_.scan_ms <= 0) {
            throw std::invalid_argument("invalid device link scan period");
        }
    }

    // The configuration boundary is owned by B17. The link only consumes its
    // verdict; an invalid configuration blocks every command.
    void set_configuration_ok(bool ok) noexcept {
        configuration_ok_ = ok;
        if (!ok) {
            if (device_.available()) device_.stop();
            safe_stop_sent_ = true;
        }
    }

    void write_command(std::uint16_t command, std::uint16_t speed_reference,
                       std::uint16_t heartbeat) noexcept {
        command_ = command;
        speed_reference_ = speed_reference;
        heartbeat_ = heartbeat;
    }

    void scan(std::int64_t now_ns) {
        const DeviceMeasurement measurement = device_.measure();
        const bool axis_active = measurement.state == state::State::Running ||
                                 measurement.state == state::State::Enabled;
        firmware::ScanEngine::Input input;
        input.now_ns = now_ns;
        input.command_word = command_;
        input.speed_reference = speed_reference_;
        input.heartbeat = heartbeat_;
        input.axis_active = axis_active;
        input.inputs_valid = measurement.available;
        input.persistence_ok = configuration_ok_;
        input.protection_trip = measurement.protection_trip ||
                                measurement.family_latched;
        last_ = engine_.tick(input);

        if (!measurement.available) {
            safe_stop_sent_ = true;
        }
        if (last_.stop_requested) {
            if (!safe_stop_sent_) {
                device_.stop();
                safe_stop_sent_ = true;
            }
        } else {
            safe_stop_sent_ = false;
            applier_.apply(last_.command_word, last_.speed_reference, device_);
        }
        if (device_.owns_time()) {
            // Advance the plant by the time actually elapsed between scans;
            // a fixed scan_ms makes the plant 10x slow/fast when the caller
            // cadence differs from the configured scan period.
            int advance_ms = config_.scan_ms;
            if (has_scan_time_ && now_ns > last_scan_ns_) {
                advance_ms = static_cast<int>((now_ns - last_scan_ns_) / 1'000'000);
            }
            device_.advance_ms(advance_ms);
            last_scan_ns_ = now_ns;
            has_scan_time_ = true;
        }
    }

    [[nodiscard]] const firmware::ScanEngine::Output& output() const noexcept {
        return last_;
    }
    [[nodiscard]] std::uint16_t fault_flags() const {
        return static_cast<std::uint16_t>(last_.fault_flags |
                                          device_.measure().fault_flags);
    }
    [[nodiscard]] DeviceMeasurement measurement() const {
        return device_.measure();
    }
    [[nodiscard]] std::uint64_t scan_count() const noexcept {
        return engine_.scan_count();
    }
    [[nodiscard]] bool safety_latched() const noexcept {
        return engine_.safety_latched();
    }
    [[nodiscard]] bool configuration_ok() const noexcept {
        return configuration_ok_;
    }
    [[nodiscard]] AxisDeviceBackend& device() noexcept { return device_; }
    [[nodiscard]] const AxisDeviceBackend& device() const noexcept {
        return device_;
    }

private:
    Config config_;
    AxisDeviceBackend& device_;
    firmware::ScanEngine engine_;
    ProcessImageApplier<AxisDeviceBackend> applier_;
    firmware::ScanEngine::Output last_;
    std::uint16_t command_ = 0;
    std::uint16_t speed_reference_ = 0;
    std::uint16_t heartbeat_ = 0;
    bool configuration_ok_ = false;
    bool safe_stop_sent_ = false;
    std::int64_t last_scan_ns_ = 0;
    bool has_scan_time_ = false;
};

}  // namespace controlcore::integration
