#pragma once

#include "controlcore/power/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::power {

struct DcLinkParameters {
    // Cell values and bank arrangement. Effective C = C_cell * P / S and
    // effective ESR = ESR_cell * S / P.
    double cell_capacitance = 0.0;  // F
    double cell_esr = 0.0;          // ohm
    int series_cells = 1;
    int parallel_cells = 1;
    double bleed_resistance = kInfiniteCurrent;  // ohm, across terminals
    double initial_voltage = 0.0;                 // V
    double overvoltage_threshold = kInfiniteCurrent;  // V
    double undervoltage_threshold = 0.0;              // V
    ParameterMetadata metadata;

    [[nodiscard]] double capacitance() const noexcept {
        return cell_capacitance * static_cast<double>(parallel_cells) /
               static_cast<double>(series_cells);
    }

    [[nodiscard]] double esr() const noexcept {
        return cell_esr * static_cast<double>(series_cells) /
               static_cast<double>(parallel_cells);
    }

    void validate() const {
        require_positive(cell_capacitance, "DC-link cell capacitance");
        require_nonnegative(cell_esr, "DC-link cell ESR");
        require_condition(series_cells >= 1, "series_cells must be at least 1");
        require_condition(parallel_cells >= 1,
                          "parallel_cells must be at least 1");
        require_condition(bleed_resistance > 0.0,
                          "DC-link bleed resistance must be positive");
        require_finite(initial_voltage, "DC-link initial voltage");
        require_condition(overvoltage_threshold > undervoltage_threshold,
                          "DC-link voltage thresholds are inconsistent");
    }
};

struct DcLinkResult {
    double terminal_voltage = 0.0;   // V
    double capacitor_voltage = 0.0;  // V
    double capacitor_current = 0.0;  // A
    double bleed_current = 0.0;      // A
    double stored_energy = 0.0;      // J
    double esr_loss = 0.0;           // W
    double bleed_loss = 0.0;         // W
    double input_power = 0.0;        // W
    double output_power = 0.0;       // W
    bool overvoltage = false;
    bool undervoltage = false;
};

// Capacitor bank with ESR and a bleed resistor across the terminals. The bleed
// current is solved algebraically so the instantaneous energy balance is exact:
// P_in - P_out = dE/dt + P_esr + P_bleed.
class DcLinkModel final : public sim::PhysicalModel {
public:
    explicit DcLinkModel(DcLinkParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const DcLinkParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"dc_link",
                {{"capacitor_voltage", "V"}},
                {{"input_current", "A"},
                 {"load_current", "A"},
                 {"bleed_enable", "1"}},
                {{"terminal_voltage", "V"},
                 {"capacitor_voltage", "V"},
                 {"capacitor_current", "A"},
                 {"bleed_current", "A"},
                 {"stored_energy", "J"},
                 {"esr_loss", "W"},
                 {"bleed_loss", "W"},
                 {"input_power", "W"},
                 {"output_power", "W"},
                 {"overvoltage", "1"},
                 {"undervoltage", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, parameters_.initial_voltage);
        inputs.assign(3, 0.0);
        inputs[2] = 1.0;  // bleed enabled by default
    }

    [[nodiscard]] DcLinkResult evaluate(double capacitor_voltage,
                                        double input_current,
                                        double load_current,
                                        bool bleed_enable) const noexcept {
        DcLinkResult result;
        const double c = parameters_.capacitance();
        const double esr = parameters_.esr();
        const double bleed_r = parameters_.bleed_resistance;
        const double net_external = input_current - load_current;

        // Vt = v_c + ESR * (net_external - Vt / R_bleed)
        const double denominator = 1.0 + esr / bleed_r;
        result.capacitor_voltage = capacitor_voltage;
        result.terminal_voltage =
            (capacitor_voltage + esr * net_external) / denominator;
        result.bleed_current =
            bleed_enable ? result.terminal_voltage / bleed_r : 0.0;
        result.capacitor_current =
            net_external - result.bleed_current;
        result.stored_energy = 0.5 * c * capacitor_voltage * capacitor_voltage;
        result.esr_loss = esr * result.capacitor_current *
                          result.capacitor_current;
        result.bleed_loss =
            bleed_enable ? result.terminal_voltage * result.bleed_current : 0.0;
        result.input_power = result.terminal_voltage * input_current;
        result.output_power = result.terminal_voltage * load_current;
        result.overvoltage =
            result.terminal_voltage > parameters_.overvoltage_threshold;
        result.undervoltage =
            result.terminal_voltage < parameters_.undervoltage_threshold;
        return result;
    }

    void derivative(double, const sim::State& state, const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "DC-link state");
        require_size(inputs.size(), 3, "DC-link inputs");
        require_size(derivative.size(), 1, "DC-link derivative");
        const DcLinkResult result =
            evaluate(state[0], inputs[0], inputs[1], inputs[2] >= 0.5);
        derivative[0] = result.capacitor_current / parameters_.capacitance();
    }

    void outputs(double, const sim::State& state, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const DcLinkResult result =
            evaluate(state[0], inputs[0], inputs[1], inputs[2] >= 0.5);
        outputs.assign(11, 0.0);
        outputs[0] = result.terminal_voltage;
        outputs[1] = result.capacitor_voltage;
        outputs[2] = result.capacitor_current;
        outputs[3] = result.bleed_current;
        outputs[4] = result.stored_energy;
        outputs[5] = result.esr_loss;
        outputs[6] = result.bleed_loss;
        outputs[7] = result.input_power;
        outputs[8] = result.output_power;
        outputs[9] = result.overvoltage ? 1.0 : 0.0;
        outputs[10] = result.undervoltage ? 1.0 : 0.0;
    }

    // Exact accumulated balance residual rate, useful to tests and to the
    // composite: input - output - dE/dt - ESR - bleed.
    [[nodiscard]] double balance_residual_rate(double capacitor_voltage,
                                               double input_current,
                                               double load_current,
                                               bool bleed_enable,
                                               double dcapacitor_voltage_dt) const
        noexcept {
        const DcLinkResult result =
            evaluate(capacitor_voltage, input_current, load_current,
                     bleed_enable);
        const double stored_rate =
            parameters_.capacitance() * capacitor_voltage *
            dcapacitor_voltage_dt;
        return result.input_power - result.output_power - stored_rate -
               result.esr_loss - result.bleed_loss;
    }

private:
    DcLinkParameters parameters_;
};

}  // namespace controlcore::power
