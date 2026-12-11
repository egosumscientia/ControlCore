#pragma once

#include "controlcore/power/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace controlcore::power {

// --------------------------------------------------------------------------
// DC source
// --------------------------------------------------------------------------

struct DcSourceParameters {
    double open_circuit_voltage = 0.0;  // V
    double series_resistance = 0.0;     // ohm
    double current_limit = kInfiniteCurrent;  // A
    double foldback_resistance = 0.0;   // ohm, virtual current-limit slope
    ParameterMetadata metadata;

    void validate() const {
        require_finite(open_circuit_voltage, "DC source open-circuit voltage");
        require_nonnegative(series_resistance, "DC source series resistance");
        require_nonnegative(foldback_resistance,
                            "DC source foldback resistance");
        if (std::isfinite(current_limit)) {
            require_positive(current_limit, "DC source current limit");
        }
    }
};

struct DcSourceResult {
    double terminal_voltage = 0.0;  // V
    double output_power = 0.0;      // W
    double source_loss = 0.0;       // W
    bool overloaded = false;
    bool current_limited = false;
    bool enabled = false;
};

// Algebraic Thevenin source. The load current is an input, so the model can be
// used directly by a converter or by an explicit composite. An ideal source is
// the case series_resistance = foldback_resistance = 0.
class DcSourceModel final : public sim::PhysicalModel {
public:
    explicit DcSourceModel(DcSourceParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const DcSourceParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"dc_source",
                {},
                {{"load_current", "A"}, {"enable", "1"}},
                {{"terminal_voltage", "V"},
                 {"output_power", "W"},
                 {"source_loss", "W"},
                 {"overloaded", "1"},
                 {"current_limited", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(2, 0.0);
        inputs[1] = 1.0;  // enabled by default
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] DcSourceResult evaluate(double load_current,
                                          bool enabled) const noexcept {
        DcSourceResult result;
        result.enabled = enabled;
        if (!enabled) return result;

        const double magnitude = std::abs(load_current);
        const bool finite_limit = std::isfinite(parameters_.current_limit);
        const double excess =
            finite_limit ? std::max(0.0, magnitude - parameters_.current_limit)
                         : 0.0;
        result.overloaded = excess > 0.0;
        result.current_limited =
            result.overloaded && parameters_.foldback_resistance > 0.0;
        result.terminal_voltage =
            parameters_.open_circuit_voltage -
            parameters_.series_resistance * load_current -
            sign_of(load_current) * parameters_.foldback_resistance * excess;
        result.source_loss = parameters_.series_resistance * load_current *
                                 load_current +
                             parameters_.foldback_resistance * excess * magnitude;
        result.output_power = result.terminal_voltage * load_current;
        return result;
    }

    void outputs(double, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const DcSourceResult result = evaluate(inputs[0], inputs[1] >= 0.5);
        outputs.assign(5, 0.0);
        outputs[0] = result.terminal_voltage;
        outputs[1] = result.output_power;
        outputs[2] = result.source_loss;
        outputs[3] = result.overloaded ? 1.0 : 0.0;
        outputs[4] = result.current_limited ? 1.0 : 0.0;
    }

private:
    DcSourceParameters parameters_;
};

// --------------------------------------------------------------------------
// AC source
// --------------------------------------------------------------------------

enum class AcSourcePhases { SinglePhase, ThreePhase };

struct VoltageSag {
    double start_s = 0.0;
    double duration_s = 0.0;
    double remaining_fraction = 1.0;  // 0..1

    void validate() const {
        require_nonnegative(start_s, "voltage sag start");
        require_positive(duration_s, "voltage sag duration");
        require_condition(remaining_fraction >= 0.0 && remaining_fraction <= 1.0,
                          "voltage sag fraction must be in [0, 1]");
    }
};

struct AcSourceParameters {
    AcSourcePhases phases = AcSourcePhases::ThreePhase;
    double peak_voltage = 0.0;          // V, phase peak
    double frequency_hz = 50.0;         // Hz
    double initial_phase_rad = 0.0;     // rad
    double series_resistance = 0.0;     // ohm per phase
    double current_limit = kInfiniteCurrent;  // A
    double foldback_resistance = 0.0;   // ohm per phase
    double amplitude_modulation_depth = 0.0;       // 0..1
    double amplitude_modulation_frequency_hz = 0.0;  // Hz
    std::vector<VoltageSag> sags;
    ParameterMetadata metadata;

    void validate() const {
        require_nonnegative(peak_voltage, "AC source peak voltage");
        require_positive(frequency_hz, "AC source frequency");
        require_finite(initial_phase_rad, "AC source initial phase");
        require_nonnegative(series_resistance, "AC source series resistance");
        require_nonnegative(foldback_resistance,
                            "AC source foldback resistance");
        if (std::isfinite(current_limit)) {
            require_positive(current_limit, "AC source current limit");
        }
        require_condition(amplitude_modulation_depth >= 0.0 &&
                              amplitude_modulation_depth <= 1.0,
                          "amplitude modulation depth must be in [0, 1]");
        require_nonnegative(amplitude_modulation_frequency_hz,
                            "amplitude modulation frequency");
        for (const VoltageSag& sag : sags) sag.validate();
    }
};

struct AcSourceResult {
    double phase_a_voltage = 0.0;
    double phase_b_voltage = 0.0;
    double phase_c_voltage = 0.0;
    double open_circuit_a = 0.0;
    double open_circuit_b = 0.0;
    double open_circuit_c = 0.0;
    double amplitude_scale = 1.0;
    double output_power = 0.0;
    double source_loss = 0.0;
    bool overloaded = false;
    bool current_limited = false;
};

class AcSourceModel final : public sim::PhysicalModel {
public:
    explicit AcSourceModel(AcSourceParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const AcSourceParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] bool three_phase() const noexcept {
        return parameters_.phases == AcSourcePhases::ThreePhase;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = three_phase() ? "ac_source_three_phase"
                                    : "ac_source_single_phase";
        if (three_phase()) {
            result.inputs = {{"load_current_a", "A"},
                             {"load_current_b", "A"},
                             {"load_current_c", "A"},
                             {"enable", "1"}};
            result.outputs = {{"phase_a_voltage", "V"},
                              {"phase_b_voltage", "V"},
                              {"phase_c_voltage", "V"},
                              {"open_circuit_a", "V"},
                              {"open_circuit_b", "V"},
                              {"open_circuit_c", "V"},
                              {"amplitude_scale", "1"},
                              {"output_power", "W"},
                              {"source_loss", "W"},
                              {"overloaded", "1"},
                              {"current_limited", "1"}};
        } else {
            result.inputs = {{"load_current", "A"}, {"enable", "1"}};
            result.outputs = {{"terminal_voltage", "V"},
                              {"open_circuit_voltage", "V"},
                              {"amplitude_scale", "1"},
                              {"output_power", "W"},
                              {"source_loss", "W"},
                              {"overloaded", "1"},
                              {"current_limited", "1"}};
        }
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(schema().inputs.size(), 0.0);
        inputs.back() = 1.0;  // enable
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] double amplitude_scale(double time_s) const noexcept {
        double scale = 1.0;
        const double depth = parameters_.amplitude_modulation_depth;
        const double modulation_frequency =
            parameters_.amplitude_modulation_frequency_hz;
        if (depth > 0.0 && modulation_frequency > 0.0) {
            scale += depth * std::sin(kTwoPi * modulation_frequency * time_s);
        }
        for (const VoltageSag& sag : parameters_.sags) {
            const bool active = time_s >= sag.start_s &&
                                time_s < sag.start_s + sag.duration_s;
            if (active) {
                scale = std::min(scale, sag.remaining_fraction);
            }
        }
        return std::max(0.0, scale);
    }

    [[nodiscard]] double open_circuit_phase(double time_s, int phase) const {
        const double theta = kTwoPi * parameters_.frequency_hz * time_s +
                             parameters_.initial_phase_rad -
                             static_cast<double>(phase) * kTwoPi / 3.0;
        return parameters_.peak_voltage * amplitude_scale(time_s) *
               std::cos(theta);
    }

    [[nodiscard]] AcSourceResult evaluate(double time_s,
                                          const double* load_current,
                                          std::size_t count,
                                          bool enabled) const noexcept {
        AcSourceResult result;
        (void)count;
        result.amplitude_scale = amplitude_scale(time_s);
        if (!enabled) return result;

        const int phases = three_phase() ? 3 : 1;
        double open[3] = {0.0, 0.0, 0.0};
        double terminal[3] = {0.0, 0.0, 0.0};
        double excess[3] = {0.0, 0.0, 0.0};
        for (int k = 0; k < phases; ++k) {
            open[k] = open_circuit_phase(time_s, k);
            const double current = load_current[k];
            const double magnitude = std::abs(current);
            const bool finite_limit =
                std::isfinite(parameters_.current_limit);
            excess[k] = finite_limit
                            ? std::max(0.0,
                                       magnitude - parameters_.current_limit)
                            : 0.0;
            result.overloaded = result.overloaded || excess[k] > 0.0;
            terminal[k] = open[k] -
                          parameters_.series_resistance * current -
                          sign_of(current) * parameters_.foldback_resistance *
                              excess[k];
            result.output_power += terminal[k] * current;
            result.source_loss +=
                parameters_.series_resistance * current * current +
                parameters_.foldback_resistance * excess[k] * magnitude;
        }
        result.current_limited =
            result.overloaded && parameters_.foldback_resistance > 0.0;
        if (three_phase()) {
            result.phase_a_voltage = terminal[0];
            result.phase_b_voltage = terminal[1];
            result.phase_c_voltage = terminal[2];
            result.open_circuit_a = open[0];
            result.open_circuit_b = open[1];
            result.open_circuit_c = open[2];
        } else {
            result.phase_a_voltage = terminal[0];
            result.open_circuit_a = open[0];
        }
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const std::size_t phase_count = three_phase() ? 3u : 1u;
        const double currents[3] = {
            inputs[0],
            three_phase() ? inputs[1] : 0.0,
            three_phase() ? inputs[2] : 0.0};
        const AcSourceResult result =
            evaluate(time_s, currents, phase_count, inputs.back() >= 0.5);
        outputs.assign(schema().outputs.size(), 0.0);
        if (three_phase()) {
            outputs[0] = result.phase_a_voltage;
            outputs[1] = result.phase_b_voltage;
            outputs[2] = result.phase_c_voltage;
            outputs[3] = result.open_circuit_a;
            outputs[4] = result.open_circuit_b;
            outputs[5] = result.open_circuit_c;
            outputs[6] = result.amplitude_scale;
            outputs[7] = result.output_power;
            outputs[8] = result.source_loss;
            outputs[9] = result.overloaded ? 1.0 : 0.0;
            outputs[10] = result.current_limited ? 1.0 : 0.0;
        } else {
            outputs[0] = result.phase_a_voltage;
            outputs[1] = result.open_circuit_a;
            outputs[2] = result.amplitude_scale;
            outputs[3] = result.output_power;
            outputs[4] = result.source_loss;
            outputs[5] = result.overloaded ? 1.0 : 0.0;
            outputs[6] = result.current_limited ? 1.0 : 0.0;
        }
    }

private:
    AcSourceParameters parameters_;
};

}  // namespace controlcore::power
