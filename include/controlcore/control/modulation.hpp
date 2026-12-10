#pragma once

#include "../motors/common/transforms.hpp"
#include "types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace controlcore::control {

// Linear modulation limit of a two-level voltage-source inverter. The peak
// phase voltage is Vdc/sqrt(3); expressed as peak phase over Vdc/2 this is
// 2/sqrt(3) = 1.1547005383792515. Space-vector modulation reaches this limit;
// sinusoidal modulation only reaches 1.0.
inline constexpr double kSvmLinearLimit = 1.1547005383792515;

// Sine-triangle modulation duties for a three-phase full bridge. The returned
// values are normalized pole duties in [0,1] with 0.5 as the neutral point.
[[nodiscard]] inline std::array<double, 3> sine_phase_duties(
    double electrical_angle_rad, double modulation_index) {
    const double m = std::clamp(std::abs(modulation_index), 0.0, 1.0);
    const double sign = modulation_index < 0.0 ? -1.0 : 1.0;
    std::array<double, 3> duties{};
    for (int k = 0; k < 3; ++k) {
        const double phase = electrical_angle_rad -
                             sign * motors::kTwoPi * static_cast<double>(k) /
                                 3.0;
        duties[static_cast<std::size_t>(k)] =
            0.5 + 0.5 * m * std::cos(phase);
    }
    return duties;
}

// Six-step (120-degree) commutation. Each sector applies +V to one phase, -V
// to another and leaves the third open. The output is a normalized pole duty
// where 0.5 is neutral; amplitude scales the applied voltage without changing
// the commutation sequence.
[[nodiscard]] inline std::array<double, 3> six_step_duties(
    double electrical_angle_rad, double amplitude) {
    const double a = std::clamp(std::abs(amplitude), 0.0, 1.0);
    const double sign = amplitude < 0.0 ? -1.0 : 1.0;
    double angle = std::fmod(electrical_angle_rad, motors::kTwoPi);
    if (angle < 0.0) angle += motors::kTwoPi;
    const int sector = static_cast<int>(angle / (motors::kPi / 3.0)) % 6;
    // Positive sequence: A+ B-, A+ C-, B+ C-, B+ A-, C+ A-, C+ B-.
    static constexpr int kHigh[6] = {0, 0, 1, 1, 2, 2};
    static constexpr int kLow[6] = {1, 2, 2, 0, 0, 1};
    std::array<double, 3> level{0.0, 0.0, 0.0};
    level[static_cast<std::size_t>(kHigh[sector])] = 1.0;
    level[static_cast<std::size_t>(kLow[sector])] = -1.0;
    std::array<double, 3> duties{};
    for (std::size_t k = 0; k < 3; ++k) {
        duties[k] = 0.5 + 0.5 * sign * a * level[k];
    }
    return duties;
}

// Microstepping current vector for a stepper. For PM/hybrid machines the
// phase currents are sinusoidal; variable-reluctance machines use a unipolar
// two-phases-on pattern so the reluctance torque remains positive.
[[nodiscard]] inline std::array<double, 8> stepper_phase_duties(
    double electrical_angle_rad, std::uint8_t phase_count, double amplitude,
    bool unipolar) {
    std::array<double, 8> duties{};
    if (phase_count < 2 || phase_count > 8) {
        throw std::invalid_argument("stepper phase count out of range");
    }
    const double a = std::clamp(std::abs(amplitude), 0.0, 1.0);
    // Two-phase steppers use quadrature (90 electrical degrees) phases; other
    // phase counts use the usual 2*pi/N spatial displacement.
    const double phase_span =
        phase_count == 2 ? motors::kPi : motors::kTwoPi;
    for (std::uint8_t k = 0; k < phase_count; ++k) {
        const double offset = phase_span * static_cast<double>(k) /
                              static_cast<double>(phase_count);
        const double value = std::cos(electrical_angle_rad - offset);
        if (unipolar) {
            // Reluctance torque is proportional to current squared, so either
            // polarity attracts the rotor; the unipolar bridge uses |cos|.
            duties[k] = std::abs(value) * a;
        } else {
            duties[k] = 0.5 + 0.5 * a * value;
        }
    }
    return duties;
}

// SRM phase gate: a phase is excited while its rotor-aligned electrical angle
// lies inside [turn_on, turn_off]. The angle is periodical in 2*pi/N_r.
[[nodiscard]] inline bool srm_phase_active(double rotor_angle_rad,
                                           std::uint8_t phase, std::uint8_t phases,
                                           int rotor_teeth, double turn_on_rad,
                                           double turn_off_rad) {
    if (phases == 0) return false;
    const double electrical = static_cast<double>(rotor_teeth) *
                                  rotor_angle_rad -
                              motors::kTwoPi * static_cast<double>(phase) /
                                  static_cast<double>(phases);
    double angle = std::fmod(electrical, motors::kTwoPi);
    if (angle < 0.0) angle += motors::kTwoPi;
    double on = std::fmod(turn_on_rad, motors::kTwoPi);
    if (on < 0.0) on += motors::kTwoPi;
    double off = std::fmod(turn_off_rad, motors::kTwoPi);
    if (off < 0.0) off += motors::kTwoPi;
    constexpr double kEpsilon = 1.0e-9;
    if (on <= off) {
        return angle >= on - kEpsilon && angle <= off + kEpsilon;
    }
    return angle >= on - kEpsilon || angle <= off + kEpsilon;
}

// Space-vector modulation from stationary alpha/beta voltages. Returns the
// modulation index (peak phase voltage / (Vdc/2)) and the voltage angle.
struct SvmResult {
    double modulation_index = 0.0;
    double angle_rad = 0.0;
    // limited=true means the modulation was clamped to the linear limit
    // (physical saturation) or the input was numerically invalid. valid
    // distinguishes the two: an invalid input yields zero modulation and a
    // zero angle with valid=false, while clamping keeps valid=true.
    bool limited = false;
    bool valid = true;
};

[[nodiscard]] inline SvmResult voltage_to_svm(
    double alpha_v, double beta_v, double bus_voltage_v,
    double limit = kSvmLinearLimit) {
    SvmResult result;
    if (!std::isfinite(alpha_v) || !std::isfinite(beta_v) ||
        !std::isfinite(bus_voltage_v) || !std::isfinite(limit)) {
        result.modulation_index = 0.0;
        result.angle_rad = 0.0;
        result.limited = true;
        result.valid = false;
        return result;
    }
    result.angle_rad = std::atan2(beta_v, alpha_v);
    const double magnitude = std::hypot(alpha_v, beta_v);
    // The consumer (power inverters, family bench) interprets the index as
    // peak phase voltage / (Vdc/2), matching sine-phase duties.
    if (!std::isfinite(magnitude)) {
        // Finite operands can still overflow hypot; treat the result as
        // numerically invalid instead of propagating an infinite index.
        result.modulation_index = 0.0;
        result.angle_rad = 0.0;
        result.limited = true;
        result.valid = false;
        return result;
    }
    const double maximum = 0.5 * bus_voltage_v;
    if (maximum > 0.0) {
        result.modulation_index = magnitude / maximum;
    }
    const double linear_limit = std::clamp(limit, 0.0, kSvmLinearLimit);
    if (result.modulation_index > linear_limit * (1.0 + 1.0e-12)) {
        result.modulation_index = linear_limit;
        result.limited = true;
    }
    return result;
}

}  // namespace controlcore::control
