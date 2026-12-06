#pragma once

#include "controlcore/communication/process_image.hpp"
#include "controlcore/config/storage.hpp"
#include "controlcore/core/kernel.hpp"
#include "controlcore/firmware/hardware_profile.hpp"
#include "controlcore/firmware/services.hpp"
#include "controlcore/hal/hardware.hpp"

#include <cmath>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

namespace controlcore::firmware {

// Fixed-step clock for a cyclic firmware scan. The real-time source (ESP timer,
// PLC OB) triggers the cycle; this clock advances exactly one step so the
// deterministic executor keeps its contract. Overruns are observed by the
// platform trigger, not hidden here.
class StepClock final : public hal::Clock {
public:
    StepClock(hal::TimeNs start_ns, hal::TimeNs step_ns)
        : now_ns_(start_ns), step_ns_(step_ns) {
        if (step_ns_ <= 0) {
            throw std::invalid_argument("step clock requires a positive step");
        }
    }
    [[nodiscard]] hal::TimeNs now_ns() const override { return now_ns_; }
    void advance() { now_ns_ += step_ns_; }

private:
    hal::TimeNs now_ns_;
    hal::TimeNs step_ns_;
};

// One acquisition snapshot. Samples are never synthesized: an invalid channel
// keeps its invalid flag and the runtime enters the safe state.
struct ScanFrame {
    hal::TimeNs now_ns = 0;
    hal::AnalogSample bus_voltage;
    hal::AnalogSample phase_current;
    hal::AnalogSample motor_temperature;
    bool motor_temperature_present = false;
    hal::EncoderSample encoder;
    bool fault_line_active = false;
    bool link_ok = true;
    bool inputs_valid = false;
    std::uint16_t fault_flags = 0;
};

struct FirmwareStats {
    std::uint64_t scans = 0;
    std::uint64_t invalid_scans = 0;
    std::uint64_t safe_entries = 0;
    std::uint64_t watchdog_kicks = 0;
    std::uint64_t control_steps = 0;
    std::uint64_t actuation_errors = 0;
    hal::TimeNs last_scan_ns = 0;
};

// Portable firmware application over the B13 HAL contracts. It owns timing,
// acquisition, safe-state enforcement, watchdog kicking and the local
// configuration boundary; regulation, protection and the state machine remain
// in the portable core and are registered as control tasks. The ESP32-S3
// adapter and the host port only replace the HAL/service implementations.
class FirmwareRuntime {
public:
    struct Config {
        HardwareProfile profile;
        hal::TimeNs start_ns = 0;
    };

    using ControlStep =
        std::function<void(const ScanFrame&, hal::Actuation&)>;

    FirmwareRuntime(Config config, hal::HardwareContext hardware,
                    WatchdogTimer& watchdog, NonVolatileStorage& storage,
                    drivers::DigitalLine* brake = nullptr,
                    NetworkPort* network = nullptr)
        : config_(std::move(config)),
          hardware_(hardware),
          watchdog_(watchdog),
          storage_(storage),
          network_(network),
          brake_(brake),
          kernel_(hardware, config_.start_ns,
                  static_cast<hal::TimeNs>(config_.profile.scan_period_ns)),
          store_(storage) {
        config_.profile.validate();
        if (hardware_.clock == nullptr || hardware_.analog == nullptr ||
            hardware_.encoder == nullptr || hardware_.actuation == nullptr ||
            hardware_.communication == nullptr) {
            throw std::invalid_argument(
                "firmware runtime requires the complete HAL context");
        }
        if (config_.profile.kind == BoardKind::HybridPair &&
            network_ == nullptr) {
            throw std::invalid_argument(
                "hybrid firmware requires an Ethernet supervision port");
        }
    }

    void initialize() {
        if (initialized_) {
            throw std::logic_error("firmware runtime already initialized");
        }
        const config::LoadResult loaded = store_.load();
        configuration_valid_ = loaded.valid;
        if (loaded.valid) stored_configuration_ = loaded.configuration;
        persistence_ok_ = true;
        kernel_.initialize();
        initialized_ = true;
        enforce_safe_state();
    }

