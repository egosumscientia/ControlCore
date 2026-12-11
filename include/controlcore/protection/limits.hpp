#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace controlcore::protection {

using TimeNs = std::int64_t;

inline constexpr double kHysteresis = 0.02;
inline constexpr std::size_t kMaximumActiveProtections = 24;

enum class Severity : std::uint8_t {
    Info,
    Warning,
    Trip,
    Critical
};

enum class Response : std::uint8_t {
    None,
    Alarm,
    Limit,
    ControlledStop,
    ImmediateDisable
};

enum class ProtectionId : std::uint8_t {
    None = 0,
    OvercurrentPreventive,
    OvercurrentTimed,
    OvercurrentInstantaneous,
    Overvoltage,
    Undervoltage,
    MotorOvertemperatureWarning,
    MotorOvertemperatureStop,
    PowerOvertemperatureWarning,
    PowerOvertemperatureStop,
    MotorTemperatureInvalid,
    PowerTemperatureInvalid,
    Stall,
    LoadLoss,
    Acceleration,
    Reversal,
    FeedbackLoss,
    PowerLoss,
    SensorInvalid,
    InternalFault,
    EnableReadback,
    StopNotConfirmed,
    // Low-speed sensorless start envelope: time, travel, speed, acceleration
    // and loss of a valid fresh estimate. It does not replace stall, reversal,
    // overcurrent, thermal or bus protections.
    StartupFault,
    Count
};

inline constexpr std::size_t kProtectionCount =
    static_cast<std::size_t>(ProtectionId::Count);

// F-01 to F-12 follow the approved fault list; the last two are B15-local
// extensions for the approved protection functions that list does not name.
enum class FaultCode : std::uint8_t {
    None = 0,
    Encoder = 1,
    Noise = 2,
    Undervoltage = 3,
    Overvoltage = 4,
    Overcurrent = 5,
    ShortCircuit = 6,
    OpenCircuit = 7,
    Stall = 8,
    LoadLoss = 9,
    Timeout = 10,
    Corruption = 11,
    PowerLoss = 12,
    Overtemperature = 13,
    SensorInvalid = 14
};

enum class SupervisionState : std::uint8_t {
    Normal,
    Warning,
    Stopping,
    Disabled,
    Latched
};

// Approved P-B35-07 to P-B35-09 values for the virtual bench. They are not
// industrial safety limits nor manufacturer data.
struct ProtectionThresholds {
    double nominal_current_a = 5.0;
    double nominal_voltage_v = 24.0;

    double oc_preventive_a = 5.5;
    TimeNs oc_preventive_time_ns = 100'000'000;
    double oc_timed_a = 7.5;
    TimeNs oc_timed_time_ns = 100'000'000;
    double oc_instantaneous_a = 10.0;
    TimeNs oc_instantaneous_time_ns = 5'000'000;
    double short_circuit_a = 20.0;

    double overvoltage_v = 27.6;
    TimeNs overvoltage_time_ns = 10'000'000;
    double undervoltage_v = 20.4;
    TimeNs undervoltage_time_ns = 50'000'000;

    double motor_warning_c = 100.0;
    double motor_stop_c = 115.0;
    double power_warning_c = 80.0;
    double power_stop_c = 95.0;
    TimeNs thermal_time_ns = 100'000'000;

    TimeNs stall_time_ns = 500'000'000;
    double stall_reference_rpm = 30.0;
    double stall_speed_fraction = 0.10;
    double stall_current_a = 5.5;

    TimeNs load_loss_time_ns = 200'000'000;
    double load_loss_current_fraction = 0.20;
    double load_loss_speed_fraction = 1.10;
    double load_loss_reference_rpm = 30.0;

    TimeNs acceleration_time_ns = 100'000'000;
    double acceleration_factor = 1.5;
    double acceleration_margin_rpm_s = 500.0;

    TimeNs reversal_time_ns = 100'000'000;
    double reversal_reference_rpm = 50.0;
    double reversal_speed_rpm = 1.0;

    TimeNs feedback_loss_time_ns = 20'000'000;
    double feedback_reference_rpm = 30.0;

    TimeNs sensor_invalid_time_ns = 20'000'000;
    TimeNs internal_fault_time_ns = 20'000'000;

