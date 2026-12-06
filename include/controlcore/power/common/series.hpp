#pragma once

#include "controlcore/sim/physical_model.hpp"
#include "parameters.hpp"

#include <cstddef>
#include <utility>

namespace controlcore::power {

// Reusable two-terminal elements. They make source impedance, DC-link ESL and
// precharge explicit instead of hiding them inside unrelated models.

struct SeriesInductanceParameters {
    double inductance = 0.0;        // H
    double series_resistance = 0.0; // ohm
    double initial_current = 0.0;   // A
    ParameterMetadata metadata;

    void validate() const {
        require_positive(inductance, "series inductance");
        require_nonnegative(series_resistance, "series inductance resistance");
        require_finite(initial_current, "series inductance initial current");
    }
};

class SeriesInductanceModel final : public sim::PhysicalModel {
public:
    explicit SeriesInductanceModel(SeriesInductanceParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const SeriesInductanceParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"series_inductance",
                {{"current", "A"}},
                {{"voltage_left", "V"}, {"voltage_right", "V"}},
                {{"current", "A"},
                 {"voltage_drop", "V"},
                 {"stored_energy", "J"},
                 {"resistive_loss", "W"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, parameters_.initial_current);
        inputs.assign(2, 0.0);
    }

    void derivative(double, const sim::State& state, const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "series inductance state");
        require_size(inputs.size(), 2, "series inductance inputs");
        require_size(derivative.size(), 1, "series inductance derivative");
        const double voltage = inputs[0] - inputs[1] -
                               parameters_.series_resistance * state[0];
        derivative[0] = voltage / parameters_.inductance;
    }

    void outputs(double, const sim::State& state, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const double current = state[0];
        const double resistance = parameters_.series_resistance;
        outputs.assign(4, 0.0);
        outputs[0] = current;
        outputs[1] = inputs[0] - inputs[1];
        outputs[2] = 0.5 * parameters_.inductance * current * current;
        outputs[3] = resistance * current * current;
    }

    [[nodiscard]] double stored_energy(double current) const noexcept {
        return 0.5 * parameters_.inductance * current * current;
    }

private:
    SeriesInductanceParameters parameters_;
};

struct SeriesResistanceParameters {
    double resistance = 0.0;          // ohm, active value
    double bypass_resistance = 1.0e-3;  // ohm, virtual contact resistance
    ParameterMetadata metadata;

    void validate() const {
        require_positive(resistance, "series resistance");
        require_positive(bypass_resistance, "series bypass resistance");
    }
};

// Precharge resistor with a bypass contactor. The bypass is represented by a
// small, explicitly virtual resistance so the element never becomes a singular
// ideal short.
class SeriesResistanceModel final : public sim::PhysicalModel {
public:
    explicit SeriesResistanceModel(SeriesResistanceParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const SeriesResistanceParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"series_resistance",
                {},
                {{"voltage_difference", "V"}, {"bypass", "1"}},
                {{"current", "A"},
                 {"voltage_drop", "V"},
                 {"power_loss", "W"},
                 {"bypassed", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(2, 0.0);
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] double resistance(bool bypass) const noexcept {
        return bypass ? parameters_.bypass_resistance : parameters_.resistance;
    }

    void outputs(double, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const bool bypass = inputs[1] >= 0.5;
        const double r = resistance(bypass);
        const double current = inputs[0] / r;
        outputs.assign(4, 0.0);
        outputs[0] = current;
        outputs[1] = inputs[0];
        outputs[2] = current * current * r;
        outputs[3] = bypass ? 1.0 : 0.0;
    }

private:
    SeriesResistanceParameters parameters_;
};

}  // namespace controlcore::power
