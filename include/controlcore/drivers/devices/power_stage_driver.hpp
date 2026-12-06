#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::drivers {

// Reference profile for a single-ended gate-driver stage. These are virtual
// parameters, not manufacturer data; component selection belongs to B22.
struct PowerStageProfile {
    std::uint16_t maximum_duty_permille = 1000;
    bool fault_active_low = true;

    void validate() const {
        if (maximum_duty_permille == 0 ||
            maximum_duty_permille > 1000) {
            throw std::invalid_argument(
                "power stage maximum duty must be 1..1000 per mille");
        }
    }
};

// Drives a PWM input plus gate-enable and fault lines. A detected fault forces
// the outputs to the safe state (PWM disabled, duty zero, enable low) and
// latches until clear_fault() is called with the fault line inactive. This is
// driver-local behavior, not a B15 protection function.
class PowerStageDriver {
public:
    PowerStageDriver(PwmOutput& pwm, DigitalLine& enable_line,
                     DigitalLine& fault_line,
                     PowerStageProfile profile = {})
        : pwm_(pwm),
          enable_line_(enable_line),
          fault_line_(fault_line),
          profile_(std::move(profile)) {
        profile_.validate();
    }

    DriverError enable() {
        const DriverError status = update();
        if (status != DriverError::None) return status;
        if (fault_latched_) return DriverError::ProtectionActive;

        DriverError error = pwm_.set_duty_permille(duty_);
        if (error != DriverError::None) return fail_safe(error);
        error = enable_line_.write(true);
        if (error != DriverError::None) return fail_safe(error);
        error = pwm_.set_enabled(true);
        if (error != DriverError::None) return fail_safe(error);
        enabled_ = true;
        return DriverError::None;
    }

    DriverError disable() {
        duty_ = 0;
        const DriverError pwm_status = pwm_.set_duty_permille(0);
        const DriverError pwm_enable = pwm_.set_enabled(false);
        const DriverError line = enable_line_.write(false);
        enabled_ = false;
        if (pwm_status != DriverError::None) return pwm_status;
        if (pwm_enable != DriverError::None) return pwm_enable;
        return line;
    }

    DriverError set_duty(std::uint16_t duty_permille) {
        if (duty_permille > profile_.maximum_duty_permille) {
            return DriverError::OutOfRange;
        }
        if (fault_latched_) return DriverError::ProtectionActive;
        duty_ = duty_permille;
        const DriverError error = pwm_.set_duty_permille(duty_);
        if (error != DriverError::None) return fail_safe(error);
        if (pwm_.status() == DriverError::ProtectionActive) {
            latch_fault();
            return DriverError::ProtectionActive;
        }
        return DriverError::None;
    }

    // Samples the fault line and PWM status. Must be called periodically.
    DriverError update() {
        bool high = false;
        const DriverError line_error = fault_line_.read(high);
        if (line_error != DriverError::None) {
            latch_fault();
            return line_error;
        }
        const bool line_fault =
            profile_.fault_active_low ? !high : high;
        if (line_fault) {
            latch_fault();
            return DriverError::ProtectionActive;
        }
        if (pwm_.status() == DriverError::ProtectionActive) {
            latch_fault();
            return DriverError::ProtectionActive;
        }
        return DriverError::None;
    }

    // Explicit recovery. The stage remains disabled; energy is re-applied only
    // by a later enable() call.
    DriverError clear_fault() {
        bool high = false;
        const DriverError line_error = fault_line_.read(high);
        if (line_error != DriverError::None) return line_error;
        const bool line_fault =
            profile_.fault_active_low ? !high : high;
        if (line_fault ||
            pwm_.status() == DriverError::ProtectionActive) {
            return DriverError::ProtectionActive;
        }
        fault_latched_ = false;
        enabled_ = false;
        duty_ = 0;
        (void)pwm_.set_duty_permille(0);
        (void)pwm_.set_enabled(false);
        (void)enable_line_.write(false);
        return DriverError::None;
    }

    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    [[nodiscard]] bool fault_latched() const noexcept {
        return fault_latched_;
    }
    [[nodiscard]] std::uint16_t duty() const noexcept { return duty_; }

private:
    DriverError fail_safe(DriverError error) {
        latch_fault();
        return error;
    }

    void latch_fault() {
        fault_latched_ = true;
        enabled_ = false;
        duty_ = 0;
        (void)pwm_.set_duty_permille(0);
        (void)pwm_.set_enabled(false);
        (void)enable_line_.write(false);
    }

    PwmOutput& pwm_;
    DigitalLine& enable_line_;
    DigitalLine& fault_line_;
    PowerStageProfile profile_;
    std::uint16_t duty_ = 0;
    bool enabled_ = false;
    bool fault_latched_ = false;
};

}  // namespace controlcore::drivers
