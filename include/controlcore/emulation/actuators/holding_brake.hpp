#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::emulation {

struct HoldingBrakeParameters {
    double nominal_torque = 1.0;       // N m
    double engage_time_s = 0.05;       // s
    double release_time_s = 0.03;      // s
    double supply_voltage = 24.0;      // V
    double minimum_supply_voltage = 18.0;  // V
    double coil_resistance = 100.0;    // ohm
    bool fail_safe_engaged = true;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(nominal_torque, "brake nominal torque");
        require_positive(engage_time_s, "brake engage time");
        require_positive(release_time_s, "brake release time");
        require_nonnegative(supply_voltage, "brake supply voltage");
        require_nonnegative(minimum_supply_voltage,
                            "brake minimum supply voltage");
        require_positive(coil_resistance, "brake coil resistance");
    }
};

struct HoldingBrakeResult {
    double applied_torque = 0.0;    // N m, signed opposing motion
    double torque_magnitude = 0.0;  // N m
    double coil_current = 0.0;      // A
    bool engaged = false;
    bool released = false;
    bool valid = true;
    bool fault = false;
    bool stuck = false;
};

class HoldingBrakeModel final : public sim::PhysicalModel {
public:
    explicit HoldingBrakeModel(HoldingBrakeParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const HoldingBrakeParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"holding_brake",
                {{"torque_magnitude", "N m"}},
                {{"command", "1"},
                 {"supply_voltage", "V"},
                 {"shaft_speed", "rad/s"}},
                {{"applied_torque", "N m"},
                 {"torque_magnitude", "N m"},
                 {"coil_current", "A"},
                 {"engaged", "1"},
                 {"released", "1"},
                 {"valid", "1"},
                 {"fault", "1"},
                 {"stuck", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, parameters_.nominal_torque);
        inputs.assign(3, 0.0);
        inputs[1] = parameters_.supply_voltage;
        inputs[2] = 0.0;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "brake state");
        require_size(inputs.size(), 3, "brake inputs");
        require_size(derivative.size(), 1, "brake derivative");
        const Target target = compute_target(time_s, inputs[0], inputs[1]);
        const double tau = target.magnitude > state[0]
                               ? parameters_.engage_time_s
                               : parameters_.release_time_s;
        derivative[0] = (target.magnitude - state[0]) / tau;
    }

    [[nodiscard]] HoldingBrakeResult evaluate(double time_s,
                                              double torque_magnitude,
                                              double command,
                                              double supply_voltage,
                                              double shaft_speed,
                                              double external_torque = 0.0) const {
        HoldingBrakeResult result;
        const Target target =
            compute_target(time_s, command, supply_voltage);
        result.fault = target.fault;
        result.stuck = target.stuck;
        result.torque_magnitude = std::max(0.0, torque_magnitude);
        if (std::abs(shaft_speed) > 1.0e-9) {
            result.applied_torque =
                result.torque_magnitude * sign_of(shaft_speed);
        } else {
            // Static hold: with no motion the brake supplies the torque
            // needed to oppose the external load, bounded by its rating.
            result.applied_torque = std::clamp(
                -external_torque, -result.torque_magnitude,
                result.torque_magnitude);
        }
        result.engaged = result.torque_magnitude >
                         0.5 * parameters_.nominal_torque;
        result.released = result.torque_magnitude <
                          0.05 * parameters_.nominal_torque;
        const bool open = parameters_.faults.active(
            EmulationFaultType::BrakeCoilOpen, time_s);
        const bool powered =
            supply_voltage >= parameters_.minimum_supply_voltage;
        result.coil_current =
            (!open && powered && command >= 0.5)
                ? std::max(0.0, supply_voltage) /
                      parameters_.coil_resistance
                : 0.0;
        result.valid = !result.fault;
        return result;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const HoldingBrakeResult result =
            evaluate(time_s, state[0], inputs[0], inputs[1], inputs[2]);
        outputs.assign(8, 0.0);
        outputs[0] = result.applied_torque;
        outputs[1] = result.torque_magnitude;
        outputs[2] = result.coil_current;
        outputs[3] = result.engaged ? 1.0 : 0.0;
        outputs[4] = result.released ? 1.0 : 0.0;
        outputs[5] = result.valid ? 1.0 : 0.0;
        outputs[6] = result.fault ? 1.0 : 0.0;
        outputs[7] = result.stuck ? 1.0 : 0.0;
    }

private:
    struct Target {
        double magnitude = 0.0;
        bool fault = false;
        bool stuck = false;
    };

    [[nodiscard]] Target compute_target(double time_s, double command,
                                        double supply_voltage) const {
        Target target;
        if (parameters_.faults.active(
                EmulationFaultType::BrakeStuckEngaged, time_s)) {
            target.magnitude = parameters_.nominal_torque;
            target.fault = true;
            target.stuck = true;
            return target;
        }
        if (parameters_.faults.active(
                EmulationFaultType::BrakeStuckReleased, time_s)) {
            target.magnitude = 0.0;
            target.fault = true;
            target.stuck = true;
            return target;
        }
        const bool open = parameters_.faults.active(
            EmulationFaultType::BrakeCoilOpen, time_s);
        const bool shorted = parameters_.faults.active(
            EmulationFaultType::BrakeCoilShort, time_s);
        target.fault = open || shorted;
        const bool released = command >= 0.5;
        const bool powered = supply_voltage >=
                             parameters_.minimum_supply_voltage;
        if (open) {
            target.magnitude =
                parameters_.fail_safe_engaged ? parameters_.nominal_torque
                                              : 0.0;
        } else if (shorted) {
            target.magnitude = parameters_.nominal_torque;
        } else if (released && powered) {
            target.magnitude = 0.0;
        } else if (!powered) {
            target.magnitude =
                parameters_.fail_safe_engaged ? parameters_.nominal_torque
                                              : 0.0;
        } else {
            target.magnitude = parameters_.nominal_torque;
        }
        return target;
    }

    HoldingBrakeParameters parameters_;
};

[[nodiscard]] inline HoldingBrakeParameters reference_holding_brake() {
    HoldingBrakeParameters p;
    p.nominal_torque = 0.55;
    p.engage_time_s = 0.02;
    p.release_time_s = 0.02;
    p.supply_voltage = 24.0;
    p.minimum_supply_voltage = 18.0;
    p.coil_resistance = 100.0;
    p.fail_safe_engaged = true;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 holding brake reference",
                  "Virtual actuator; not a hardware specification"};
    return p;
}

}  // namespace controlcore::emulation
