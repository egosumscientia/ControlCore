#pragma once

#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/emulation/loads/electrical_load.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::emulation {

struct DcBusLoadConfig {
    power::DcLinkParameters link;
    ElectricalLoadParameters load;
    double simulation_step_s = 0.0;
    ParameterMetadata metadata;
};

// B8 DC link fed by an external current and loaded by a B9 electrical load.
// The algebraic link/load loop is solved deterministically before integration.
class DcBusLoadModel final : public sim::PhysicalModel {
public:
    explicit DcBusLoadModel(DcBusLoadConfig config)
        : config_(std::move(config)),
          link_(config_.link),
          load_(config_.load) {
        if (!(config_.simulation_step_s > 0.0)) {
            throw std::invalid_argument("DC bus load requires the step");
        }
        const double resistance =
            config_.link.esr() + config_.load.minimum_resistance();
        const double tau = resistance * config_.link.capacitance();
        require_condition(
            config_.simulation_step_s <= tau / 5.0,
            "simulation step does not resolve the link/load dynamics");
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"dc_bus_load",
                {{"capacitor_voltage", "V"}},
                {{"input_current", "A"}, {"bleed_enable", "1"}},
                {{"bus_voltage", "V"},
                 {"load_current", "A"},
                 {"load_power", "W"},
                 {"stored_energy", "J"},
                 {"esr_loss", "W"},
                 {"bleed_loss", "W"},
                 {"overvoltage", "1"},
                 {"undervoltage", "1"},
                 {"load_valid", "1"},
                 {"load_overload", "1"},
                 {"load_overvoltage", "1"},
                 {"load_open", "1"},
                 {"load_short", "1"},
                 {"load_fault", "1"},
                 {"energy_residual_rate", "W"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, config_.link.initial_voltage);
        inputs.assign(2, 0.0);
        inputs[1] = 1.0;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "DC bus load state");
        require_size(inputs.size(), 2, "DC bus load inputs");
        require_size(derivative.size(), 1, "DC bus load derivative");
        const Computation computation = compute(time_s, state, inputs);
        derivative[0] = computation.link.capacitor_current /
                        config_.link.capacitance();
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const Computation computation = compute(time_s, state, inputs);
        outputs.assign(15, 0.0);
        outputs[0] = computation.link.terminal_voltage;
        outputs[1] = computation.load.current;
        outputs[2] = computation.load.power;
        outputs[3] = computation.link.stored_energy;
        outputs[4] = computation.link.esr_loss;
        outputs[5] = computation.link.bleed_loss;
        outputs[6] = computation.link.overvoltage ? 1.0 : 0.0;
        outputs[7] = computation.link.undervoltage ? 1.0 : 0.0;
        outputs[8] = computation.load.valid ? 1.0 : 0.0;
        outputs[9] = computation.load.overload ? 1.0 : 0.0;
        outputs[10] = computation.load.overvoltage ? 1.0 : 0.0;
        outputs[11] = computation.load.open ? 1.0 : 0.0;
        outputs[12] = computation.load.shorted ? 1.0 : 0.0;
        outputs[13] = computation.load.fault ? 1.0 : 0.0;
        outputs[14] = computation.energy_residual_rate;
    }

private:
    struct Computation {
        power::DcLinkResult link;
        ElectricalLoadResult load;
        double energy_residual_rate = 0.0;
    };

    [[nodiscard]] Computation compute(double time_s, const sim::State& state,
                                      const sim::Inputs& inputs) const {
        Computation result;
        const double capacitor_voltage = state[0];
        const bool bleed = inputs[1] >= 0.5;
        double terminal = capacitor_voltage;
        // Damped fixed point. The undamped map can have eigenvalue -1 for a
        // short (R=ESR), so plain iteration alternates 24 V <-> 0 V. Averaging
        // consecutive iterates has eigenvalue 0 there and remains contractive
        // for the other load modes.
        for (int iteration = 0; iteration < 50; ++iteration) {
            result.load = load_.evaluate(time_s, terminal);
            result.link = link_.evaluate(capacitor_voltage, inputs[0],
                                         result.load.current, bleed);
            const double next = 0.5 * terminal + 0.5 * result.link.terminal_voltage;
            const double tolerance = 1.0e-12 * std::max(1.0, std::abs(next));
            if (std::abs(next - terminal) <= tolerance) {
                terminal = next;
                break;
            }
            terminal = next;
        }
        result.load = load_.evaluate(time_s, terminal);
        result.link = link_.evaluate(capacitor_voltage, inputs[0],
                                     result.load.current, bleed);
        const double stored_rate =
            capacitor_voltage * result.link.capacitor_current;
        result.energy_residual_rate =
            result.link.input_power - result.link.output_power - stored_rate -
            result.link.esr_loss - result.link.bleed_loss;
        return result;
    }

    DcBusLoadConfig config_;
    power::DcLinkModel link_;
    ElectricalLoadModel load_;
};

}  // namespace controlcore::emulation