    TimeNs power_loss_time_ns = 10'000'000;
    double power_loss_voltage_v = 12.0;
    double power_loss_derivative_v_s = -2000.0;
    TimeNs bus_stable_time_ns = 500'000'000;

    double stop_speed_rpm = 30.0;
    TimeNs stop_confirm_time_ns = 200'000'000;
    TimeNs stop_timeout_ns = 500'000'000;

    double hysteresis = kHysteresis;

    // Reference virtual profile used only to bound the preventive current
    // limitation; component selection belongs to B22.
    double armature_resistance_ohm = 1.2;
    double back_emf_constant_v_s_rad = 0.055;

    void validate() const {
        const double positive[] = {
            nominal_current_a, nominal_voltage_v, oc_preventive_a,
            oc_timed_a, oc_instantaneous_a, short_circuit_a, overvoltage_v,
            undervoltage_v, motor_warning_c, motor_stop_c, power_warning_c,
            power_stop_c, stall_reference_rpm, stall_speed_fraction,
            stall_current_a, load_loss_current_fraction,
            load_loss_speed_fraction, load_loss_reference_rpm,
            acceleration_factor, acceleration_margin_rpm_s,
            reversal_reference_rpm, feedback_reference_rpm,
            power_loss_voltage_v, stop_speed_rpm, armature_resistance_ohm,
            back_emf_constant_v_s_rad};
        for (double value : positive) {
            if (!std::isfinite(value) || !(value > 0.0)) {
                throw std::invalid_argument(
                    "invalid protection threshold value");
            }
        }
        const TimeNs times[] = {
            oc_preventive_time_ns, oc_timed_time_ns,
            oc_instantaneous_time_ns, overvoltage_time_ns,
            undervoltage_time_ns, thermal_time_ns, stall_time_ns,
            load_loss_time_ns, acceleration_time_ns, reversal_time_ns,
            feedback_loss_time_ns, sensor_invalid_time_ns,
            internal_fault_time_ns, power_loss_time_ns,
            bus_stable_time_ns, stop_confirm_time_ns, stop_timeout_ns};
        for (TimeNs value : times) {
            if (value <= 0) {
                throw std::invalid_argument(
                    "invalid protection timing value");
            }
        }
        if (!(oc_preventive_a < oc_timed_a &&
              oc_timed_a < oc_instantaneous_a &&
              oc_instantaneous_a < short_circuit_a)) {
            throw std::invalid_argument(
                "overcurrent thresholds are not ordered");
        }
        if (!(undervoltage_v < overvoltage_v &&
              undervoltage_v < nominal_voltage_v &&
              nominal_voltage_v < overvoltage_v)) {
            throw std::invalid_argument(
                "voltage thresholds are not ordered");
        }
        if (!(motor_warning_c < motor_stop_c) ||
            !(power_warning_c < power_stop_c)) {
            throw std::invalid_argument(
                "thermal thresholds are not ordered");
        }
        if (!(stop_confirm_time_ns < stop_timeout_ns)) {
            throw std::invalid_argument("invalid stop confirmation timing");
        }
        if (!(power_loss_voltage_v < undervoltage_v)) {
            throw std::invalid_argument("invalid power-loss threshold");
        }
        if (!std::isfinite(hysteresis) || hysteresis < 0.0 ||
            hysteresis >= 0.5) {
            throw std::invalid_argument("invalid hysteresis");
        }
        if (!std::isfinite(power_loss_derivative_v_s) ||
            power_loss_derivative_v_s >= 0.0) {
            throw std::invalid_argument("invalid power-loss derivative");
        }
        if (!std::isfinite(reversal_speed_rpm) || reversal_speed_rpm < 0.0) {
            throw std::invalid_argument("invalid reversal speed");
        }
    }
};

[[nodiscard]] inline double clear_high(double threshold,
                                       double hysteresis = kHysteresis) {
    return threshold * (1.0 - hysteresis);
}

[[nodiscard]] inline double clear_low(double threshold,
                                      double hysteresis = kHysteresis) {
    return threshold * (1.0 + hysteresis);
}

}  // namespace controlcore::protection
