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

struct InverterParameters {
    BridgeMode mode = BridgeMode::Averaged;
    PwmModulation modulation = PwmModulation::Sinusoidal;
    SwitchingParameters switching;
    SemiconductorParameters switch_device = reference_mosfet();
    SemiconductorParameters diode_device = reference_diode();
    double short_circuit_resistance = 0.01;  // ohm, physical fault path
    ParameterMetadata metadata;

    void validate() const {
        switching.validate();
        switch_device.validate();
        diode_device.validate();
        require_positive(short_circuit_resistance,
                         "inverter short-circuit resistance");
    }
};

struct InverterResult {
    double phase_voltage[3] = {0.0, 0.0, 0.0};  // V, neutral referenced
    double line_voltage_ab = 0.0;               // V
    double line_voltage_bc = 0.0;               // V
    double line_voltage_ca = 0.0;               // V
    double bus_current = 0.0;                   // A
    double input_power = 0.0;                   // W
    double output_power = 0.0;                  // W
    double conduction_loss = 0.0;               // W
    double switching_loss = 0.0;                // W
    bool enabled = false;
    bool shoot_through = false;
    bool modulation_saturated = false;
    bool phase_open_circuit = false;
    bool branch_short = false;
};

class ThreePhaseInverterModel final : public sim::PhysicalModel {
public:
    explicit ThreePhaseInverterModel(InverterParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const InverterParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"three_phase_inverter",
                {},
                {{"bus_voltage", "V"},
                 {"phase_a_current", "A"},
                 {"phase_b_current", "A"},
                 {"phase_c_current", "A"},
                 {"modulation_index", "1"},
                 {"electrical_angle", "rad"},
                 {"enable", "1"}},
                {{"phase_a_voltage", "V"},
                 {"phase_b_voltage", "V"},
                 {"phase_c_voltage", "V"},
                 {"line_ab_voltage", "V"},
                 {"line_bc_voltage", "V"},
                 {"line_ca_voltage", "V"},
                 {"bus_current", "A"},
                 {"input_power", "W"},
                 {"output_power", "W"},
                 {"conduction_loss", "W"},
                 {"switching_loss", "W"},
                 {"modulation_saturated", "1"},
                 {"shoot_through", "1"},
                 {"phase_open_circuit", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(7, 0.0);
        inputs[6] = 1.0;
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] InverterResult evaluate(
        double time_s, double bus_voltage, const double* phase_current,
        double modulation_index, double electrical_angle, bool enabled,
        const LegFaultState* faults = nullptr) const {
        InverterResult result;
        result.enabled = enabled;
        const ThreePhaseDuty duty =
            three_phase_duty(modulation_index, electrical_angle,
                             parameters_.modulation);
        result.modulation_saturated = duty.saturated;
        const double currents[3] = {phase_current[0], phase_current[1],
                                    phase_current[2]};

        if (parameters_.mode == BridgeMode::Averaged) {
            if (!enabled) {
                // All gates off: each phase freewheels through its diode to
                // the corresponding rail. The floating star subtracts the
                // neutral of the three pole voltages; without it the phase
                // voltages do not sum to zero.
                double pole_voltage[3] = {0.0, 0.0, 0.0};
                double loss = 0.0;
                for (int k = 0; k < 3; ++k) {
                    const double drop = std::abs(
                        parameters_.diode_device.conduction_voltage(currents[k]));
                    if (currents[k] > 0.0) {
                        pole_voltage[k] = -drop;
                    } else if (currents[k] < 0.0) {
                        pole_voltage[k] = bus_voltage + drop;
                    }
                    loss += std::abs(currents[k]) * drop;
                }
                const double neutral =
                    (pole_voltage[0] + pole_voltage[1] + pole_voltage[2]) / 3.0;
                double output = 0.0;
                for (int k = 0; k < 3; ++k) {
                    result.phase_voltage[k] = pole_voltage[k] - neutral;
                    output += result.phase_voltage[k] * currents[k];
                }
                result.conduction_loss = loss;
                result.output_power = output;
                result.bus_current = std::abs(bus_voltage) > 1.0e-12
                                         ? (output + loss) / bus_voltage
                                         : 0.0;
                result.input_power = bus_voltage * result.bus_current;
                result.line_voltage_ab =
                    result.phase_voltage[0] - result.phase_voltage[1];
                result.line_voltage_bc =
                    result.phase_voltage[1] - result.phase_voltage[2];
                result.line_voltage_ca =
                    result.phase_voltage[2] - result.phase_voltage[0];
                return result;
            }

            const double d[3] = {duty.a, duty.b, duty.c};
            double pole[3] = {0.0, 0.0, 0.0};
            double drop[3] = {0.0, 0.0, 0.0};
            for (int k = 0; k < 3; ++k) {
                const double effective = effective_duty(
                    d[k], currents[k], parameters_.switching);
                pole[k] = effective * bus_voltage;
                // The six-switch inverter drives the complementary low-side
                // switch; the averaged model therefore uses switch drops on
                // both fractions. Antiparallel diodes are used during dead
                // time and in the explicit model.
                const double active_drop = std::abs(
                    parameters_.switch_device.conduction_voltage(currents[k]));
                drop[k] = effective * active_drop +
                          (1.0 - effective) * active_drop;
            }
            const double neutral = (pole[0] + pole[1] + pole[2]) / 3.0;
            double output = 0.0;
            double conduction = 0.0;
            double switching = 0.0;
            for (int k = 0; k < 3; ++k) {
                result.phase_voltage[k] = pole[k] - neutral -
                                          sign_of(currents[k]) * drop[k];
                output += result.phase_voltage[k] * currents[k];
                conduction += std::abs(currents[k]) * drop[k];
                switching += parameters_.switch_device.switching_loss(
                    bus_voltage, std::abs(currents[k]),
                    parameters_.switching.frequency_hz);
                switching += parameters_.diode_device.switching_loss(
                    bus_voltage, std::abs(currents[k]),
                    parameters_.switching.frequency_hz);
            }
            result.output_power = output;
            result.conduction_loss = conduction;
            result.switching_loss = switching;
            if (std::abs(bus_voltage) > 1.0e-12) {
                result.bus_current =
                    (output + conduction + switching) / bus_voltage;
            }
            result.input_power = bus_voltage * result.bus_current;
            result.line_voltage_ab =
                result.phase_voltage[0] - result.phase_voltage[1];
            result.line_voltage_bc =
                result.phase_voltage[1] - result.phase_voltage[2];
            result.line_voltage_ca =
                result.phase_voltage[2] - result.phase_voltage[0];
            return result;
        }

        const double carrier =
            triangle_carrier(time_s, parameters_.switching.frequency_hz);
        const ThreePhaseGates gates =
            enabled ? three_phase_gates(duty, carrier, parameters_.switching)
                    : ThreePhaseGates{};
        const LegGates leg_gates[3] = {gates.a, gates.b, gates.c};
        LegFaultState local_faults[3];
        for (int k = 0; k < 3; ++k) {
            if (faults != nullptr) local_faults[k] = faults[k];
        }
        PoleValue pole[3];
        for (int k = 0; k < 3; ++k) {
            const LegResult leg = evaluate_leg(leg_gates[k], currents[k],
                                               bus_voltage, local_faults[k]);
            pole[k] = pole_value(leg, currents[k], bus_voltage,
                                 parameters_.switch_device,
                                 parameters_.diode_device);
            result.shoot_through = result.shoot_through || leg.shoot_through;
            result.phase_open_circuit =
                result.phase_open_circuit || leg.open_circuit;
        }
        if (result.shoot_through) {
            result.bus_current =
                bus_voltage / parameters_.short_circuit_resistance;
            result.conduction_loss =
                bus_voltage * bus_voltage /
                parameters_.short_circuit_resistance;
            result.input_power = bus_voltage * result.bus_current;
            return result;
        }
        const double neutral =
            (pole[0].pole_voltage + pole[1].pole_voltage +
             pole[2].pole_voltage) /
            3.0;
        double output = 0.0;
        double conduction = 0.0;
        double switching = 0.0;
        for (int k = 0; k < 3; ++k) {
            result.phase_voltage[k] = pole[k].pole_voltage - neutral;
            output += result.phase_voltage[k] * currents[k];
            conduction += pole[k].conduction_loss;
            if (enabled) {
                switching += parameters_.switch_device.switching_loss(
                    bus_voltage, std::abs(currents[k]),
                    parameters_.switching.frequency_hz);
                switching += parameters_.diode_device.switching_loss(
                    bus_voltage, std::abs(currents[k]),
                    parameters_.switching.frequency_hz);
            }
        }
        result.output_power = output;
        result.conduction_loss = conduction;
        result.switching_loss = switching;
        if (std::abs(bus_voltage) > 1.0e-12) {
            result.bus_current =
                (output + conduction + switching) / bus_voltage;
        }
        result.input_power = bus_voltage * result.bus_current;
        result.line_voltage_ab =
            result.phase_voltage[0] - result.phase_voltage[1];
        result.line_voltage_bc =
            result.phase_voltage[1] - result.phase_voltage[2];
        result.line_voltage_ca =
            result.phase_voltage[2] - result.phase_voltage[0];
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const double currents[3] = {inputs[1], inputs[2], inputs[3]};
        const InverterResult result =
            evaluate(time_s, inputs[0], currents, inputs[4], inputs[5],
                     inputs[6] >= 0.5);
        outputs.assign(14, 0.0);
        outputs[0] = result.phase_voltage[0];
        outputs[1] = result.phase_voltage[1];
        outputs[2] = result.phase_voltage[2];
        outputs[3] = result.line_voltage_ab;
        outputs[4] = result.line_voltage_bc;
        outputs[5] = result.line_voltage_ca;
        outputs[6] = result.bus_current;
        outputs[7] = result.input_power;
        outputs[8] = result.output_power;
        outputs[9] = result.conduction_loss;
        outputs[10] = result.switching_loss;
        outputs[11] = result.modulation_saturated ? 1.0 : 0.0;
        outputs[12] = result.shoot_through ? 1.0 : 0.0;
        outputs[13] = result.phase_open_circuit ? 1.0 : 0.0;
    }

    [[nodiscard]] double minimum_step_s() const noexcept {
        return parameters_.switching.minimum_step_s();
    }

private:
    InverterParameters parameters_;
};

}  // namespace controlcore::power
