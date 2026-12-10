#pragma once

#include "../motors/common/constants.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace controlcore::control {

// Seven electromagnetic families covered by B7. The control layer never
// assumes a DC machine as the reference; every strategy consumes the same
// feedback contract and produces a drive-specific output.
enum class MotorFamily : std::uint8_t {
    Dc,
    Bldc,
    Pmsm,
    Induction,
    Synchronous,
    Stepper,
    Srm
};

enum class ControlMode : std::uint8_t { Idle, Speed, Position, Torque };

[[nodiscard]] inline const char* family_name(MotorFamily value) noexcept {
    switch (value) {
        case MotorFamily::Dc: return "dc";
        case MotorFamily::Bldc: return "bldc";
        case MotorFamily::Pmsm: return "pmsm";
        case MotorFamily::Induction: return "induction";
        case MotorFamily::Synchronous: return "synchronous";
        case MotorFamily::Stepper: return "stepper";
        case MotorFamily::Srm: return "srm";
    }
    return "unknown";
}

[[nodiscard]] inline const char* mode_name(ControlMode value) noexcept {
    switch (value) {
        case ControlMode::Idle: return "idle";
        case ControlMode::Speed: return "speed";
        case ControlMode::Position: return "position";
        case ControlMode::Torque: return "torque";
    }
    return "unknown";
}

[[nodiscard]] inline bool parse_family(std::string_view name,
                                       MotorFamily& family) noexcept {
    if (name == "dc") family = MotorFamily::Dc;
    else if (name == "bldc") family = MotorFamily::Bldc;
    else if (name == "pmsm") family = MotorFamily::Pmsm;
    else if (name == "induction") family = MotorFamily::Induction;
    else if (name == "synchronous") family = MotorFamily::Synchronous;
    else if (name == "stepper") family = MotorFamily::Stepper;
    else if (name == "srm") family = MotorFamily::Srm;
    else return false;
    return true;
}

// Feedback is expressed in SI units and is produced by the plant model or
// drivers. A value is never synthesized: invalid channels remain explicitly
// invalid so the controller and protection can respond to the real state.
struct FamilyFeedback {
    double speed_rpm = 0.0;
    bool speed_valid = false;
    double mechanical_angle_rad = 0.0;
    bool mechanical_angle_valid = false;
    double electrical_angle_rad = 0.0;
    bool electrical_angle_valid = false;

    std::array<double, 8> phase_current_a{};
    std::uint8_t phase_count = 0;
    double d_current_a = 0.0;
    double q_current_a = 0.0;
    bool dq_valid = false;
    double field_current_a = 0.0;
    bool field_valid = false;
    double field_voltage_v = 0.0;

    double bus_voltage_v = 0.0;
    bool bus_valid = false;
    double motor_temperature_c = 0.0;
    bool motor_temperature_valid = false;
    double power_temperature_c = 0.0;
    bool power_temperature_valid = false;

    // Position-controlled steppers report the deviation from the commanded
    // position. It is invalid for families/modes where it has no meaning.
    bool following_error_valid = false;
    double following_error_rad = 0.0;

    [[nodiscard]] double current_magnitude_a() const noexcept {
        if (dq_valid) {
            return std::sqrt(d_current_a * d_current_a +
                             q_current_a * q_current_a);
        }
        double peak = 0.0;
        for (std::uint8_t k = 0; k < phase_count && k < phase_current_a.size();
             ++k) {
            peak = std::max(peak, std::abs(phase_current_a[k]));
        }
        return peak;
    }
};

// Family-independent control output. Exactly one of the drive descriptions is
// used per family:
//   DC                      -> duty
//   BLDC, Stepper           -> phase_duty (full-bridge, 0.5 is neutral)
//   SRM                     -> phase_duty (half-bridge, 0.0 is off)
//   PMSM, Induction, Sync   -> modulation_index + electrical_angle
struct DriveOutput {
    MotorFamily family = MotorFamily::Dc;
    ControlMode mode = ControlMode::Idle;
    bool enabled = false;
    bool valid = false;
    bool voltage_mode = false;
    bool saturated = false;

    // DC.
    double duty = 0.0;

    // Three-phase voltage-mode drives.
    double modulation_index = 0.0;
    double electrical_angle_rad = 0.0;
    double stator_frequency_rad_s = 0.0;
    double synchronous_speed_rad_s = 0.0;
    double field_voltage_v = 0.0;
    double field_energy_j = 0.0;
    double rotor_d_voltage_v = 0.0;
    double rotor_q_voltage_v = 0.0;

    // Multiphase drives.
    std::array<double, 8> phase_duty{};
    std::uint8_t phase_count = 0;

    // Diagnostic references. torque_reference_nm is the requested/commanded
    // torque; torque_estimate_nm is the electromagnetic torque estimated from
    // the allocated currents, not a physical measurement.
    double speed_reference_rpm = 0.0;
    double torque_reference_nm = 0.0;
    double torque_estimate_nm = 0.0;
    double current_reference_a = 0.0;
    double position_reference_rad = 0.0;

    [[nodiscard]] bool neutral() const noexcept {
        if (family == MotorFamily::Dc) return std::abs(duty) < 1.0e-12;
        if (voltage_mode) return modulation_index < 1.0e-12;
        // SRM phases use a half-bridge with 0.0 as the off state; the other
        // multiphase families use a full bridge with 0.5 as neutral.
        const double neutral_level =
            family == MotorFamily::Srm ? 0.0 : 0.5;
        for (std::uint8_t k = 0; k < phase_count; ++k) {
            if (std::abs(phase_duty[k] - neutral_level) > 1.0e-12) {
                return false;
            }
        }
        return true;
    }
};

struct ControlError {
    bool valid = true;
    const char* reason = "";
};

[[nodiscard]] inline double clamp_unit(double value) noexcept {
    return std::clamp(value, -1.0, 1.0);
}

[[nodiscard]] inline double rpm_to_rad_s(double rpm) noexcept {
    return rpm * motors::kRpmToRadPerSecond;
}

[[nodiscard]] inline double rad_s_to_rpm(double rad_s) noexcept {
    return rad_s * motors::kRadPerSecondToRpm;
}

}  // namespace controlcore::control
