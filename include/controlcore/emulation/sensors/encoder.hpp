#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace controlcore::emulation {

struct EncoderParameters {
    int counts_per_revolution = 4000;
    int initial_count = 0;
    bool invert_direction = false;
    double index_window_counts = 5.0;
    double maximum_speed_rad_s = 400.0;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(counts_per_revolution > 0,
                          "encoder counts_per_revolution must be positive");
        require_condition(index_window_counts > 0.0 &&
                              index_window_counts <=
                                  0.5 * static_cast<double>(
                                            counts_per_revolution),
                          "encoder index window is invalid");
        require_positive(maximum_speed_rad_s, "encoder maximum speed");
    }

    // The index window must be sampled at the maximum speed; otherwise the Z
    // pulse can be skipped. The model never changes the B6 step.
    void validate_step(double step_s) const {
        require_positive(step_s, "simulation step");
        const double counts_per_step =
            step_s * maximum_speed_rad_s *
            static_cast<double>(counts_per_revolution) / kTwoPi;
        require_condition(counts_per_step <= index_window_counts,
                          "simulation step does not resolve the encoder index "
                          "window");
    }
};

struct EncoderResult {
    double count = 0.0;
    double position_rad = 0.0;
    bool channel_a = false;
    bool channel_b = false;
    bool index_pulse = false;
    int direction = 0;
    int quadrature_state = 0;
    bool valid = true;
    bool stuck = false;
    bool fault = false;
};

// Incremental A/B/Z encoder. The count is integrated from shaft speed; the
// quadrature levels and index are sampled outputs, not controller decoding.
class IncrementalEncoderModel final : public sim::PhysicalModel {
public:
    explicit IncrementalEncoderModel(EncoderParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const EncoderParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"incremental_encoder",
                {{"count", "count"}},
                {{"shaft_speed", "rad/s"}},
                {{"count", "count"},
                 {"position_rad", "rad"},
                 {"channel_a", "1"},
                 {"channel_b", "1"},
                 {"index_pulse", "1"},
                 {"direction", "1"},
                 {"quadrature_state", "1"},
                 {"valid", "1"},
                 {"stuck", "1"},
                 {"fault", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, static_cast<double>(parameters_.initial_count));
        inputs.assign(1, 0.0);
    }

    void derivative(double time_s, const sim::State&,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(inputs.size(), 1, "encoder input");
        require_size(derivative.size(), 1, "encoder derivative");
        if (parameters_.faults.active(EmulationFaultType::EncoderDisconnected,
                                      time_s) ||
            parameters_.faults.active(EmulationFaultType::EncoderStuck,
                                      time_s)) {
            derivative[0] = 0.0;
            return;
        }
        const double direction = parameters_.invert_direction ? -1.0 : 1.0;
        derivative[0] = inputs[0] * direction *
                        static_cast<double>(parameters_.counts_per_revolution) /
                        kTwoPi;
    }

    [[nodiscard]] EncoderResult evaluate(double time_s, double shaft_speed,
                                         double count_state) const {
        EncoderResult result;
        const bool disconnected = parameters_.faults.active(
            EmulationFaultType::EncoderDisconnected, time_s);
        const bool stuck = parameters_.faults.active(
            EmulationFaultType::EncoderStuck, time_s);
        const bool loss_a = parameters_.faults.active(
            EmulationFaultType::EncoderLossOfA, time_s);
        const bool loss_b = parameters_.faults.active(
            EmulationFaultType::EncoderLossOfB, time_s);
        const bool index_missing = parameters_.faults.active(
            EmulationFaultType::EncoderIndexMissing, time_s);
        result.fault = disconnected || stuck || loss_a || loss_b ||
                       index_missing;
        result.stuck = stuck;
        result.valid = !(disconnected || stuck || loss_a || loss_b);
        result.count = std::round(count_state);
        result.position_rad =
            result.count * kTwoPi /
            static_cast<double>(parameters_.counts_per_revolution);

        const long long integer_count =
            static_cast<long long>(std::llround(count_state));
        const int quadrature =
            static_cast<int>(((integer_count % 4) + 4) % 4);
        result.quadrature_state = quadrature;
        result.channel_a = quadrature == 1 || quadrature == 2;
        result.channel_b = quadrature == 2 || quadrature == 3;
        if (loss_a) result.channel_a = false;
        if (loss_b) result.channel_b = false;

        double fractional =
            std::fmod(count_state,
                      static_cast<double>(parameters_.counts_per_revolution));
        if (fractional < 0.0) {
            fractional +=
                static_cast<double>(parameters_.counts_per_revolution);
        }
        result.index_pulse =
            !(disconnected || stuck || index_missing) &&
            fractional < parameters_.index_window_counts;

        const double direction = parameters_.invert_direction ? -1.0 : 1.0;
        result.direction =
            (disconnected || stuck)
                ? 0
                : static_cast<int>(sign_of(shaft_speed) * direction);
        return result;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const EncoderResult result =
            evaluate(time_s, inputs[0], state[0]);
        outputs.assign(10, 0.0);
        outputs[0] = result.count;
        outputs[1] = result.position_rad;
        outputs[2] = result.channel_a ? 1.0 : 0.0;
        outputs[3] = result.channel_b ? 1.0 : 0.0;
        outputs[4] = result.index_pulse ? 1.0 : 0.0;
        outputs[5] = static_cast<double>(result.direction);
        outputs[6] = static_cast<double>(result.quadrature_state);
        outputs[7] = result.valid ? 1.0 : 0.0;
        outputs[8] = result.stuck ? 1.0 : 0.0;
        outputs[9] = result.fault ? 1.0 : 0.0;
    }

    [[nodiscard]] double maximum_step_s() const noexcept {
        return parameters_.index_window_counts * kTwoPi /
               (parameters_.maximum_speed_rad_s *
                static_cast<double>(parameters_.counts_per_revolution));
    }

private:
    EncoderParameters parameters_;
};

[[nodiscard]] inline EncoderParameters reference_encoder() {
    EncoderParameters p;
    p.counts_per_revolution = 4000;
    p.initial_count = 0;
    p.index_window_counts = 5.0;
    p.maximum_speed_rad_s = 400.0;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 encoder reference (4000 counts/rev)",
                  "Virtual resolution; base time and decoding belong to B22"};
    return p;
}

}  // namespace controlcore::emulation
