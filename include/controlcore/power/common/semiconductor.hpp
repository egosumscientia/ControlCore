#pragma once

#include "parameters.hpp"

#include <cmath>

namespace controlcore::power {

// The type identifies the physical device family. An IdealSwitch is a
// mathematical reference: every loss and every voltage drop is exactly zero.
// Non-ideal devices may still be lossless if all their loss parameters are
// zero, but they are never silently presented as ideal.
enum class SemiconductorType {
    IdealSwitch,
    Mosfet,
    Igbt,
    Diode
};

struct SemiconductorParameters {
    SemiconductorType type = SemiconductorType::IdealSwitch;
    double on_resistance = 0.0;            // ohm
    double forward_voltage = 0.0;          // V, on-state drop
    double turn_on_time = 0.0;             // s
    double turn_off_time = 0.0;            // s
    double turn_on_energy = 0.0;           // J per event at reference_current
    double turn_off_energy = 0.0;          // J per event at reference_current
    double reference_current = 1.0;        // A
    double reverse_recovery_charge = 0.0;  // C
    ParameterMetadata metadata;

    [[nodiscard]] bool is_ideal() const noexcept {
        return type == SemiconductorType::IdealSwitch;
    }

    void validate() const {
        require_nonnegative(on_resistance, "semiconductor on_resistance");
        require_nonnegative(forward_voltage, "semiconductor forward_voltage");
        require_nonnegative(turn_on_time, "semiconductor turn_on_time");
        require_nonnegative(turn_off_time, "semiconductor turn_off_time");
        require_nonnegative(turn_on_energy, "semiconductor turn_on_energy");
        require_nonnegative(turn_off_energy, "semiconductor turn_off_energy");
        require_nonnegative(reverse_recovery_charge,
                            "semiconductor reverse_recovery_charge");
        require_positive(reference_current, "semiconductor reference_current");
        if (is_ideal()) {
            require_condition(on_resistance == 0.0 &&
                                  forward_voltage == 0.0 &&
                                  turn_on_time == 0.0 &&
                                  turn_off_time == 0.0 &&
                                  turn_on_energy == 0.0 &&
                                  turn_off_energy == 0.0 &&
                                  reverse_recovery_charge == 0.0,
                              "ideal switch must have zero loss parameters");
        }
    }

    // Voltage across the device while it conducts, positive in the direction of
    // positive current. The caller applies the sign of the branch current.
    [[nodiscard]] double conduction_voltage(double current) const noexcept {
        if (is_ideal()) return 0.0;
        return sign_of(current) *
               (on_resistance * std::abs(current) + forward_voltage);
    }

    [[nodiscard]] double conduction_loss(double current) const noexcept {
        if (is_ideal()) return 0.0;
        return on_resistance * current * current +
               forward_voltage * std::abs(current);
    }

    // Per-switching-event loss. When event energies are supplied they take
    // precedence; otherwise a triangular voltage/current overlap of the stated
    // times is used. Both are reference-virtual modelling choices, not
    // manufacturer data.
    [[nodiscard]] double switching_loss(double voltage, double current,
                                        double frequency_hz) const noexcept {
        if (is_ideal() || frequency_hz <= 0.0) return 0.0;
        const double magnitude = std::abs(current);
        double loss = 0.0;
        if (turn_on_energy > 0.0 || turn_off_energy > 0.0) {
            loss = (turn_on_energy + turn_off_energy) *
                   (magnitude / reference_current) * frequency_hz;
        } else if (turn_on_time > 0.0 || turn_off_time > 0.0) {
            loss = 0.5 * std::abs(voltage) * magnitude *
                   (turn_on_time + turn_off_time) * frequency_hz;
        }
        if (reverse_recovery_charge > 0.0) {
            loss += reverse_recovery_charge * std::abs(voltage) * frequency_hz;
        }
        return loss;
    }
};

// Reference-virtual device set for analytical tests. These are not
// manufacturer values and must not be used as industrial limits.
[[nodiscard]] inline SemiconductorParameters reference_ideal_switch() {
    SemiconductorParameters device;
    device.type = SemiconductorType::IdealSwitch;
    device.metadata = {ParameterSource::ReferenceVirtual,
                       "B8 ideal semiconductor reference",
                       "Mathematical reference only; no loss model"};
    return device;
}

[[nodiscard]] inline SemiconductorParameters reference_mosfet() {
    SemiconductorParameters device;
    device.type = SemiconductorType::Mosfet;
    device.on_resistance = 0.010;       // ohm, virtual
    device.forward_voltage = 0.0;       // V, virtual
    device.turn_on_time = 20.0e-9;      // s, virtual
    device.turn_off_time = 30.0e-9;     // s, virtual
    device.reference_current = 10.0;    // A, virtual
    device.metadata = {ParameterSource::ReferenceVirtual,
                       "B8 MOSFET reference",
                       "Virtual loss parameters; not manufacturer data"};
    return device;
}

[[nodiscard]] inline SemiconductorParameters reference_diode() {
    SemiconductorParameters device;
    device.type = SemiconductorType::Diode;
    device.on_resistance = 0.010;       // ohm, virtual
    device.forward_voltage = 0.7;       // V, virtual
    device.reference_current = 10.0;    // A, virtual
    device.reverse_recovery_charge = 0.0;
    device.metadata = {ParameterSource::ReferenceVirtual,
                       "B8 diode reference",
                       "Virtual loss parameters; not manufacturer data"};
    return device;
}

}  // namespace controlcore::power
