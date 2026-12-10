#pragma once

#include "controlcore/core/kernel.hpp"
#include "controlcore/hal/hardware.hpp"
#include "controlcore/motion/braking.hpp"
#include "controlcore/motion/measurement.hpp"
#include "controlcore/motion/speed_loop.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::integration {

// Binds the speed loop to the HAL and the B13 1 ms kernel task. It writes the
// modulated duty but does not enable power: B16 owns enable/state and B15 owns
// protection. An invalid measurement produces neutral modulation and a status
// error; it never invents a speed value.
class MotionTask {
public:
    MotionTask(hal::EncoderInput& encoder, hal::Actuation& actuation,
               motion::SpeedLoopConfig loop_config,
               motion::MtConfig measurement_config,
               hal::TimeNs period_ns = 1'000'000,
               double open_loop_duty = 0.15)
        : encoder_(encoder),
          actuation_(actuation),
          loop_(std::move(loop_config)),
          estimator_(std::move(measurement_config)),
          braking_(loop_.config().envelope),
          period_ns_(period_ns),
          open_loop_duty_(open_loop_duty) {
        if (period_ns_ <= 0 || !(open_loop_duty_ > 0.0) ||
            open_loop_duty_ > 1.0) {
            throw std::invalid_argument("invalid motion task configuration");
        }
    }

    drivers::DriverError set_target_rpm(double rpm) {
        return loop_.set_target_rpm(rpm);
    }

    drivers::DriverError set_acceleration_rpm_s(double rpm_s) {
        return loop_.set_acceleration_rpm_s(rpm_s);
    }

    drivers::DriverError set_deceleration_rpm_s(double rpm_s) {
        return loop_.set_deceleration_rpm_s(rpm_s);
    }

    bool apply_loop_config(motion::SpeedLoopConfig config) {
        return loop_.apply_config(std::move(config));
    }

    [[nodiscard]] const motion::SpeedLoopConfig& loop_config() const noexcept {
        return loop_.config();
    }

    void set_absorber_available(bool available) noexcept {
        options_.absorber_available = available;
    }
    void set_dynamic_available(bool available) noexcept {
        options_.dynamic_available = available;
    }
    void set_regenerative_requested(bool requested) noexcept {
        options_.regenerative_requested = requested;
    }

    void reset_measurement(double seeded_rpm = 0.0,
                           bool seeded_valid = false) {
        estimator_.reset(seeded_rpm, seeded_valid);
        loop_.reset_filter(seeded_rpm);
    }

    // B15 integration hook: immediate reference hold used when power must be
    // removed. It never enables power nor substitutes a measurement.
    void force_reference(double rpm = 0.0) { loop_.force_reference(rpm); }

    // B15 integration hook: the supervisor may clamp the duty after the loop
    // has produced it. Correct the integrator with the duty actually written.
    void apply_external_duty_limit(double applied_duty, double requested_duty,
                                   double dt_s) {
        loop_.apply_external_duty_limit(applied_duty, requested_duty, dt_s);
    }

