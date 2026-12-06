#pragma once

#include "controlcore/power/common/parameters.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::power {

enum class RectifierTopology {
    SinglePhaseHalfWave,
    SinglePhaseFullWave,
    ThreePhaseSixPulse
};

enum class RectifierMode { Averaged, Explicit };

struct RectifierParameters {
    RectifierTopology topology = RectifierTopology::ThreePhaseSixPulse;
    RectifierMode mode = RectifierMode::Averaged;
    SemiconductorParameters diode = reference_diode();
    double source_peak_voltage = 0.0;   // V, phase peak; averaged mode
    double source_frequency_hz = 50.0;  // Hz, ripple estimate
    double source_resistance = 0.0;     // ohm per phase
    double bus_capacitance = 0.0;       // F, only for ripple estimate
    double firing_angle_rad = 0.0;      // rad, controlled averaged rectifier
    bool controlled = false;
    ParameterMetadata metadata;

    void validate() const {
        diode.validate();
        require_positive(source_frequency_hz, "rectifier source frequency");
        require_nonnegative(source_resistance, "rectifier source resistance");
        require_nonnegative(bus_capacitance, "rectifier bus capacitance");
        require_finite(firing_angle_rad, "rectifier firing angle");
        require_condition(firing_angle_rad >= 0.0 &&
                              firing_angle_rad <= kPi,
                          "firing angle must be in [0, pi]");
        if (mode == RectifierMode::Averaged) {
            require_positive(source_peak_voltage,
                             "rectifier source peak voltage");
            const int n = diode_count();
            const double source_paths =
                topology == RectifierTopology::ThreePhaseSixPulse ? 2.0 : 1.0;
            const double equivalent =
                source_resistance * source_paths +
                static_cast<double>(n) * diode.on_resistance;
            require_condition(
                equivalent > 0.0,
                "averaged rectifier requires a non-zero equivalent "
                "resistance");
        }
        require_condition(!(controlled && mode == RectifierMode::Explicit),
                          "explicit controlled rectification is not implemented; "
                          "use the averaged model");
    }

    [[nodiscard]] int diode_count() const noexcept {
        return topology == RectifierTopology::SinglePhaseHalfWave ? 1 : 2;
    }

    [[nodiscard]] double ripple_frequency() const noexcept {
        switch (topology) {
            case RectifierTopology::SinglePhaseHalfWave:
                return source_frequency_hz;
            case RectifierTopology::SinglePhaseFullWave:
                return 2.0 * source_frequency_hz;
            case RectifierTopology::ThreePhaseSixPulse:
                return 6.0 * source_frequency_hz;
        }
        return source_frequency_hz;
    }
};

struct RectifierResult {
    double dc_current = 0.0;       // A
    double input_power = 0.0;      // W
    double output_power = 0.0;     // W
    double conduction_loss = 0.0;  // W, diode losses
    double source_loss = 0.0;      // W, internal source resistance
    double ripple_voltage_estimate = 0.0;  // V
    bool conducting = false;
    double phase_current[3] = {0.0, 0.0, 0.0};  // A, source-side
    double phase_current_rms[3] = {0.0, 0.0, 0.0};  // A, averaged estimate
};

class RectifierModel final : public sim::PhysicalModel {
public:
    explicit RectifierModel(RectifierParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const RectifierParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] bool three_phase() const noexcept {
        return parameters_.topology == RectifierTopology::ThreePhaseSixPulse;
    }

