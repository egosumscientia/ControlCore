#pragma once

#include "controlcore/control/controller.hpp"
#include "controlcore/firmware/runtime.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::firmware {

// Measurement conversion for the physical axis. The values are nameplate and
// signal-conditioning parameters supplied by the board profile; they are not
// virtual plant data.
struct MeasurementProfile {
    double counts_per_revolution = 4096.0;
    double current_a_per_volt = 1.0;
    double motor_temperature_gain_c_per_v = 20.0;
    double motor_temperature_offset_c = -20.0;
    // Current channel conditioning. A bipolar channel preserves the sign;
    // a unipolar channel declares its allowed interval and rejects readings
    // outside it instead of clamping them to a fictitious value.
    bool current_bipolar = true;
    double current_offset_a = 0.0;
    double current_minimum_a = -1.0e9;
    double current_maximum_a = 1.0e9;
};

// Runs the portable B14 controller on the firmware scan frame and maps its
// family-independent DriveOutput onto the single-bridge HAL actuation. The
// physical multi-phase bridge is a B23 electrical-design output and is not
// assumed here; with a non-DC family the step reports Unsupported instead of
// fabricating a mapping.
class FirmwareControl {
public:
    FirmwareControl(control::ControllerConfig config,
                    MeasurementProfile measurements, double scan_period_s)
        : controller_(std::move(config)),
          measurements_(measurements),
          scan_period_s_(scan_period_s) {
        if (!(scan_period_s_ > 0.0) ||
            !(measurements_.counts_per_revolution > 0.0) ||
            !std::isfinite(measurements_.current_a_per_volt) ||
            !std::isfinite(measurements_.current_offset_a) ||
            !std::isfinite(measurements_.current_minimum_a) ||
            !std::isfinite(measurements_.current_maximum_a) ||
            !(measurements_.current_minimum_a <
              measurements_.current_maximum_a)) {
            throw std::invalid_argument("invalid firmware measurement profile");
        }
        if (controller_.config().family != control::MotorFamily::Dc) {
            throw std::invalid_argument(
                "the single-bridge firmware profile accepts DC drives only");
        }
    }

    void set_enabled(bool enabled) { controller_.set_enabled(enabled); }
    void set_speed_reference_rpm(double rpm) {
        controller_.set_speed_reference_rpm(rpm);
    }
    void set_position_reference_rad(double position_rad) {
        controller_.set_position_reference_rad(position_rad);
    }
    void set_torque_reference_nm(double torque_nm) {
        controller_.set_torque_reference_nm(torque_nm);
    }

    // Acquisition/state update. Calling it twice with the same timestamp is
    // idempotent and does not double-integrate the encoder delta.
    control::FamilyFeedback update_feedback(const ScanFrame& frame) {
        if (has_frame_ && frame.now_ns == last_frame_ns_) {
            return last_feedback_;
        }
        control::FamilyFeedback result;
        result.bus_voltage_v = frame.bus_voltage.voltage;
        result.bus_valid = frame.bus_voltage.valid;
        result.motor_temperature_valid = frame.motor_temperature_present &&
                                         frame.motor_temperature.valid;
        if (result.motor_temperature_valid) {
            result.motor_temperature_c =
                frame.motor_temperature.voltage *
                    measurements_.motor_temperature_gain_c_per_v +
                measurements_.motor_temperature_offset_c;
        }

        if (frame.phase_current.valid) {
            const double current =
                frame.phase_current.voltage * measurements_.current_a_per_volt +
                measurements_.current_offset_a;
            const bool polarity_ok =
                measurements_.current_bipolar || current >= 0.0;
            const bool range_ok =
                current >= measurements_.current_minimum_a &&
                current <= measurements_.current_maximum_a;
            if (std::isfinite(current) && polarity_ok && range_ok) {
                result.phase_current_a[0] = current;
                result.phase_count = 1;
            }
        }

        if (frame.encoder.valid) {
            total_counts_ += frame.encoder.delta;
            const double revolutions =
                static_cast<double>(total_counts_) /
                measurements_.counts_per_revolution;
            result.mechanical_angle_rad = revolutions * 2.0 * motors::kPi;
            result.mechanical_angle_valid = true;
            result.electrical_angle_rad =
                result.mechanical_angle_rad *
                static_cast<double>(controller_.config().pole_pairs);
            result.electrical_angle_valid = true;
            // Divide by the time since the last accepted encoder sample, not
            // by a nominal scan period; after a rejected sample the interval
            // can span more than one scan. Leave the timestamp untouched on
            // rejection so a recovering absolute counter is not compressed.
            double elapsed_s = scan_period_s_;
            if (has_encoder_time_ && frame.now_ns > last_encoder_ns_) {
                elapsed_s = static_cast<double>(frame.now_ns - last_encoder_ns_) *
                            1.0e-9;
            }
            if (elapsed_s > 0.0) {
                const double revolutions_per_second =
                    static_cast<double>(frame.encoder.delta) /
                    measurements_.counts_per_revolution / elapsed_s;
                result.speed_rpm = revolutions_per_second * 60.0;
                result.speed_valid = true;
            }
            last_encoder_ns_ = frame.now_ns;
            has_encoder_time_ = true;
        }
        last_feedback_ = result;
        last_frame_ns_ = frame.now_ns;
        has_frame_ = true;
        return result;
    }

    [[nodiscard]] const control::FamilyFeedback& feedback() const noexcept {
        return last_feedback_;
    }

    drivers::DriverError step(const ScanFrame& frame,
                              hal::Actuation& actuation) {
        if (controller_.config().family != control::MotorFamily::Dc) {
            return drivers::DriverError::Unsupported;
        }
        const control::DriveOutput output =
            controller_.update(update_feedback(frame), scan_period_s_);

        drivers::DigitalLine* direction = actuation.direction_line();
        // Saturation is an operational limit of the regulator, not a fault:
        // the bridge must stay enabled and apply the limited duty. Power is
        // removed only when the controller is disabled/invalid, the scan has
        // an invalid input, or the commanded duty is not a finite number.
        const bool numerically_valid = std::isfinite(output.duty);
        const bool enabled = output.enabled && output.valid &&
                             frame.inputs_valid && numerically_valid;
        double duty = enabled ? std::clamp(output.duty, -1.0, 1.0) : 0.0;
        const bool forward = duty >= 0.0;
        const auto permille = static_cast<std::uint16_t>(
            std::lround(std::abs(duty) * 1000.0));

        if (const drivers::DriverError error =
                actuation.pwm().set_duty_permille(permille);
            error != drivers::DriverError::None) {
            return error;
        }
        if (direction != nullptr) {
            if (const drivers::DriverError error = direction->write(forward);
                error != drivers::DriverError::None) {
                return error;
            }
        }
        if (const drivers::DriverError error =
                actuation.pwm().set_enabled(enabled);
            error != drivers::DriverError::None) {
            return error;
        }
        return actuation.enable_line().write(enabled);
    }

    [[nodiscard]] const control::MotorController& controller() const noexcept {
        return controller_;
    }

private:
    control::MotorController controller_;
    MeasurementProfile measurements_;
    hal::TimeNs last_encoder_ns_ = 0;
    bool has_encoder_time_ = false;
    double scan_period_s_;
    std::int64_t total_counts_ = 0;
    control::FamilyFeedback last_feedback_{};
    hal::TimeNs last_frame_ns_ = 0;
    bool has_frame_ = false;
};

}  // namespace controlcore::firmware
