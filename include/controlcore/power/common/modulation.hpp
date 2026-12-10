#pragma once

#include "parameters.hpp"

#include <algorithm>
#include <cmath>

namespace controlcore::power {

enum class PwmModulation { Sinusoidal, SpaceVector };

struct SwitchingParameters {
    double frequency_hz = 20'000.0;   // Hz
    double dead_time_s = 0.0;         // s
    int minimum_samples_per_period = 20;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(frequency_hz, "switching frequency");
        require_nonnegative(dead_time_s, "dead time");
        require_condition(minimum_samples_per_period >= 4,
                          "minimum_samples_per_period must be at least 4");
        require_condition(dead_time_s * frequency_hz < 0.5,
                          "dead time must be less than half a switching period");
    }

    // The caller must select an integration step that resolves every switching
    // period and, when present, the dead time. No model changes the B6 step.
    [[nodiscard]] double minimum_step_s() const noexcept {
        return 1.0 / (frequency_hz *
                      static_cast<double>(minimum_samples_per_period));
    }

    void validate_step(double step_s) const {
        require_positive(step_s, "simulation step");
        require_condition(step_s <= minimum_step_s(),
                          "simulation step does not resolve the switching period");
        if (dead_time_s > 0.0) {
            require_condition(step_s <= dead_time_s,
                              "simulation step does not resolve the dead time");
        }
    }
};

[[nodiscard]] inline double triangle_carrier(double time_s,
                                             double frequency_hz) {
    double phase = std::fmod(frequency_hz * time_s, 1.0);
    if (phase < 0.0) phase += 1.0;
    return phase < 0.5 ? 2.0 * phase : 2.0 - 2.0 * phase;
}

struct ThreePhaseDuty {
    double a = 0.5;
    double b = 0.5;
    double c = 0.5;
    bool saturated = false;
};

// modulation_index is normalized so that the fundamental phase peak is
// index * V_bus / 2. Sinusoidal PWM saturates above 1. Space-vector PWM adds a
// min-max common-mode offset and remains linear up to 2/sqrt(3).
[[nodiscard]] inline ThreePhaseDuty three_phase_duty(
    double modulation_index, double electrical_angle_rad,
    PwmModulation modulation) {
    require_finite(modulation_index, "modulation index");
    require_finite(electrical_angle_rad, "electrical angle");
    const double m = std::max(0.0, modulation_index);
    const double ua = m * std::cos(electrical_angle_rad);
    const double ub = m * std::cos(electrical_angle_rad - kTwoPi / 3.0);
    const double uc = m * std::cos(electrical_angle_rad + kTwoPi / 3.0);

    double offset = 0.0;
    if (modulation == PwmModulation::SpaceVector) {
        offset = -0.5 * (std::max({ua, ub, uc}) + std::min({ua, ub, uc}));
    }

    ThreePhaseDuty duty;
    const double raw_a = 0.5 + 0.5 * (ua + offset);
    const double raw_b = 0.5 + 0.5 * (ub + offset);
    const double raw_c = 0.5 + 0.5 * (uc + offset);
    duty.saturated = raw_a < 0.0 || raw_a > 1.0 || raw_b < 0.0 ||
                     raw_b > 1.0 || raw_c < 0.0 || raw_c > 1.0;
    duty.a = std::clamp(raw_a, 0.0, 1.0);
    duty.b = std::clamp(raw_b, 0.0, 1.0);
    duty.c = std::clamp(raw_c, 0.0, 1.0);
    return duty;
}

struct LegGates {
    bool high = false;
    bool low = false;
};

struct ThreePhaseGates {
    LegGates a;
    LegGates b;
    LegGates c;
};

[[nodiscard]] inline LegGates leg_gates(double duty, double carrier,
                                        const SwitchingParameters& switching) {
    const double dead_fraction = switching.frequency_hz * switching.dead_time_s;
    const double high_threshold = std::max(0.0, duty - dead_fraction);
    const double low_threshold = std::min(1.0, duty + dead_fraction);
    LegGates gates;
    // The carrier boundary belongs to the active device. Without these two
    // extremes, duty 0 leaves the low switch open at the carrier zero and
    // duty 1 leaves the high switch open at the carrier peak, producing a
    // spurious freewheel interval once per switching period.
    if (duty <= 0.0) {
        gates.high = false;
        gates.low = true;
    } else if (duty >= 1.0) {
        gates.high = true;
        gates.low = false;
    } else {
        gates.high = carrier < high_threshold;
        gates.low = carrier >= low_threshold;
    }
    // With a non-zero dead time both gates are off in the blanking interval.
    return gates;
}

[[nodiscard]] inline ThreePhaseGates three_phase_gates(
    const ThreePhaseDuty& duty, double carrier,
    const SwitchingParameters& switching) {
    return {leg_gates(duty.a, carrier, switching),
            leg_gates(duty.b, carrier, switching),
            leg_gates(duty.c, carrier, switching)};
}

// First-order dead-time correction for averaged legs. Positive current means
// current flows from the leg to the load; the lower freewheel diode then
// reduces the effective duty. Negative current raises it.
[[nodiscard]] inline double effective_duty(double duty, double current,
                                           const SwitchingParameters& switching) {
    const double dead_fraction = switching.frequency_hz * switching.dead_time_s;
    return std::clamp(duty - sign_of(current) * dead_fraction, 0.0, 1.0);
}

[[nodiscard]] inline double average_bridge_voltage(
    double duty, double bus_voltage, double current,
    const SwitchingParameters& switching) {
    const double differential = 2.0 * duty - 1.0;
    const double dead_fraction = switching.frequency_hz * switching.dead_time_s;
    // Two legs contribute to the differential dead-time error.
    const double corrected =
        differential - sign_of(current) * 2.0 * dead_fraction;
    const double limited = std::clamp(corrected, -1.0, 1.0);
    return limited * bus_voltage;
}

}  // namespace controlcore::power
