#pragma once

#include "controlcore/drivers/common/transport.hpp"
#include "controlcore/motion/envelope.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::motion {

struct ReferenceConfig {
    double maximum_speed_rpm = 3000.0;
    double minimum_rate_rpm_s = 100.0;
    double maximum_rate_rpm_s = 6000.0;
    double default_rate_rpm_s = 1000.0;

    void validate() const {
        if (!(maximum_speed_rpm > 0.0) ||
            !(minimum_rate_rpm_s > 0.0) ||
            !(maximum_rate_rpm_s >= minimum_rate_rpm_s) ||
            !(default_rate_rpm_s >= minimum_rate_rpm_s &&
              default_rate_rpm_s <= maximum_rate_rpm_s)) {
            throw std::invalid_argument("invalid reference configuration");
        }
    }
};

// Rate limiter for bidirectional speed references. An inversion is always
// routed through zero: the ramp decelerates with the deceleration rate, stops
// at zero and then accelerates in the opposite direction. The ramp rate is
// additionally capped by the electromechanical envelope at the measured speed.
class ReferenceRamp {
public:
    ReferenceRamp(ReferenceConfig config, EnvelopeParameters envelope,
                  double initial_rpm = 0.0)
        : config_(config),
          envelope_(envelope),
          acceleration_rpm_s_(config.default_rate_rpm_s),
          deceleration_rpm_s_(config.default_rate_rpm_s) {
        config_.validate();
        reference_rpm_ = std::clamp(initial_rpm, -config_.maximum_speed_rpm,
                                    config_.maximum_speed_rpm);
    }

    drivers::DriverError set_target_rpm(double target_rpm) {
        if (!std::isfinite(target_rpm)) {
            return drivers::DriverError::InvalidArgument;
        }
        if (std::abs(target_rpm) > config_.maximum_speed_rpm) {
            return drivers::DriverError::OutOfRange;
        }
        target_rpm_ = target_rpm;
        return drivers::DriverError::None;
    }

    drivers::DriverError set_acceleration_rpm_s(double rate) {
        if (!std::isfinite(rate) || rate < config_.minimum_rate_rpm_s ||
            rate > config_.maximum_rate_rpm_s) {
            return drivers::DriverError::OutOfRange;
        }
        acceleration_rpm_s_ = rate;
        return drivers::DriverError::None;
    }

    drivers::DriverError set_deceleration_rpm_s(double rate) {
        if (!std::isfinite(rate) || rate < config_.minimum_rate_rpm_s ||
            rate > config_.maximum_rate_rpm_s) {
            return drivers::DriverError::OutOfRange;
        }
        deceleration_rpm_s_ = rate;
        return drivers::DriverError::None;
    }

    void update(double dt_s, double measured_speed_rad_s) {
        if (!(dt_s > 0.0) || !std::isfinite(measured_speed_rad_s)) {
            return;
        }
        envelope_limited_ = false;
        if (reference_rpm_ == target_rpm_) return;

        const double direction = target_rpm_ > reference_rpm_ ? 1.0 : -1.0;
        const bool toward_zero =
            (reference_rpm_ > 0.0 && direction < 0.0) ||
            (reference_rpm_ < 0.0 && direction > 0.0);
        double rate = toward_zero ? deceleration_rpm_s_
                                  : acceleration_rpm_s_;
        const double measured_rpm =
            std::abs(measured_speed_rad_s) * kRadToRpm;
        const double envelope_rate =
            toward_zero
                ? envelope_.maximum_deceleration_rpm_s(measured_rpm)
                : envelope_.maximum_acceleration_rpm_s(measured_rpm);
        if (envelope_rate < rate) {
            rate = envelope_rate;
            envelope_limited_ = true;
        }

        const double next = reference_rpm_ + direction * rate * dt_s;
        if (toward_zero && ((direction > 0.0 && next > 0.0) ||
                            (direction < 0.0 && next < 0.0))) {
            reference_rpm_ = 0.0;
        } else if (direction > 0.0) {
            reference_rpm_ = std::min(target_rpm_, next);
        } else {
            reference_rpm_ = std::max(target_rpm_, next);
        }
    }

    // Immediate hold used by the B15 protection integration when power is
    // removed. It clears both the reference and the target so a stale ramp
    // cannot restart motion when valid feedback returns.
    void force_reference(double rpm = 0.0) {
        reference_rpm_ = std::clamp(rpm, -config_.maximum_speed_rpm,
                                    config_.maximum_speed_rpm);
        target_rpm_ = reference_rpm_;
        envelope_limited_ = false;
    }

    [[nodiscard]] double reference_rpm() const noexcept {
        return reference_rpm_;
    }
    [[nodiscard]] double target_rpm() const noexcept { return target_rpm_; }
    [[nodiscard]] double acceleration_rpm_s() const noexcept {
        return acceleration_rpm_s_;
    }
    [[nodiscard]] double deceleration_rpm_s() const noexcept {
        return deceleration_rpm_s_;
    }
    [[nodiscard]] bool envelope_limited() const noexcept {
        return envelope_limited_;
    }
    [[nodiscard]] const ReferenceConfig& config() const noexcept {
        return config_;
    }

private:
    ReferenceConfig config_;
    MotionEnvelope envelope_;
    double reference_rpm_ = 0.0;
    double target_rpm_ = 0.0;
    double acceleration_rpm_s_ = 1000.0;
    double deceleration_rpm_s_ = 1000.0;
    bool envelope_limited_ = false;
};

}  // namespace controlcore::motion
