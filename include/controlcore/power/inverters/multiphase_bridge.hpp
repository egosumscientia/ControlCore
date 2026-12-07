#pragma once

#include "controlcore/power/common/bridge_types.hpp"
#include "controlcore/power/common/leg.hpp"
#include "controlcore/power/common/modulation.hpp"
#include "controlcore/power/common/parameters.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::power {

struct MultiPhaseBridgeParameters {
    int phase_count = 3;
    bool full_bridge = false;
    BridgeMode mode = BridgeMode::Averaged;
    BridgeModulation modulation = BridgeModulation::Unipolar;
    SwitchingParameters switching;
    SemiconductorParameters switch_device = reference_ideal_switch();
    SemiconductorParameters diode_device = reference_ideal_switch();
    double short_circuit_resistance = 0.01;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(phase_count >= 2 && phase_count <= 8,
                          "multiphase bridge needs 2 to 8 phases");
        switching.validate();
        switch_device.validate();
        diode_device.validate();
        require_positive(short_circuit_resistance,
                         "multiphase bridge short-circuit resistance");
    }

    [[nodiscard]] const SemiconductorParameters& freewheel_device() const
        noexcept {
        return diode_device;
    }
};

struct MultiPhaseBridgeResult {
    std::vector<double> phase_voltage;  // V
    double bus_current = 0.0;           // A
    double input_power = 0.0;           // W
    double output_power = 0.0;          // W
    double conduction_loss = 0.0;       // W
    double switching_loss = 0.0;        // W
    bool enabled = false;
    bool shoot_through = false;
    bool open_circuit = false;
};

