#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::motion {

inline constexpr double kTwoPi = 6.28318530717958647692;
inline constexpr double kRadToRpm = 60.0 / kTwoPi;

// Electromechanical command envelope for the approved virtual profile. It
// limits ramp rates and duty so the requested operation stays inside the
// voltage/current/torque capability. It is a motion limiter, not B15
// protection and not a safety function.
struct EnvelopeParameters {
    double bus_voltage = 24.0;          // V
    double armature_resistance = 1.2;   // ohm
    double back_emf_constant = 0.055;   // V/(rad/s)
    double torque_constant = 0.055;     // N m/A
    double inertia = 0.0005;            // kg m^2
    double viscous_friction = 5.0e-5;   // N m s/rad
    double load_torque = 0.1;           // N m
    double current_limit = 10.0;        // A, command envelope
    double maximum_speed_rpm = 3000.0;

    void validate() const {
        const double values[] = {bus_voltage, armature_resistance,
                                 back_emf_constant, torque_constant, inertia,
                                 viscous_friction, load_torque, current_limit,
                                 maximum_speed_rpm};
        for (double value : values) {
            if (!std::isfinite(value) || value <= 0.0) {
                throw std::invalid_argument("invalid envelope parameter");
            }
        }
    }
};

class MotionEnvelope {
public:
    explicit MotionEnvelope(EnvelopeParameters parameters)
        : parameters_(parameters) {
        parameters_.validate();
    }

    [[nodiscard]] double maximum_acceleration_rpm_s(
        double speed_rpm) const noexcept {
        const double omega = std::abs(speed_rpm) / kRadToRpm;
        const double available_voltage =
            parameters_.bus_voltage -
            parameters_.back_emf_constant * omega;
        if (available_voltage <= 0.0) return 0.0;
        const double current = std::min(
            parameters_.current_limit,
            available_voltage / parameters_.armature_resistance);
        const double torque =
            parameters_.torque_constant * current -
            parameters_.load_torque -
            parameters_.viscous_friction * omega;
        if (torque <= 0.0) return 0.0;
        return torque / parameters_.inertia * kRadToRpm;
    }

    [[nodiscard]] double maximum_deceleration_rpm_s(
        double speed_rpm) const noexcept {
        const double omega = std::abs(speed_rpm) / kRadToRpm;
        const double torque =
            parameters_.torque_constant * parameters_.current_limit +
            parameters_.load_torque +
            parameters_.viscous_friction * omega;
        return torque / parameters_.inertia * kRadToRpm;
    }

    // Limits a signed duty to the current envelope at the measured speed.
    // Returns true when the value changed.
    bool limit_duty(double& signed_duty, double speed_rad_s) const noexcept {
        const double back_emf = parameters_.back_emf_constant * speed_rad_s;
        const double resistance_current =
            parameters_.armature_resistance * parameters_.current_limit;
        double low = (back_emf - resistance_current) /
                     parameters_.bus_voltage;
        double high = (back_emf + resistance_current) /
                      parameters_.bus_voltage;
        low = std::clamp(low, -1.0, 1.0);
        high = std::clamp(high, -1.0, 1.0);
        if (low > high) {
            signed_duty = 0.0;
            return true;
        }
        const double limited = std::clamp(signed_duty, low, high);
        const bool changed = limited != signed_duty;
        signed_duty = limited;
        return changed;
    }

    [[nodiscard]] const EnvelopeParameters& parameters() const noexcept {
        return parameters_;
    }

private:
    EnvelopeParameters parameters_;
};

}  // namespace controlcore::motion
