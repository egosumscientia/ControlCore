#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace controlcore::config {

// Approved criticality classes: C1 affects safety functions, C2 affects the
// process envelope and C3 only affects tuning. Classification is part of the
// configuration contract and must not be derived at runtime from values.
enum class Criticality : std::uint8_t { Safety = 1, Process = 2, Tuning = 3 };

enum class ParameterId : std::uint8_t {
    None = 0,
    OcPreventiveA,
    OcTimedA,
    OcInstantaneousA,
    OvervoltageV,
    UndervoltageV,
    MotorWarningC,
    MotorStopC,
    PowerWarningC,
    PowerStopC,
    MaxReferenceRpm,
    DefaultRampRpmS,
    SpeedKp,
    SpeedKi,
    AntiwindupS,
    FilterCutoffHz,
    FamilyMotor,
    FamilyVariant,
    FamilyMode,
    FamilyMaxCurrentA,
    FamilyMaxSpeedRpm,
    FamilySpeedKp,
    FamilySpeedKi,
    FamilyPositionGain,
    FamilyPositionMaxSpeed,
    FamilyPositionAccel,
    FamilyCurrentKp,
    FamilyCurrentKi,
    FamilyFieldCurrentA,
    FamilyVfBoost,
    FamilyVfNominalHz,
    FamilySlipGain,
    FamilyStepperAmplitude,
    FamilySrmTurnOnDeg,
    FamilySrmTurnOffDeg,
    FamilySrmHysteresisA,
    Count
};

inline constexpr std::size_t kParameterCount =
    static_cast<std::size_t>(ParameterId::Count) - 1;

struct ParameterDescriptor {
    ParameterId id = ParameterId::None;
    const char* key = "";
    const char* unit = "";
    Criticality criticality = Criticality::Tuning;
    double minimum = 0.0;
    double maximum = 0.0;
    double default_value = 0.0;
};