    // Adds a core task. Priority 0 is reserved for the runtime's own ordering
    // guarantee, so control tasks must start at 1.
    void add_control_task(std::string name, hal::TimeNs period_ns,
                          hal::TimeNs offset_ns, int priority,
                          ControlStep step) {
        if (priority < 1) {
            throw std::invalid_argument(
                "control task priority must be at least 1");
        }
        if (!step) {
            throw std::invalid_argument("control step must not be empty");
        }
        kernel_.add_task(std::move(name), period_ns, offset_ns, priority,
                         [this, step = std::move(step)](hal::TimeNs) {
                             if (hardware_.actuation == nullptr) return;
                             step(frame_, *hardware_.actuation);
                             ++stats_.control_steps;
                         });
    }

    // One platform scan. Acquisition precedes the core tasks; safe-state
    // enforcement and the watchdog kick follow them only when the whole cycle
    // is valid.
    void scan() {
        if (!initialized_) {
            throw std::logic_error("firmware runtime is not initialized");
        }
        acquire();
        try {
            kernel_.step();
        } catch (...) {
            ++stats_.invalid_scans;
            enforce_safe_state();
            throw;
        }
        finalize();
    }

    [[nodiscard]] const ScanFrame& frame() const noexcept { return frame_; }
    [[nodiscard]] const FirmwareStats& stats() const noexcept { return stats_; }
    [[nodiscard]] const HardwareProfile& profile() const noexcept {
        return config_.profile;
    }
    [[nodiscard]] bool configuration_valid() const noexcept {
        return configuration_valid_;
    }
    [[nodiscard]] bool persistence_ok() const noexcept {
        return persistence_ok_;
    }
    [[nodiscard]] bool watchdog_expired_latched() const noexcept {
        return watchdog_expired_latched_;
    }
    [[nodiscard]] const config::Configuration& configuration() const {
        if (!configuration_valid_) {
            throw std::logic_error("no valid firmware configuration");
        }
        return stored_configuration_;
    }
    [[nodiscard]] core::Kernel& kernel() noexcept { return kernel_; }

    config::DualSlotStore::CommitResult store_configuration(
        const config::Configuration& configuration) {
        const auto result = store_.commit(configuration);
        persistence_ok_ = result.success;
        if (result.success) {
            stored_configuration_ = configuration;
            configuration_valid_ = true;
        }
        return result;
    }

    // A control task that receives a driver error must report it. The latch
    // forces the safe state until the controller is restarted; no attempt is
    // made to mask a failed actuation.
    void report_actuation_error() noexcept {
        ++stats_.actuation_errors;
        actuation_fault_latched_ = true;
        safe_state_latched_ = true;
    }

    // Called by the B16 state machine after it accepts a new, explicit order.
    // It never clears a hardware watchdog or actuation fault; those require a
    // restart, and it refuses while any acquisition/persistence fault remains.
    bool acknowledge_safe_state() {
        if (frame_.fault_flags != 0 || watchdog_expired_latched_ ||
            actuation_fault_latched_) {
            return false;
        }
        safe_state_latched_ = false;
        return true;
    }

    void set_brake_released(bool released) {
        brake_requested_ = released;
        if (brake_ == nullptr) return;
        const bool level = config_.profile.brake_release.active_high
                               ? released
                               : !released;
        if (brake_->write(level) != DriverError::None) {
            ++stats_.actuation_errors;
            brake_requested_ = false;
        }
    }

private:
    void acquire() {
        frame_ = ScanFrame{};
        frame_.now_ns = hardware_.clock->now_ns();
        stats_.last_scan_ns = frame_.now_ns;
        ++stats_.scans;

        if (watchdog_.expired()) {
            watchdog_expired_latched_ = true;
        }

        read_analog(config_.profile.bus_voltage, frame_.bus_voltage);
        read_analog(config_.profile.phase_current, frame_.phase_current);
        frame_.motor_temperature_present =
            config_.profile.motor_temperature.assigned();
        if (frame_.motor_temperature_present) {
            read_analog(config_.profile.motor_temperature,
                        frame_.motor_temperature);
        }

        const DriverError encoder_error =
            hardware_.encoder->read(frame_.encoder);
        if (encoder_error != DriverError::None) frame_.encoder.valid = false;

        bool fault_high = false;
        const DriverError fault_error =
            hardware_.actuation->fault_line().read(fault_high);
        frame_.fault_line_active =
            fault_error != DriverError::None ||
            (fault_high == config_.profile.fault_input.active_high);

        if (config_.profile.kind == BoardKind::HybridPair &&
            network_ != nullptr) {
            frame_.link_ok = network_->link_up() && network_->peer_alive();
        }

        std::uint16_t faults = 0;
        if (!frame_.bus_voltage.valid || !frame_.phase_current.valid ||
            (frame_.motor_temperature_present &&
             !frame_.motor_temperature.valid) ||
            !frame_.encoder.valid || frame_.fault_line_active) {
            faults |= communication::process_image::kFaultInput;
        }
        if (!frame_.link_ok) {
            faults |= communication::process_image::kFaultLink;
        }
        if (!persistence_ok_ || !configuration_valid_) {
            faults |= communication::process_image::kFaultPersistence;
        }
        if (watchdog_expired_latched_) {
            faults |= communication::process_image::kFaultWatchdog;
        }
        if (actuation_fault_latched_) {
            faults |= communication::process_image::kFaultInput;
        }
        frame_.fault_flags = faults;
        frame_.inputs_valid = faults == 0;
        if (faults != 0) safe_state_latched_ = true;
    }