    [[nodiscard]] bool averaged() const noexcept {
        return parameters_.mode == RectifierMode::Averaged;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "rectifier";
        if (three_phase()) {
            result.inputs = {{"phase_a_voltage", "V"},
                             {"phase_b_voltage", "V"},
                             {"phase_c_voltage", "V"},
                             {"dc_voltage", "V"}};
        } else {
            result.inputs = {{"source_voltage", "V"}, {"dc_voltage", "V"}};
        }
        result.outputs = {{"dc_current", "A"},
                          {"input_power", "W"},
                          {"output_power", "W"},
                          {"conduction_loss", "W"},
                          {"source_loss", "W"},
                          {"ripple_voltage_estimate", "V"},
                          {"conducting", "1"}};
        if (three_phase()) {
            if (averaged()) {
                result.outputs.push_back({"phase_a_current_rms", "A"});
                result.outputs.push_back({"phase_b_current_rms", "A"});
                result.outputs.push_back({"phase_c_current_rms", "A"});
            } else {
                result.outputs.push_back({"phase_a_current", "A"});
                result.outputs.push_back({"phase_b_current", "A"});
                result.outputs.push_back({"phase_c_current", "A"});
            }
        } else if (averaged()) {
            result.outputs.push_back({"source_current_rms", "A"});
        } else {
            result.outputs.push_back({"source_current", "A"});
        }
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] double average_open_circuit_voltage() const noexcept {
        const double vpk = parameters_.source_peak_voltage;
        const double alpha = parameters_.firing_angle_rad;
        switch (parameters_.topology) {
            case RectifierTopology::SinglePhaseHalfWave:
                return parameters_.controlled
                           ? vpk / (2.0 * kPi) * (1.0 + std::cos(alpha))
                           : vpk / kPi;
            case RectifierTopology::SinglePhaseFullWave:
                return parameters_.controlled
                           ? 2.0 * vpk / kPi * std::cos(alpha)
                           : 2.0 * vpk / kPi;
            case RectifierTopology::ThreePhaseSixPulse:
                return parameters_.controlled
                           ? 3.0 * std::sqrt(3.0) * vpk / kPi * std::cos(alpha)
                           : 3.0 * std::sqrt(3.0) * vpk / kPi;
        }
        return 0.0;
    }

    [[nodiscard]] double ripple_estimate(double dc_current) const noexcept {
        if (parameters_.bus_capacitance <= 0.0) return 0.0;
        return std::abs(dc_current) /
               (parameters_.ripple_frequency() * parameters_.bus_capacitance);
    }

