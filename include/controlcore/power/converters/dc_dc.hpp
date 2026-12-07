#pragma once

#include "controlcore/power/common/modulation.hpp"
#include "controlcore/power/common/parameters.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::power {

enum class DcDcTopology { Buck, Boost, BuckBoost, Bidirectional };
enum class DcDcMode { Averaged, Explicit };

struct DcDcParameters {
    DcDcTopology topology = DcDcTopology::Buck;
    DcDcMode mode = DcDcMode::Averaged;
    double inductance = 0.0;           // H
    double inductor_resistance = 0.0;  // ohm
    SemiconductorParameters switch_device = reference_ideal_switch();
    SemiconductorParameters freewheel_device = reference_ideal_switch();
    SwitchingParameters switching;
    bool synchronous = false;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(inductance, "DC-DC inductance");
        require_nonnegative(inductor_resistance, "DC-DC inductor resistance");
        switch_device.validate();
        freewheel_device.validate();
        switching.validate();
        if (topology == DcDcTopology::Bidirectional) {
            require_condition(synchronous,
                              "bidirectional converter must be synchronous");
        }
    }

    [[nodiscard]] const SemiconductorParameters& freewheel(bool enabled) const
        noexcept {
        return (enabled && synchronous) ? switch_device : freewheel_device;
    }
};

struct DcDcResult {
    double input_current = 0.0;   // A
    double output_current = 0.0;  // A
    double inductor_current = 0.0;  // A
    double input_power = 0.0;     // W
    double output_power = 0.0;    // W
    double conduction_loss = 0.0; // W
    double switching_loss = 0.0;  // W
    bool continuous_conduction = false;
    bool enabled = false;
};

class DcDcConverterModel final : public sim::PhysicalModel {
public:
    explicit DcDcConverterModel(DcDcParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const DcDcParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"dc_dc_converter",
                {{"inductor_current", "A"}},
                {{"input_voltage", "V"},
                 {"output_voltage", "V"},
                 {"control", "1"},
                 {"enable", "1"}},
                {{"input_current", "A"},
                 {"output_current", "A"},
                 {"inductor_current", "A"},
                 {"input_power", "W"},
                 {"output_power", "W"},
                 {"conduction_loss", "W"},
                 {"switching_loss", "W"},
                 {"continuous_conduction", "1"},
                 {"enabled", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, 0.0);
        inputs.assign(4, 0.0);
        inputs[3] = 1.0;
    }

    void derivative(double, const sim::State& state, const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "DC-DC state");
        require_size(inputs.size(), 4, "DC-DC inputs");
        require_size(derivative.size(), 1, "DC-DC derivative");
        derivative[0] = current_derivative(state[0], inputs[0], inputs[1],
                                           inputs[2], inputs[3] >= 0.5);
    }

    void outputs(double, const sim::State& state, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const DcDcResult result = evaluate(state[0], inputs[0], inputs[1],
                                           inputs[2], inputs[3] >= 0.5);
        outputs.assign(9, 0.0);
        outputs[0] = result.input_current;
        outputs[1] = result.output_current;
        outputs[2] = result.inductor_current;
        outputs[3] = result.input_power;
        outputs[4] = result.output_power;
        outputs[5] = result.conduction_loss;
        outputs[6] = result.switching_loss;
        outputs[7] = result.continuous_conduction ? 1.0 : 0.0;
        outputs[8] = result.enabled ? 1.0 : 0.0;
    }

    [[nodiscard]] double duty(double control, bool enabled) const noexcept {
        if (!enabled) return 0.0;
        return std::clamp(control, 0.0, 1.0);
    }

    [[nodiscard]] double conduction_drop(double current, double d,
                                         bool enabled) const noexcept {
        const double magnitude = std::abs(current);
        const double rd = parameters_.freewheel(enabled).on_resistance;
        const double vd = parameters_.freewheel(enabled).forward_voltage;
        const double rs = parameters_.switch_device.on_resistance;
        const double vs = parameters_.switch_device.forward_voltage;
        double drop = parameters_.inductor_resistance * magnitude;
        drop += d * (rs * magnitude + vs) +
                (1.0 - d) * (rd * magnitude + vd);
        return drop;
    }