// Virtual-bench defaults. They mirror the approved B4 values and are not
// manufacturer data or industrial safety limits.
inline constexpr std::array<ParameterDescriptor, kParameterCount> kParameters{{
    {ParameterId::OcPreventiveA, "oc_preventive_a", "A", Criticality::Safety,
     0.5, 20.0, 5.5},
    {ParameterId::OcTimedA, "oc_timed_a", "A", Criticality::Safety, 0.6, 30.0,
     7.5},
    {ParameterId::OcInstantaneousA, "oc_instantaneous_a", "A",
     Criticality::Safety, 0.7, 100.0, 10.0},
    {ParameterId::OvervoltageV, "overvoltage_v", "V", Criticality::Safety, 1.0,
     60.0, 27.6},
    {ParameterId::UndervoltageV, "undervoltage_v", "V", Criticality::Safety,
     0.0, 59.0, 20.4},
    {ParameterId::MotorWarningC, "motor_warning_c", "C", Criticality::Safety,
     -40.0, 200.0, 100.0},
    {ParameterId::MotorStopC, "motor_stop_c", "C", Criticality::Safety, -40.0,
     250.0, 115.0},
    {ParameterId::PowerWarningC, "power_warning_c", "C", Criticality::Safety,
     -40.0, 150.0, 80.0},
    {ParameterId::PowerStopC, "power_stop_c", "C", Criticality::Safety, -40.0,
     200.0, 95.0},
    {ParameterId::MaxReferenceRpm, "max_reference_rpm", "rpm",
     Criticality::Process, 1.0, 3000.0, 3000.0},
    {ParameterId::DefaultRampRpmS, "default_ramp_rpm_s", "rpm/s",
     Criticality::Process, 100.0, 6000.0, 1000.0},
    {ParameterId::SpeedKp, "speed_kp", "duty/(rad/s)", Criticality::Tuning,
     1e-5, 1.0, 0.0150},
    {ParameterId::SpeedKi, "speed_ki", "duty/rad", Criticality::Tuning, 1e-5,
     10.0, 0.0785},
    {ParameterId::AntiwindupS, "antiwindup_s", "s", Criticality::Tuning, 1e-5,
     1.0, 0.0033},
    {ParameterId::FilterCutoffHz, "filter_cutoff_hz", "Hz", Criticality::Tuning,
     1.0, 400.0, 20.0},
    {ParameterId::FamilyMotor, "family_motor", "code", Criticality::Process,
     0.0, 6.0, 0.0},
    {ParameterId::FamilyVariant, "family_variant", "code", Criticality::Process,
     0.0, 15.0, 0.0},
    {ParameterId::FamilyMode, "family_mode", "code", Criticality::Process,
     0.0, 3.0, 1.0},
    {ParameterId::FamilyMaxCurrentA, "family_max_current_a", "A",
     Criticality::Safety, 0.1, 50.0, 10.0},
    {ParameterId::FamilyMaxSpeedRpm, "family_max_speed_rpm", "rpm",
     Criticality::Process, 1.0, 6000.0, 600.0},
    {ParameterId::FamilySpeedKp, "family_speed_kp", "1/(rad/s)",
     Criticality::Tuning, 1e-5, 10.0, 0.02},
    {ParameterId::FamilySpeedKi, "family_speed_ki", "1/rad",
     Criticality::Tuning, 1e-5, 100.0, 0.2},
    {ParameterId::FamilyPositionGain, "family_position_gain", "rad/s/rad",
     Criticality::Tuning, 0.01, 100.0, 5.0},
    {ParameterId::FamilyPositionMaxSpeed, "family_position_max_speed", "rad/s",
     Criticality::Process, 0.01, 500.0, 10.0},
    {ParameterId::FamilyPositionAccel, "family_position_accel", "rad/s^2",
     Criticality::Process, 0.01, 2000.0, 50.0},
    {ParameterId::FamilyCurrentKp, "family_current_kp", "V/A",
     Criticality::Tuning, 1e-3, 100.0, 0.4},
    {ParameterId::FamilyCurrentKi, "family_current_ki", "V/(A s)",
     Criticality::Tuning, 1e-3, 10000.0, 200.0},
    {ParameterId::FamilyFieldCurrentA, "family_field_current_a", "A",
     Criticality::Process, 0.0, 20.0, 1.0},
    {ParameterId::FamilyVfBoost, "family_vf_boost", "1",
     Criticality::Tuning, 0.0, 0.5, 0.08},
    {ParameterId::FamilyVfNominalHz, "family_vf_nominal_hz", "Hz",
     Criticality::Process, 1.0, 400.0, 50.0},
    {ParameterId::FamilySlipGain, "family_slip_gain", "rad/s/A",
     Criticality::Tuning, 0.0, 100.0, 2.0},
    {ParameterId::FamilyStepperAmplitude, "family_stepper_amplitude", "1",
     Criticality::Tuning, 0.0, 1.0, 0.8},
    {ParameterId::FamilySrmTurnOnDeg, "family_srm_turn_on_deg", "deg",
     Criticality::Process, 0.0, 360.0, 180.0},
    {ParameterId::FamilySrmTurnOffDeg, "family_srm_turn_off_deg", "deg",
     Criticality::Process, 0.0, 360.0, 351.0},
    {ParameterId::FamilySrmHysteresisA, "family_srm_hysteresis_a", "A",
     Criticality::Process, 0.001, 5.0, 0.03},
}};

[[nodiscard]] inline const ParameterDescriptor& descriptor(
    ParameterId id) noexcept {
    return kParameters[static_cast<std::size_t>(id) - 1];
}

[[nodiscard]] inline ParameterId parameter_from_key(std::string_view key) {
    for (const ParameterDescriptor& item : kParameters) {
        if (key == item.key) return item.id;
    }
    return ParameterId::None;
}

[[nodiscard]] inline const char* criticality_name(Criticality value) noexcept {
    switch (value) {
        case Criticality::Safety: return "C1";
        case Criticality::Process: return "C2";
        case Criticality::Tuning: return "C3";
    }
    return "?";
}

[[nodiscard]] inline Criticality criticality_of(ParameterId id) noexcept {
    return descriptor(id).criticality;
}

}  // namespace controlcore::config