class MultiPhaseBridgeModel final : public sim::PhysicalModel {
public:
    explicit MultiPhaseBridgeModel(MultiPhaseBridgeParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const MultiPhaseBridgeParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] std::size_t phase_count() const noexcept {
        return static_cast<std::size_t>(parameters_.phase_count);
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "multiphase_bridge";
        result.inputs.push_back({"bus_voltage", "V"});
        for (std::size_t k = 0; k < phase_count(); ++k) {
            result.inputs.push_back(
                {"phase_" + std::to_string(k + 1) + "_current", "A"});
        }
        for (std::size_t k = 0; k < phase_count(); ++k) {
            result.inputs.push_back(
                {"phase_" + std::to_string(k + 1) + "_duty", "1"});
        }
        result.inputs.push_back({"enable", "1"});
        for (std::size_t k = 0; k < phase_count(); ++k) {
            result.outputs.push_back(
                {"phase_" + std::to_string(k + 1) + "_voltage", "V"});
        }
        result.outputs.push_back({"bus_current", "A"});
        result.outputs.push_back({"input_power", "W"});
        result.outputs.push_back({"output_power", "W"});
        result.outputs.push_back({"conduction_loss", "W"});
        result.outputs.push_back({"switching_loss", "W"});
        result.outputs.push_back({"shoot_through", "1"});
        result.outputs.push_back({"open_circuit", "1"});
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(schema().inputs.size(), 0.0);
        inputs.back() = 1.0;
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] MultiPhaseBridgeResult evaluate(
        double time_s, double bus_voltage, const double* phase_current,
        const double* phase_duty, bool enabled,
        const LegFaultState* faults = nullptr) const {
        MultiPhaseBridgeResult result;
        result.phase_voltage.assign(phase_count(), 0.0);
        result.enabled = enabled;
        const std::size_t n = phase_count();
        if (faults != nullptr) {
            const std::size_t fault_count = parameters_.full_bridge ? 2 * n : n;
            for (std::size_t i = 0; i < fault_count; ++i) {
                if (faults[i].shorted_high_switch &&
                    faults[i].shorted_low_switch) {
                    result.shoot_through = true;
                    result.bus_current =
                        bus_voltage / parameters_.short_circuit_resistance;
                    result.conduction_loss =
                        bus_voltage * bus_voltage /
                        parameters_.short_circuit_resistance;
                    result.input_power = bus_voltage * result.bus_current;
                    return result;
                }
            }
        }
        const double carrier =
            triangle_carrier(time_s, parameters_.switching.frequency_hz);
        double output = 0.0;
        double conduction = 0.0;
        double switching = 0.0;
        double bus_ideal = 0.0;

        for (std::size_t k = 0; k < n; ++k) {
            const double current = phase_current[k];
            const double d = std::clamp(phase_duty[k], 0.0, 1.0);
            if (parameters_.full_bridge) {
                const LegFaultState fault_a =
                    faults != nullptr ? faults[2 * k] : LegFaultState{};
                const LegFaultState fault_b =
                    faults != nullptr ? faults[2 * k + 1] : LegFaultState{};
                if (parameters_.mode == BridgeMode::Averaged) {
                    if (!enabled) {
                        const double drop = 2.0 * std::abs(
                            parameters_.freewheel_device().conduction_voltage(
                                current));
                        result.phase_voltage[k] =
                            -sign_of(current) * drop;
                        conduction += std::abs(current) * drop;
                        continue;
                    }
                    const double effective = effective_duty(
                        d, current, parameters_.switching);
                    const double differential = 2.0 * effective - 1.0;
                    const double active = std::clamp(
                        std::abs(differential), 0.0, 1.0);
                    const double active_drop = std::abs(
                        parameters_.switch_device.conduction_voltage(current));
                    const double free_drop = std::abs(
                        parameters_.freewheel_device().conduction_voltage(
                            current));
                    const double drop =
                        2.0 * (active * active_drop +
                               (1.0 - active) * free_drop);
                    result.phase_voltage[k] =
                        std::clamp(differential, -1.0, 1.0) * bus_voltage -
                        sign_of(current) * drop;
                    conduction += std::abs(current) * drop;
                    bus_ideal += differential * current;
                    if (enabled) {
                        const double legs =
                            parameters_.modulation ==
                                    BridgeModulation::Unipolar
                                ? 1.0
                                : 2.0;
                        switching += legs *
                                     parameters_.switch_device.switching_loss(
                                         bus_voltage, std::abs(current),
                                         parameters_.switching.frequency_hz);
                        switching +=
                            parameters_.diode_device.switching_loss(
                                bus_voltage, std::abs(current),
                                parameters_.switching.frequency_hz);
                    }
                } else {
                    LegGates gates_a;
                    LegGates gates_b;
                    if (enabled) {
                        const double u = 2.0 * d - 1.0;
                        if (parameters_.modulation ==
                            BridgeModulation::Bipolar) {
                            gates_a = leg_gates(d, carrier,
                                                parameters_.switching);
                            gates_b = leg_gates(1.0 - d, carrier,
                                                parameters_.switching);
                        } else if (u >= 0.0) {
                            gates_a = leg_gates(u, carrier,
                                                parameters_.switching);
                            gates_b = leg_gates(0.0, carrier,
                                                parameters_.switching);
                        } else {
                            gates_a = leg_gates(0.0, carrier,
                                                parameters_.switching);
                            gates_b = leg_gates(-u, carrier,
                                                parameters_.switching);
                        }
                    }
                    const LegResult leg_a = evaluate_leg(
                        gates_a, current, bus_voltage, fault_a);
                    // Differential load: leg B carries -current.
                    const LegResult leg_b = evaluate_leg(
                        gates_b, -current, bus_voltage, fault_b);
                    if (leg_a.shoot_through || leg_b.shoot_through) {
                        result.shoot_through = true;
                    }
                    const PoleValue a = pole_value(
                        leg_a, current, bus_voltage,
                        parameters_.switch_device, parameters_.diode_device);
                    const PoleValue b = pole_value(
                        leg_b, -current, bus_voltage,
                        parameters_.switch_device, parameters_.diode_device);
                    result.open_circuit =
                        result.open_circuit || a.open_circuit || b.open_circuit;
                    result.phase_voltage[k] = a.pole_voltage - b.pole_voltage;
                    conduction += a.conduction_loss + b.conduction_loss;
                    bus_ideal += (a.rail - b.rail) * current;
                    if (enabled) {
                        const double legs =
                            parameters_.modulation ==
                                    BridgeModulation::Unipolar
                                ? 1.0
                                : 2.0;
                        switching += legs *
                                     parameters_.switch_device.switching_loss(
                                         bus_voltage, std::abs(current),
                                         parameters_.switching.frequency_hz);
                    }
                }
            } else {
                const LegFaultState fault =
                    faults != nullptr ? faults[k] : LegFaultState{};
                if (parameters_.mode == BridgeMode::Averaged) {
                    if (!enabled) {
                        const double drop = std::abs(
                            parameters_.freewheel_device().conduction_voltage(
                                current));
                        result.phase_voltage[k] =
                            -sign_of(current) * drop;
                        conduction += std::abs(current) * drop;
                        continue;
                    }
                    const double effective = effective_duty(
                        d, current, parameters_.switching);
                    const double active_drop = std::abs(
                        parameters_.switch_device.conduction_voltage(current));
                    const double free_drop = std::abs(
                        parameters_.freewheel_device().conduction_voltage(
                            current));
                    const double drop = effective * active_drop +
                                        (1.0 - effective) * free_drop;
                    result.phase_voltage[k] =
                        effective * bus_voltage - sign_of(current) * drop;
                    conduction += std::abs(current) * drop;
                    bus_ideal += effective * current;
                    switching += parameters_.switch_device.switching_loss(
                        bus_voltage, std::abs(current),
                        parameters_.switching.frequency_hz);
                } else {
                    const LegGates gates =
                        enabled ? leg_gates(d, carrier, parameters_.switching)
                                : LegGates{};
                    const LegResult leg = evaluate_leg(
                        gates, current, bus_voltage, fault);
                    result.shoot_through =
                        result.shoot_through || leg.shoot_through;
                    const PoleValue pole = pole_value(
                        leg, current, bus_voltage,
                        parameters_.switch_device, parameters_.diode_device);
                    result.open_circuit =
                        result.open_circuit || pole.open_circuit;
                    result.phase_voltage[k] = pole.pole_voltage;
                    conduction += pole.conduction_loss;
                    bus_ideal += pole.rail * current;
                    if (enabled) {
                        switching += parameters_.switch_device.switching_loss(
                            bus_voltage, std::abs(current),
                            parameters_.switching.frequency_hz);
                    }
                }
            }
            output += result.phase_voltage[k] * current;
        }

        if (result.shoot_through) {
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            result.phase_voltage.assign(n, 0.0);
            return result;
        }
        result.output_power = output;
        result.conduction_loss = conduction;
        result.switching_loss = switching;
        if (std::abs(bus_voltage) > 1.0e-12) {
            result.bus_current = bus_ideal + switching / bus_voltage;
        }
        result.input_power = bus_voltage * result.bus_current;
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const std::size_t n = phase_count();
        std::vector<double> currents(n, 0.0);
        std::vector<double> duties(n, 0.0);
        for (std::size_t k = 0; k < n; ++k) {
            currents[k] = inputs[1 + k];
            duties[k] = inputs[1 + n + k];
        }
        const bool enabled = inputs[1 + 2 * n] >= 0.5;
        const MultiPhaseBridgeResult result =
            evaluate(time_s, inputs[0], currents.data(), duties.data(), enabled);
        outputs.assign(schema().outputs.size(), 0.0);
        for (std::size_t k = 0; k < n; ++k) outputs[k] = result.phase_voltage[k];
        outputs[n] = result.bus_current;
        outputs[n + 1] = result.input_power;
        outputs[n + 2] = result.output_power;
        outputs[n + 3] = result.conduction_loss;
        outputs[n + 4] = result.switching_loss;
        outputs[n + 5] = result.shoot_through ? 1.0 : 0.0;
        outputs[n + 6] = result.open_circuit ? 1.0 : 0.0;
    }

    [[nodiscard]] double minimum_step_s() const noexcept {
        return parameters_.switching.minimum_step_s();
    }

private:
    MultiPhaseBridgeParameters parameters_;
};

}  // namespace controlcore::power
