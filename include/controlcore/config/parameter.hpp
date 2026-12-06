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