    drivers::DriverError update(hal::TimeNs now_ns) {
        if (!started_) {
            started_ = true;
            last_update_ns_ = now_ns;
            read_measurement(now_ns);
            write_neutral();
            return drivers::DriverError::NotReady;
        }
        const double dt_s =
            static_cast<double>(now_ns - last_update_ns_) * 1.0e-9;
        last_update_ns_ = now_ns;
        if (!(dt_s > 0.0)) {
            write_neutral();
            return drivers::DriverError::InvalidArgument;
        }

        const drivers::DriverError encoder_error = read_measurement(now_ns);
        if (encoder_error != drivers::DriverError::None) {
            // A failed encoder read must not leave the previous speed looking
            // valid: B15 and the UI distinguish invalid/stale measurements.
            measurement_.valid = false;
            measurement_.status = motion::MeasurementStatus::Invalid;
            write_neutral();
            return encoder_error;
        }
        const drivers::DriverError measurement_error =
            measurement_status_error();
        if (measurement_error == drivers::DriverError::NotReady) {
            return open_loop_transition();
        }
        if (measurement_error != drivers::DriverError::None) {
            measurement_.valid = false;
            if (measurement_.status == motion::MeasurementStatus::NoEdges ||
                measurement_.status ==
                    motion::MeasurementStatus::BelowResolution) {
                measurement_.status = motion::MeasurementStatus::Stale;
            }
            write_neutral();
            return measurement_error;
        }

        output_ = loop_.update(measurement_.speed_rpm, true, dt_s);
        if (output_.status != drivers::DriverError::None) {
            write_neutral();
            return output_.status;
        }
        const drivers::DriverError write_error =
            actuation_.pwm().set_duty_permille(output_.pwm_permille);
        if (write_error != drivers::DriverError::None) {
            return write_error;
        }
        braking_decision_ = braking_.decide(measurement_.speed_rpm,
                                            output_.signed_duty, options_);
        return drivers::DriverError::None;
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "motion_control", period_ns_, 0, priority,
            [this](hal::TimeNs now_ns) { (void)update(now_ns); });
    }

    [[nodiscard]] const motion::SpeedLoopOutput& output() const noexcept {
        return output_;
    }
    [[nodiscard]] const motion::SpeedMeasurement& measurement() const noexcept {
        return measurement_;
    }
    [[nodiscard]] const motion::BrakingDecision& braking() const noexcept {
        return braking_decision_;
    }
    void set_open_loop_duty(double duty) {
        if (!(duty > 0.0) || duty > 1.0) {
            throw std::invalid_argument("invalid open-loop duty");
        }
        open_loop_duty_ = duty;
    }

    [[nodiscard]] hal::TimeNs period_ns() const noexcept { return period_ns_; }
    [[nodiscard]] const motion::SpeedLoop& loop() const noexcept {
        return loop_;
    }

private:
    drivers::DriverError read_measurement(hal::TimeNs now_ns) {
        hal::EncoderSample sample;
        const drivers::DriverError error = encoder_.read(sample);
        if (error != drivers::DriverError::None) return error;
        measurement_ = estimator_.update(now_ns, sample.count);
        return drivers::DriverError::None;
    }

    [[nodiscard]] drivers::DriverError measurement_status_error() const {
        switch (measurement_.status) {
            case motion::MeasurementStatus::Ok:
                return measurement_.valid ? drivers::DriverError::None
                                          : drivers::DriverError::IntegrityError;
            case motion::MeasurementStatus::NoEdges:
            case motion::MeasurementStatus::BelowResolution:
                return drivers::DriverError::NotReady;
            case motion::MeasurementStatus::Stale:
                return drivers::DriverError::Timeout;
            case motion::MeasurementStatus::Invalid:
                return drivers::DriverError::IntegrityError;
        }
        return drivers::DriverError::Internal;
    }

    drivers::DriverError open_loop_transition() {
        const double target = loop_.target_rpm();
        if (target == 0.0) {
            write_neutral();
            return drivers::DriverError::NotReady;
        }
        const double duty = target > 0.0 ? open_loop_duty_ : -open_loop_duty_;
        output_.status = drivers::DriverError::None;
        output_.signed_duty = duty;
        output_.pwm_permille = static_cast<std::uint16_t>(std::lround(
            std::clamp((duty + 1.0) * 500.0, 0.0, 1000.0)));
        output_.reference_rpm = loop_.reference_rpm();
        output_.open_loop = true;
        output_.saturated = false;
        output_.envelope_limited = true;
        return actuation_.pwm().set_duty_permille(output_.pwm_permille);
    }

    void write_neutral() {
        (void)actuation_.pwm().set_duty_permille(500);
    }

    hal::EncoderInput& encoder_;
    hal::Actuation& actuation_;
    motion::SpeedLoop loop_;
    motion::MtSpeedEstimator estimator_;
    motion::BrakingPolicy braking_;
    motion::BrakingOptions options_;
    motion::SpeedMeasurement measurement_;
    motion::BrakingDecision braking_decision_;
    motion::SpeedLoopOutput output_;
    hal::TimeNs period_ns_;
    double open_loop_duty_ = 0.15;
    hal::TimeNs last_update_ns_ = 0;
    bool started_ = false;
};

}  // namespace controlcore::integration
