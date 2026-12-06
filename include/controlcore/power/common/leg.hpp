#pragma once

#include "modulation.hpp"
#include "semiconductor.hpp"

namespace controlcore::power {

// Physical state of one half-bridge leg during a switching interval. Pole
// voltages are ideal rail values; device losses are reported separately so the
// caller can close the energy balance at the DC bus.
struct LegFaultState {
    bool open_high_switch = false;
    bool open_low_switch = false;
    bool shorted_high_switch = false;
    bool shorted_low_switch = false;
    bool open_high_diode = false;
    bool open_low_diode = false;
};

struct LegResult {
    double pole_voltage = 0.0;  // V, relative to the negative rail
    bool high_switch = false;
    bool high_diode = false;
    bool low_switch = false;
    bool low_diode = false;
    bool shoot_through = false;
    bool floating = false;
    bool open_circuit = false;
};

[[nodiscard]] inline LegResult evaluate_leg(const LegGates& gates,
                                            double current,
                                            double bus_voltage,
                                            const LegFaultState& fault) {
    LegResult result;
    const bool high_gate =
        fault.shorted_high_switch
            ? true
            : (gates.high && !fault.open_high_switch);
    const bool low_gate =
        fault.shorted_low_switch
            ? true
            : (gates.low && !fault.open_low_switch);

    if (high_gate && low_gate) {
        result.shoot_through = true;
        result.pole_voltage = 0.5 * bus_voltage;
        result.high_switch = true;
        result.low_switch = true;
        return result;
    }

    const bool high_path =
        high_gate ||
        (current < 0.0 && !low_gate && !fault.open_high_diode);
    const bool low_path =
        low_gate ||
        (current > 0.0 && !high_gate && !fault.open_low_diode);

    if (high_path && low_path) {
        result.shoot_through = true;
        result.pole_voltage = 0.5 * bus_voltage;
        result.high_switch = high_gate;
        result.low_switch = low_gate;
        return result;
    }

    if (!high_path && !low_path) {
        result.pole_voltage = 0.5 * bus_voltage;
        result.floating = current == 0.0 && !high_gate && !low_gate;
        result.open_circuit = !result.floating;
        return result;
    }

    result.high_switch = high_path && high_gate;
    result.high_diode = high_path && !high_gate;
    result.low_switch = low_path && low_gate;
    result.low_diode = low_path && !low_gate;
    result.pole_voltage = high_path ? bus_voltage : 0.0;
    return result;
}

// Conduction loss of the devices selected by evaluate_leg. The caller passes
// the switch and diode parameter sets used by that leg.
[[nodiscard]] inline double leg_conduction_loss(
    const LegResult& leg, double current, const SemiconductorParameters& sw,
    const SemiconductorParameters& diode) {
    double loss = 0.0;
    if (leg.high_switch || leg.low_switch) loss += sw.conduction_loss(current);
    if (leg.high_diode || leg.low_diode) loss += diode.conduction_loss(current);
    return loss;
}

// Pole voltage including the forward drop of the conducting device. rail is
// 1 for the upper rail, 0 for the lower rail and 0.5 for a floating leg.
struct PoleValue {
    double pole_voltage = 0.0;
    double rail = 0.0;
    double conduction_loss = 0.0;
    bool shoot_through = false;
    bool open_circuit = false;
};

[[nodiscard]] inline PoleValue pole_value(
    const LegResult& leg, double current, double bus_voltage,
    const SemiconductorParameters& sw, const SemiconductorParameters& diode) {
    PoleValue result;
    result.shoot_through = leg.shoot_through;
    result.open_circuit = leg.open_circuit;
    if (leg.shoot_through) {
        result.pole_voltage = 0.5 * bus_voltage;
        result.rail = 0.5;
        return result;
    }
    if (leg.floating || leg.open_circuit) {
        result.pole_voltage = 0.5 * bus_voltage;
        result.rail = 0.5;
        return result;
    }
    result.rail = (leg.high_switch || leg.high_diode) ? 1.0 : 0.0;
    const double drop = (leg.high_switch || leg.low_switch)
                            ? std::abs(sw.conduction_voltage(current))
                            : std::abs(diode.conduction_voltage(current));
    result.conduction_loss = std::abs(current) * drop;
    result.pole_voltage = result.rail * bus_voltage - sign_of(current) * drop;
    return result;
}

}  // namespace controlcore::power