    void read_analog(const AnalogAssignment& assignment,
                     hal::AnalogSample& sample) {
        sample = hal::AnalogSample{};
        if (!assignment.assigned()) {
            sample.valid = false;
            return;
        }
        if (hardware_.analog->start_conversion(assignment.channel) !=
            DriverError::None) {
            sample.valid = false;
            return;
        }
        if (hardware_.analog->read(assignment.channel, sample) !=
            DriverError::None) {
            sample.valid = false;
            return;
        }
        if (!sample.valid || sample.out_of_range || sample.saturated) {
            sample.valid = false;
            return;
        }
        sample.voltage = sample.voltage * assignment.gain + assignment.offset;
        if (sample.voltage < assignment.minimum_voltage ||
            sample.voltage > assignment.maximum_voltage) {
            sample.valid = false;
        }
    }

    void finalize() {
        if (!frame_.inputs_valid) ++stats_.invalid_scans;
        if (!frame_.inputs_valid || safe_state_latched_) {
            enforce_safe_state();
            return;
        }
        if (watchdog_.expired()) {
            watchdog_expired_latched_ = true;
            safe_state_latched_ = true;
            enforce_safe_state();
            return;
        }
        if (brake_ != nullptr) {
            const bool level = config_.profile.brake_release.active_high
                                   ? brake_requested_
                                   : !brake_requested_;
            if (brake_->write(level) != DriverError::None) {
                ++stats_.actuation_errors;
                enforce_safe_state();
                return;
            }
        }
        watchdog_.kick();
        ++stats_.watchdog_kicks;
    }

    void enforce_safe_state() {
        if (hardware_.actuation == nullptr) return;
        if (hardware_.actuation->pwm().set_duty_permille(0) !=
            DriverError::None) {
            ++stats_.actuation_errors;
        }
        if (hardware_.actuation->pwm().set_enabled(false) !=
            DriverError::None) {
            ++stats_.actuation_errors;
        }
        if (hardware_.actuation->enable_line().write(false) !=
            DriverError::None) {
            ++stats_.actuation_errors;
        }
        if (drivers::DigitalLine* direction =
                hardware_.actuation->direction_line();
            direction != nullptr) {
            if (direction->write(false) != DriverError::None) {
                ++stats_.actuation_errors;
            }
        }
        if (brake_ != nullptr) {
            const bool level = config_.profile.brake_release.active_high
                                   ? false
                                   : true;
            if (brake_->write(level) != DriverError::None) {
                ++stats_.actuation_errors;
            }
        }
        brake_requested_ = false;
        ++stats_.safe_entries;
    }

    Config config_;
    hal::HardwareContext hardware_;
    WatchdogTimer& watchdog_;
    NonVolatileStorage& storage_;
    NetworkPort* network_ = nullptr;
    drivers::DigitalLine* brake_ = nullptr;
    core::Kernel kernel_;
    config::DualSlotStore store_;
    config::Configuration stored_configuration_;
    ScanFrame frame_;
    FirmwareStats stats_;
    bool initialized_ = false;
    bool configuration_valid_ = false;
    bool persistence_ok_ = false;
    bool watchdog_expired_latched_ = false;
    bool actuation_fault_latched_ = false;
    bool safe_state_latched_ = false;
    bool brake_requested_ = false;
};

}  // namespace controlcore::firmware
