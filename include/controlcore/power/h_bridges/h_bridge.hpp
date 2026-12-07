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
#include <utility>

namespace controlcore::power {

struct BridgeParameters {
    BridgeMode mode = BridgeMode::Averaged;
    BridgeModulation modulation = BridgeModulation::Unipolar;
    SwitchingParameters switching;
    SemiconductorParameters switch_device = reference_mosfet();
    SemiconductorParameters diode_device = reference_diode();
    bool synchronous = false;
    double short_circuit_resistance = 0.01;  // ohm, physical fault path
    ParameterMetadata metadata;

    void validate() const {
        switching.validate();
        switch_device.validate();
        diode_device.validate();
        require_positive(short_circuit_resistance,
                         "bridge short-circuit resistance");
    }

    [[nodiscard]] const SemiconductorParameters& freewheel_device() const
        noexcept {
        return synchronous ? switch_device : diode_device;
    }
};

struct BridgeResult {
    double output_voltage = 0.0;   // V
    double bus_current = 0.0;      // A
    double input_power = 0.0;      // W
    double output_power = 0.0;     // W
    double conduction_loss = 0.0;  // W
    double switching_loss = 0.0;   // W
    bool enabled = false;
    bool freewheeling = false;
    bool shoot_through = false;
    bool open_circuit = false;
};

class HBridgeModel final : public sim::PhysicalModel {
public:
    explicit HBridgeModel(BridgeParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const BridgeParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"h_bridge",
                {},
                {{"bus_voltage", "V"},
                 {"load_current", "A"},
                 {"duty", "1"},
                 {"enable", "1"}},
                {{"output_voltage", "V"},
                 {"bus_current", "A"},
                 {"input_power", "W"},
                 {"output_power", "W"},
                 {"conduction_loss", "W"},
                 {"switching_loss", "W"},
                 {"freewheeling", "1"},
                 {"shoot_through", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(4, 0.0);
        inputs[3] = 1.0;
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] double switching_loss(double current, double bus_voltage,
                                        bool enabled) const noexcept {
        if (!enabled) return 0.0;
        const double magnitude = std::abs(current);
        const double frequency = parameters_.switching.frequency_hz;
        const double legs = parameters_.modulation == BridgeModulation::Unipolar
                                ? 1.0
                                : 2.0;
        double loss = legs * parameters_.switch_device.switching_loss(
                                 bus_voltage, magnitude, frequency);
        if (!parameters_.synchronous) {
            loss += parameters_.diode_device.switching_loss(
                bus_voltage, magnitude, frequency);
        }
        return loss;
    }

    [[nodiscard]] BridgeResult evaluate(
        double time_s, double bus_voltage, double load_current, double duty,
        bool enabled, const LegFaultState& fault_a = {},
        const LegFaultState& fault_b = {}) const {
        BridgeResult result;
        result.enabled = enabled;
        result.freewheeling = !enabled;
        const double d = std::clamp(duty, 0.0, 1.0);
        const bool shoot_a = fault_a.shorted_high_switch &&
                             fault_a.shorted_low_switch;
        const bool shoot_b = fault_b.shorted_high_switch &&
                             fault_b.shorted_low_switch;
        if (shoot_a || shoot_b) {
            result.shoot_through = true;
            result.output_voltage = 0.0;
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }

        if (parameters_.mode == BridgeMode::Averaged) {
            const double dead_fraction =
                parameters_.switching.frequency_hz *
                parameters_.switching.dead_time_s;
            const double switching_legs =
                parameters_.modulation == BridgeModulation::Unipolar ? 1.0
                                                                     : 2.0;
            const double d_eff =
                enabled
                    ? std::clamp(d - sign_of(load_current) * dead_fraction *
                                             switching_legs / 2.0,
                                 0.0, 1.0)
                    : 0.5;
            if (!enabled) {
                // All gates off: the load current freewheels through the
                // antiparallel diodes. For positive load current the return
                // path forces terminal A low and terminal B high, so the
                // bridge output is -(Vbus + 2Vd), not merely -2Vd, and the
                // energy is returned to the DC bus.
                const double drop = 2.0 * std::abs(
                    parameters_.diode_device.conduction_voltage(load_current));
                result.output_voltage =
                    -sign_of(load_current) * (bus_voltage + drop);
                result.conduction_loss = std::abs(load_current) * drop;
                result.output_power = result.output_voltage * load_current;
                result.bus_current =
                    std::abs(bus_voltage) > 1.0e-12
                        ? (result.output_power + result.conduction_loss) /
                              bus_voltage
                        : 0.0;
                return result;
            }
            const double differential = 2.0 * d_eff - 1.0;
            const double active_fraction =
                parameters_.modulation == BridgeModulation::Bipolar
                    ? 1.0
                    : std::clamp(std::abs(differential), 0.0, 1.0);
            const auto& freewheel = parameters_.freewheel_device();
            const double active_drop = std::abs(
                parameters_.switch_device.conduction_voltage(load_current));
            const double free_drop =
                std::abs(freewheel.conduction_voltage(load_current));
            const double drop =
                2.0 * (active_fraction * active_drop +
                       (1.0 - active_fraction) * free_drop);
            result.output_voltage =
                std::clamp(differential, -1.0, 1.0) * bus_voltage -
                sign_of(load_current) * drop;
            result.conduction_loss = std::abs(load_current) * drop;
            result.switching_loss =
                switching_loss(load_current, bus_voltage, enabled);
            result.output_power = result.output_voltage * load_current;
            if (std::abs(bus_voltage) > 1.0e-12) {
                result.bus_current =
                    (result.output_power + result.conduction_loss +
                     result.switching_loss) /
                    bus_voltage;
            }
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }

        // Explicit switching: ideal rails plus device forward drops.
        const double u = 2.0 * d - 1.0;
        LegGates gates_a;
        LegGates gates_b;
        if (enabled) {
            const double carrier = triangle_carrier(
                time_s, parameters_.switching.frequency_hz);
            if (parameters_.modulation == BridgeModulation::Bipolar) {
                gates_a = leg_gates(d, carrier, parameters_.switching);
                gates_b = leg_gates(1.0 - d, carrier, parameters_.switching);
            } else if (u >= 0.0) {
                gates_a = leg_gates(u, carrier, parameters_.switching);
                gates_b = leg_gates(0.0, carrier, parameters_.switching);
            } else {
                gates_a = leg_gates(0.0, carrier, parameters_.switching);
                gates_b = leg_gates(-u, carrier, parameters_.switching);
            }
        }
        const LegResult leg_a =
            evaluate_leg(gates_a, load_current, bus_voltage, fault_a);
        // The load current flows from leg A to leg B: the current seen by
        // leg B is the negative of the load current.
        const LegResult leg_b =
            evaluate_leg(gates_b, -load_current, bus_voltage, fault_b);
        result.shoot_through = leg_a.shoot_through || leg_b.shoot_through;
        if (result.shoot_through) {
            result.output_voltage = 0.0;
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }
        const PoleValue a =
            pole_value(leg_a, load_current, bus_voltage,
                       parameters_.switch_device, parameters_.diode_device);
        const PoleValue b =
            pole_value(leg_b, -load_current, bus_voltage,
                       parameters_.switch_device, parameters_.diode_device);
        result.open_circuit = a.open_circuit || b.open_circuit;
        result.output_voltage = a.pole_voltage - b.pole_voltage;
        result.conduction_loss = a.conduction_loss + b.conduction_loss;
        result.switching_loss =
            switching_loss(load_current, bus_voltage, enabled);
        result.output_power = result.output_voltage * load_current;
        if (std::abs(bus_voltage) > 1.0e-12) {
            result.bus_current = (a.rail - b.rail) * load_current +
                                 result.switching_loss / bus_voltage;
        }
        result.input_power = bus_voltage * result.bus_current;
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const BridgeResult result =
            evaluate(time_s, inputs[0], inputs[1], inputs[2], inputs[3] >= 0.5);
        outputs.assign(8, 0.0);
        outputs[0] = result.output_voltage;
        outputs[1] = result.bus_current;
        outputs[2] = result.input_power;
        outputs[3] = result.output_power;
        outputs[4] = result.conduction_loss;
        outputs[5] = result.switching_loss;
        outputs[6] = result.freewheeling ? 1.0 : 0.0;
        outputs[7] = result.shoot_through ? 1.0 : 0.0;
    }

    [[nodiscard]] double minimum_step_s() const noexcept {
        return parameters_.switching.minimum_step_s();
    }

private:
    BridgeParameters parameters_;
};

class HalfBridgeModel final : public sim::PhysicalModel {
public:
    explicit HalfBridgeModel(BridgeParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const BridgeParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"half_bridge",
                {},
                {{"bus_voltage", "V"},
                 {"load_current", "A"},
                 {"duty", "1"},
                 {"enable", "1"}},
                {{"output_voltage", "V"},
                 {"bus_current", "A"},
                 {"input_power", "W"},
                 {"output_power", "W"},
                 {"conduction_loss", "W"},
                 {"switching_loss", "W"},
                 {"freewheeling", "1"},
                 {"shoot_through", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(4, 0.0);
        inputs[3] = 1.0;
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] BridgeResult evaluate(
        double time_s, double bus_voltage, double load_current, double duty,
        bool enabled, const LegFaultState& fault = {}) const {
        BridgeResult result;
        result.enabled = enabled;
        result.freewheeling = !enabled;
        const double d = std::clamp(duty, 0.0, 1.0);
        if (fault.shorted_high_switch && fault.shorted_low_switch) {
            result.shoot_through = true;
            result.output_voltage = 0.0;
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }
        if (parameters_.mode == BridgeMode::Averaged) {
            if (!enabled) {
                const double drop = std::abs(
                    parameters_.diode_device.conduction_voltage(load_current));
                result.output_voltage = -sign_of(load_current) * drop;
                result.conduction_loss = std::abs(load_current) * drop;
                result.output_power = result.output_voltage * load_current;
                return result;
            }
            const double d_eff = effective_duty(
                d, load_current, parameters_.switching);
            const auto& freewheel = parameters_.freewheel_device();
            const double active_drop = std::abs(
                parameters_.switch_device.conduction_voltage(load_current));
            const double free_drop =
                std::abs(freewheel.conduction_voltage(load_current));
            const double drop =
                d_eff * active_drop + (1.0 - d_eff) * free_drop;
            result.output_voltage = d_eff * bus_voltage -
                                    sign_of(load_current) * drop;
            result.conduction_loss = std::abs(load_current) * drop;
            result.switching_loss =
                enabled ? parameters_.switch_device.switching_loss(
                              bus_voltage, std::abs(load_current),
                              parameters_.switching.frequency_hz) +
                              (parameters_.synchronous
                                   ? 0.0
                                   : parameters_.diode_device.switching_loss(
                                         bus_voltage, std::abs(load_current),
                                         parameters_.switching.frequency_hz))
                        : 0.0;
            result.output_power = result.output_voltage * load_current;
            if (std::abs(bus_voltage) > 1.0e-12) {
                result.bus_current =
                    (result.output_power + result.conduction_loss +
                     result.switching_loss) /
                    bus_voltage;
            }
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }

        const double carrier =
            triangle_carrier(time_s, parameters_.switching.frequency_hz);
        const LegGates gates =
            enabled ? leg_gates(d, carrier, parameters_.switching) : LegGates{};
        const LegResult leg =
            evaluate_leg(gates, load_current, bus_voltage, fault);
        result.shoot_through = leg.shoot_through;
        if (result.shoot_through) {
            result.output_voltage = 0.0;
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }
        const PoleValue pole =
            pole_value(leg, load_current, bus_voltage,
                       parameters_.switch_device, parameters_.diode_device);
        result.open_circuit = pole.open_circuit;
        result.output_voltage = pole.pole_voltage;
        result.conduction_loss = pole.conduction_loss;
        result.switching_loss =
            enabled ? parameters_.switch_device.switching_loss(
                          bus_voltage, std::abs(load_current),
                          parameters_.switching.frequency_hz)
                    : 0.0;
        result.output_power = result.output_voltage * load_current;
        if (std::abs(bus_voltage) > 1.0e-12) {
            result.bus_current = pole.rail * load_current +
                                 result.switching_loss / bus_voltage;
        }
        result.input_power = bus_voltage * result.bus_current;
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const BridgeResult result =
            evaluate(time_s, inputs[0], inputs[1], inputs[2], inputs[3] >= 0.5);
        outputs.assign(8, 0.0);
        outputs[0] = result.output_voltage;
        outputs[1] = result.bus_current;
        outputs[2] = result.input_power;
        outputs[3] = result.output_power;
        outputs[4] = result.conduction_loss;
        outputs[5] = result.switching_loss;
        outputs[6] = result.freewheeling ? 1.0 : 0.0;
        outputs[7] = result.shoot_through ? 1.0 : 0.0;
    }

    [[nodiscard]] double minimum_step_s() const noexcept {
        return parameters_.switching.minimum_step_s();
    }

private:
    BridgeParameters parameters_;
};

}  // namespace controlcore::power
