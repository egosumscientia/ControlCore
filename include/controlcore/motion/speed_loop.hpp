#pragma once

#include "controlcore/drivers/common/transport.hpp"
#include "controlcore/motion/envelope.hpp"
#include "controlcore/motion/filter.hpp"
#include "controlcore/motion/pi.hpp"
#include "controlcore/motion/reference.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace controlcore::motion {

struct SpeedLoopConfig {
    PiConfig pi;
    double filter_cutoff_hz = 20.0;
    double control_period_s = 0.001;
    ReferenceConfig reference;
    EnvelopeParameters envelope;

    void validate() const {
        pi.validate();
        reference.validate();
        envelope.validate();
        if (!(control_period_s > 0.0) || !(filter_cutoff_hz > 0.0)) {
            throw std::invalid_argument("invalid speed loop configuration");
        }
    }
};

struct SpeedLoopOutput {
    drivers::DriverError status = drivers::DriverError::None;
    double measured_rpm = 0.0;
    double filtered_rpm = 0.0;
    double reference_rpm = 0.0;
    double error_rad_s = 0.0;
    double signed_duty = 0.0;
    std::uint16_t pwm_permille = 500;
    bool saturated = false;
    bool envelope_limited = false;
    bool open_loop = false;
};

// Speed regulation: 2nd-order Butterworth measurement filter, ramped reference,
// PI with back-calculation and electromechanical duty envelope. The signed
// duty (+/-1) maps to the B8 unipolar modulation input as 500*(1+d) per mille.
class SpeedLoop {
public:
    SpeedLoop(SpeedLoopConfig config, double initial_measured_rpm = 0.0)
        : config_(config),
          filter_(config.filter_cutoff_hz, config.control_period_s),
          pi_(config.pi),
          ramp_(config.reference, config.envelope, initial_measured_rpm),
          envelope_(config.envelope) {
        config_.validate();
        filter_.reset(initial_measured_rpm / kRadToRpm);
    }

    drivers::DriverError set_target_rpm(double rpm) {
        return ramp_.set_target_rpm(rpm);
    }

    drivers::DriverError set_acceleration_rpm_s(double rpm_s) {
        return ramp_.set_acceleration_rpm_s(rpm_s);
    }

    drivers::DriverError set_deceleration_rpm_s(double rpm_s) {
        return ramp_.set_deceleration_rpm_s(rpm_s);
    }

    // B17 configuration application. The caller has already enforced the
    // criticality/state matrix. Filter and PI state are reset because their
    // coefficients change; the reference is retained and re-limited.
    bool apply_config(SpeedLoopConfig config) {
        try {
            config.validate();
        } catch (const std::invalid_argument&) {
            return false;
        }
        if (!(config.filter_cutoff_hz < 0.5 / config.control_period_s)) {
            return false;
        }
        const double reference = ramp_.reference_rpm();
        double target = ramp_.target_rpm();
        if (std::abs(target) > config.reference.maximum_speed_rpm) {
            target = 0.0;
        }
        config_ = config;
        filter_ = Butterworth2(config.filter_cutoff_hz, config.control_period_s);
        filter_.reset(reference / kRadToRpm);
        pi_ = PiController(config.pi);
        ramp_ = ReferenceRamp(config.reference, config.envelope, reference);
        (void)ramp_.set_target_rpm(target);
        envelope_ = MotionEnvelope(config.envelope);
        return true;
    }

    SpeedLoopOutput update(double measured_rpm, bool measurement_valid,
                           double dt_s) {
        SpeedLoopOutput output;
        output.measured_rpm = measured_rpm;
        if (!measurement_valid || !std::isfinite(measured_rpm) ||
            !(dt_s > 0.0)) {
            output.status = drivers::DriverError::NotReady;
            output.signed_duty = 0.0;
            output.pwm_permille = 500;
            return output;
        }

        const double measured_rad_s = measured_rpm / kRadToRpm;
        const double filtered_rad_s = filter_.update(measured_rad_s);
        ramp_.update(dt_s, filtered_rad_s);
        const double reference_rad_s = ramp_.reference_rpm() / kRadToRpm;
        const double error = reference_rad_s - filtered_rad_s;
        const PiOutput pi_output = pi_.update(error, dt_s);
        double signed_duty = pi_output.value;
        const bool envelope_limited =
            envelope_.limit_duty(signed_duty, filtered_rad_s);
        // The envelope is an actuator limit applied after the PI. Correct the
        // integrator against the duty that is actually authorized; otherwise
        // the PI would accumulate the difference while the envelope is active.
        if (signed_duty != pi_output.value) {
            pi_.apply_external_limit(signed_duty, pi_output.value, dt_s);
        }

        output.status = drivers::DriverError::None;
        output.filtered_rpm = filtered_rad_s * kRadToRpm;
        output.reference_rpm = ramp_.reference_rpm();
        output.error_rad_s = error;
        output.signed_duty = signed_duty;
        output.pwm_permille = static_cast<std::uint16_t>(std::lround(
            std::clamp((signed_duty + 1.0) * 500.0, 0.0, 1000.0)));
        output.saturated = pi_output.saturated;
        output.envelope_limited = envelope_limited ||
                                  ramp_.envelope_limited();
        return output;
    }

    void reset_filter(double measured_rpm) {
        filter_.reset(measured_rpm / kRadToRpm);
    }

    void force_reference(double rpm = 0.0) {
        ramp_.force_reference(rpm);
        pi_.reset(0.0);
    }

    // B15/actuation hook. The caller reports the duty that was finally
    // authorized after supervision; the integrator is corrected with the same
    // tracking time used by the PI, without applying a second saturation path.
    void apply_external_duty_limit(double applied_duty, double requested_duty,
                                   double dt_s) {
        if (applied_duty != requested_duty) {
            pi_.apply_external_limit(applied_duty, requested_duty, dt_s);
        }
    }

    [[nodiscard]] const SpeedLoopConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] double reference_rpm() const noexcept {
        return ramp_.reference_rpm();
    }
    [[nodiscard]] double target_rpm() const noexcept {
        return ramp_.target_rpm();
    }
    [[nodiscard]] const ReferenceRamp& ramp() const noexcept { return ramp_; }
    [[nodiscard]] const PiController& pi() const noexcept { return pi_; }

private:
    SpeedLoopConfig config_;
    Butterworth2 filter_;
    PiController pi_;
    ReferenceRamp ramp_;
    MotionEnvelope envelope_;
};

}  // namespace controlcore::motion