    [[nodiscard]] double current_derivative(double current, double input_voltage,
                                            double output_voltage, double control,
                                            bool enabled) const noexcept {
        const double d = duty(control, enabled);
        const double drop = sign_of(current) * conduction_drop(current, d, enabled);
        double derivative = 0.0;
        switch (parameters_.topology) {
            case DcDcTopology::Buck:
                derivative = (d * input_voltage - output_voltage - drop) /
                             parameters_.inductance;
                break;
            case DcDcTopology::Boost:
                derivative = (input_voltage - (1.0 - d) * output_voltage - drop) /
                             parameters_.inductance;
                break;
            case DcDcTopology::BuckBoost:
            case DcDcTopology::Bidirectional:
                derivative = (d * input_voltage -
                              (1.0 - d) * output_voltage - drop) /
                             parameters_.inductance;
                break;
        }
        const bool freewheel_synchronous = enabled && parameters_.synchronous;
        if (!freewheel_synchronous && current <= 0.0 && derivative < 0.0) {
            derivative = 0.0;  // discontinuous conduction: current cannot reverse
        }
        return derivative;
    }

    [[nodiscard]] double switching_loss(double current, double input_voltage,
                                        double output_voltage) const noexcept {
        const double frequency = parameters_.switching.frequency_hz;
        const double magnitude = std::abs(current);
        const auto& freewheel = parameters_.freewheel_device;
        switch (parameters_.topology) {
            case DcDcTopology::Buck: {
                // In a buck the freewheeling device blocks the input voltage
                // while the main switch is on. In synchronous mode the
                // freewheel is the low-side MOSFET, not the diode.
                const auto& low_side = parameters_.synchronous
                                           ? parameters_.switch_device
                                           : parameters_.freewheel_device;
                return parameters_.switch_device.switching_loss(
                           input_voltage, magnitude, frequency) +
                       low_side.switching_loss(input_voltage, magnitude,
                                               frequency);
            }
            case DcDcTopology::Boost:
                return parameters_.switch_device.switching_loss(
                           output_voltage, magnitude, frequency) +
                       freewheel.switching_loss(output_voltage, magnitude,
                                                frequency);
            case DcDcTopology::BuckBoost:
            case DcDcTopology::Bidirectional: {
                const double blocking = std::abs(input_voltage) +
                                        std::abs(output_voltage);
                return parameters_.switch_device.switching_loss(
                           blocking, magnitude, frequency) +
                       freewheel.switching_loss(blocking, magnitude, frequency);
            }
        }
        return 0.0;
    }

    [[nodiscard]] DcDcResult evaluate(double current, double input_voltage,
                                      double output_voltage, double control,
                                      bool enabled) const noexcept {
        DcDcResult result;
        result.enabled = enabled;
        const double d = duty(control, enabled);
        double derivative = current_derivative(current, input_voltage,
                                                output_voltage, control, enabled);
        double effective_current = current;
        if (!(enabled && parameters_.synchronous) && current < 0.0) {
            effective_current = 0.0;
            result.continuous_conduction = false;
        } else if (!(enabled && parameters_.synchronous) && current <= 0.0 &&
                   derivative <= 0.0) {
            effective_current = 0.0;
            derivative = 0.0;
            result.continuous_conduction = false;
        } else {
            result.continuous_conduction = true;
        }
        result.inductor_current = effective_current;
        result.conduction_loss =
            std::abs(effective_current) *
            conduction_drop(effective_current, d, enabled);
        result.switching_loss =
            enabled ? switching_loss(effective_current, input_voltage,
                                     output_voltage)
                    : 0.0;

        switch (parameters_.topology) {
            case DcDcTopology::Buck:
                result.output_current = effective_current;
                result.input_current = d * effective_current;
                break;
            case DcDcTopology::Boost:
                result.input_current = effective_current;
                result.output_current = (1.0 - d) * effective_current;
                break;
            case DcDcTopology::BuckBoost:
            case DcDcTopology::Bidirectional:
                result.input_current = d * effective_current;
                result.output_current = (1.0 - d) * effective_current;
                break;
        }
        if (std::abs(input_voltage) > 1.0e-12) {
            result.input_current += result.switching_loss / input_voltage;
        }
        result.input_power = input_voltage * result.input_current;
        result.output_power = output_voltage * result.output_current;
        return result;
    }

    [[nodiscard]] double minimum_step_s() const noexcept {
        return parameters_.switching.minimum_step_s();
    }

    [[nodiscard]] bool explicit_switching() const noexcept {
        return parameters_.mode == DcDcMode::Explicit;
    }

private:
    DcDcParameters parameters_;
};

}  // namespace controlcore::power
