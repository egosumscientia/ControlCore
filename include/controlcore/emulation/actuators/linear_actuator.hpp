#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::emulation {

struct LinearActuatorParameters {
    double stroke = 0.1;             // m
    double maximum_speed = 0.2;      // m/s
    double time_constant_s = 0.05;   // s
    double deadband = 1.0e-4;        // m
    double minimum_supply_voltage = 18.0;  // V
    double force_speed_coefficient = 0.0;  // (m/s)/N
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(stroke, "actuator stroke");
        require_positive(maximum_speed, "actuator maximum speed");
        require_positive(time_constant_s, "actuator time constant");
        require_nonnegative(deadband, "actuator deadband");
        require_nonnegative(minimum_supply_voltage,
                            "actuator minimum supply voltage");
        require_nonnegative(force_speed_coefficient,
                            "actuator force speed coefficient");
    }
};

struct LinearActuatorResult {
    double position = 0.0;  // m
    double velocity = 0.0;  // m/s
    bool at_minimum = false;
    bool at_maximum = false;
    bool valid = true;
    bool fault = false;
    bool stuck = false;
    bool open = false;
    bool shorted = false;
};

class LinearActuatorModel final : public sim::PhysicalModel {
public:
    explicit LinearActuatorModel(LinearActuatorParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const LinearActuatorParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"linear_actuator",
                {{"position", "m"}},
                {{"command", "1"},
                 {"supply_voltage", "V"},
                 {"load_force", "N"}},
                {{"position", "m"},
                 {"velocity", "m/s"},
                 {"at_minimum", "1"},
                 {"at_maximum", "1"},
                 {"valid", "1"},
                 {"fault", "1"},
                 {"stuck", "1"},
                 {"open", "1"},
                 {"short", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, 0.0);
        inputs.assign(3, 0.0);
        inputs[1] = 24.0;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "actuator state");
        require_size(inputs.size(), 3, "actuator inputs");
        require_size(derivative.size(), 1, "actuator derivative");
        derivative[0] = velocity(time_s, state[0], inputs[0], inputs[1],
                                 inputs[2]);
    }

    [[nodiscard]] double velocity(double time_s, double position,
                                  double command, double supply_voltage,
                                  double load_force) const {
        const bool stuck = parameters_.faults.active(
            EmulationFaultType::ActuatorStuck, time_s);
        const bool open = parameters_.faults.active(
            EmulationFaultType::ActuatorOpen, time_s);
        const bool shorted = parameters_.faults.active(
            EmulationFaultType::ActuatorShort, time_s);
        if (stuck || open) return 0.0;
        if (shorted) {
            return position < parameters_.stroke
                       ? parameters_.maximum_speed
                       : 0.0;
        }
        if (supply_voltage < parameters_.minimum_supply_voltage) return 0.0;
        double max_speed = parameters_.maximum_speed;
        double degraded = 0.0;
        if (parameters_.faults.active(EmulationFaultType::ActuatorDegraded,
                                      time_s, &degraded)) {
            max_speed *= std::clamp(1.0 - degraded, 0.0, 1.0);
        }
        const double target =
            std::clamp(command, 0.0, 1.0) * parameters_.stroke;
        const double error = target - position;
        double result = 0.0;
        if (std::abs(error) > parameters_.deadband) {
            result = std::clamp(error / parameters_.time_constant_s,
                                -max_speed, max_speed);
        }
        result -= parameters_.force_speed_coefficient * load_force;
        result = std::clamp(result, -max_speed, max_speed);
        if ((position <= 0.0 && result < 0.0) ||
            (position >= parameters_.stroke && result > 0.0)) {
            result = 0.0;
        }
        return result;
    }

    [[nodiscard]] LinearActuatorResult evaluate(
        double time_s, double position, double command, double supply_voltage,
        double load_force) const {
        LinearActuatorResult result;
        result.position = position;
        result.velocity =
            velocity(time_s, position, command, supply_voltage, load_force);
        result.at_minimum = position <= 0.0;
        result.at_maximum = position >= parameters_.stroke;
        result.stuck = parameters_.faults.active(
            EmulationFaultType::ActuatorStuck, time_s);
        result.open = parameters_.faults.active(
            EmulationFaultType::ActuatorOpen, time_s);
        result.shorted = parameters_.faults.active(
            EmulationFaultType::ActuatorShort, time_s);
        result.fault = result.stuck || result.open || result.shorted ||
                       parameters_.faults.active(
                           EmulationFaultType::ActuatorDegraded, time_s);
        result.valid = !result.fault;
        return result;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const LinearActuatorResult result =
            evaluate(time_s, state[0], inputs[0], inputs[1], inputs[2]);
        outputs.assign(9, 0.0);
        outputs[0] = result.position;
        outputs[1] = result.velocity;
        outputs[2] = result.at_minimum ? 1.0 : 0.0;
        outputs[3] = result.at_maximum ? 1.0 : 0.0;
        outputs[4] = result.valid ? 1.0 : 0.0;
        outputs[5] = result.fault ? 1.0 : 0.0;
        outputs[6] = result.stuck ? 1.0 : 0.0;
        outputs[7] = result.open ? 1.0 : 0.0;
        outputs[8] = result.shorted ? 1.0 : 0.0;
    }

private:
    LinearActuatorParameters parameters_;
};

[[nodiscard]] inline LinearActuatorParameters reference_linear_actuator() {
    LinearActuatorParameters p;
    p.stroke = 0.1;
    p.maximum_speed = 0.2;
    p.time_constant_s = 0.05;
    p.minimum_supply_voltage = 18.0;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 linear actuator reference",
                  "Virtual actuator; not a hardware specification"};
    return p;
}

}  // namespace controlcore::emulation