    [[nodiscard]] RectifierResult evaluate(double time_s,
                                           const double* source_voltage,
                                           std::size_t phase_count,
                                           double dc_voltage) const {
        (void)time_s;
        RectifierResult result;
        const int n_diodes = parameters_.diode_count();
        const double rd = parameters_.diode.on_resistance;
        const double vf = parameters_.diode.forward_voltage;
        const double rs = parameters_.source_resistance;

        if (averaged()) {
            const double voc = average_open_circuit_voltage();
            const double source_paths =
                three_phase() ? 2.0 : 1.0;
            const double r_eq =
                rs * source_paths + static_cast<double>(n_diodes) * rd;
            const double v_drop = static_cast<double>(n_diodes) * vf;
            const double available = voc - v_drop - dc_voltage;
            result.dc_current = available > 0.0 ? available / r_eq : 0.0;
            result.conducting = result.dc_current > 0.0;
            result.input_power = voc * result.dc_current;
            result.output_power = dc_voltage * result.dc_current;
            result.source_loss = rs * source_paths * result.dc_current *
                                 result.dc_current;
            result.conduction_loss =
                static_cast<double>(n_diodes) *
                (rd * result.dc_current * result.dc_current +
                 vf * result.dc_current);
            result.ripple_voltage_estimate = ripple_estimate(result.dc_current);
            const double vrms = parameters_.source_peak_voltage / std::sqrt(2.0);
            if (vrms > 0.0) {
                if (phase_count == 3) {
                    const double per_phase = result.input_power / (3.0 * vrms);
                    result.phase_current_rms[0] = per_phase;
                    result.phase_current_rms[1] = per_phase;
                    result.phase_current_rms[2] = per_phase;
                } else {
                    result.phase_current_rms[0] = result.input_power / vrms;
                }
            }
            return result;
        }

        // Explicit diode rectifier. Source voltages are open-circuit voltages;
        // source resistance is included here and is not commutation-limited.
        if (phase_count == 1) {
            const double v = source_voltage[0];
            const double threshold =
                parameters_.topology == RectifierTopology::SinglePhaseHalfWave
                    ? dc_voltage + vf
                    : dc_voltage + static_cast<double>(n_diodes) * vf;
            const double driving =
                parameters_.topology == RectifierTopology::SinglePhaseHalfWave
                    ? v
                    : std::abs(v);
            const double total_r =
                rs + static_cast<double>(n_diodes) * rd;
            if (driving > threshold && total_r > 0.0) {
                result.dc_current = (driving - threshold) / total_r;
                result.conducting = true;
            }
            const double source_current =
                parameters_.topology == RectifierTopology::SinglePhaseHalfWave
                    ? result.dc_current
                    : result.dc_current * sign_of(v);
            result.phase_current[0] = source_current;
            result.input_power = v * source_current;
            result.output_power = dc_voltage * result.dc_current;
            result.source_loss = rs * source_current * source_current;
            result.conduction_loss =
                parameters_.diode.conduction_loss(result.dc_current) *
                static_cast<double>(n_diodes);
            return result;
        }

        // Three-phase six-pulse: the most positive and most negative phase
        // conduct through one diode each. Commutation inductance is not
        // represented; the source resistance limits the current.
        int high = 0;
        int low = 0;
        for (int k = 1; k < 3; ++k) {
            if (source_voltage[k] > source_voltage[high]) high = k;
            if (source_voltage[k] < source_voltage[low]) low = k;
        }
        if (high == low) return result;
        const double line_voltage = source_voltage[high] - source_voltage[low];
        const double threshold = dc_voltage + 2.0 * vf;
        const double total_r = 2.0 * rs + 2.0 * rd;
        if (line_voltage > threshold && total_r > 0.0) {
            result.dc_current = (line_voltage - threshold) / total_r;
            result.conducting = true;
            result.phase_current[high] = result.dc_current;
            result.phase_current[low] = -result.dc_current;
        }
        double input_power = 0.0;
        double source_loss = 0.0;
        for (int k = 0; k < 3; ++k) {
            input_power += source_voltage[k] * result.phase_current[k];
            source_loss += rs * result.phase_current[k] * result.phase_current[k];
        }
        result.input_power = input_power;
        result.output_power = dc_voltage * result.dc_current;
        result.source_loss = source_loss;
        result.conduction_loss =
            2.0 * parameters_.diode.conduction_loss(result.dc_current);
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const std::size_t offset = three_phase() ? 3u : 1u;
        double voltages[3] = {inputs[0], 0.0, 0.0};
        if (three_phase()) {
            voltages[1] = inputs[1];
            voltages[2] = inputs[2];
        }
        const double dc_voltage = inputs[offset];
        const RectifierResult result =
            evaluate(time_s, voltages, three_phase() ? 3u : 1u, dc_voltage);
        outputs.assign(schema().outputs.size(), 0.0);
        outputs[0] = result.dc_current;
        outputs[1] = result.input_power;
        outputs[2] = result.output_power;
        outputs[3] = result.conduction_loss;
        outputs[4] = result.source_loss;
        outputs[5] = result.ripple_voltage_estimate;
        outputs[6] = result.conducting ? 1.0 : 0.0;
        if (three_phase()) {
            if (averaged()) {
                outputs[7] = result.phase_current_rms[0];
                outputs[8] = result.phase_current_rms[1];
                outputs[9] = result.phase_current_rms[2];
            } else {
                outputs[7] = result.phase_current[0];
                outputs[8] = result.phase_current[1];
                outputs[9] = result.phase_current[2];
            }
        } else {
            outputs[7] = averaged() ? result.phase_current_rms[0]
                                    : result.phase_current[0];
        }
    }

private:
    RectifierParameters parameters_;
};

}  // namespace controlcore::power
