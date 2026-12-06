#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/motors/mechanical/mechanical.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::emulation {

// Reuses the approved B7 load law (constant, linear, quadratic and position
// dependent terms) through an adapter. No second load formula is introduced.
struct MechanicalLoadParameters {
    double constant_torque = 0.0;          // N m
    double linear_coefficient = 0.0;       // N m s/rad
    double quadratic_coefficient = 0.0;    // N m s^2/rad^2
    double position_amplitude = 0.0;       // N m
    double position_frequency = 1.0;       // rad/rad
    double position_phase = 0.0;           // rad
    double gear_ratio = 1.0;               // motor rad / load rad
    double stiction_epsilon = 1.0e-3;      // rad/s, numerical
    double jam_torque = 100.0;             // N m, physical fault
    double stuck_torque = 0.0;             // N m, physical fault
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_nonnegative(constant_torque, "load constant torque");
        require_nonnegative(linear_coefficient, "load linear coefficient");
        require_nonnegative(quadratic_coefficient,
                            "load quadratic coefficient");
        require_nonnegative(position_amplitude, "load position amplitude");
        require_finite(position_frequency, "load position frequency");
        require_finite(position_phase, "load position phase");
        require_positive(gear_ratio, "load gear ratio");
        require_positive(stiction_epsilon, "load stiction epsilon");
        require_nonnegative(jam_torque, "load jam torque");
        require_nonnegative(stuck_torque, "load stuck torque");
    }

    [[nodiscard]] motors::MechanicalParameters to_mechanical() const {
        motors::MechanicalParameters p;
        p.rotor_inertia = 1.0;
        p.load_inertia = 0.0;
        p.gear_ratio = gear_ratio;
        p.viscous_friction = 0.0;
        p.dry_friction = 0.0;
        p.stiction_epsilon = stiction_epsilon;
        p.constant_load_torque = constant_torque;
        p.linear_load_coefficient = linear_coefficient;
        p.quadratic_load_coefficient = quadratic_coefficient;
        p.position_load_amplitude = position_amplitude;
        p.position_load_frequency = position_frequency;
        p.position_load_phase = position_phase;
        p.external_torque = 0.0;
        p.validate();
        return p;
    }
};

struct MechanicalLoadResult {
    double torque = 0.0;  // N m, signed resisting torque
    bool jammed = false;
    bool lost = false;
    bool stuck = false;
    bool valid = true;
    bool fault = false;
};

class MechanicalLoadModel final : public sim::PhysicalModel {
public:
    explicit MechanicalLoadModel(MechanicalLoadParameters parameters)
        : parameters_(std::move(parameters)), law_(parameters_.to_mechanical()) {
        parameters_.validate();
    }

    [[nodiscard]] const MechanicalLoadParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"mechanical_load",
                {},
                {{"shaft_speed", "rad/s"}, {"shaft_position", "rad"}},
                {{"load_torque", "N m"},
                 {"jammed", "1"},
                 {"lost", "1"},
                 {"stuck", "1"},
                 {"valid", "1"},
                 {"fault", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(2, 0.0);
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] MechanicalLoadResult evaluate(double time_s, double speed,
                                                double position) const {
        MechanicalLoadResult result;
        const bool jammed = parameters_.faults.active(
            EmulationFaultType::LoadJam, time_s);
        const bool lost = parameters_.faults.active(
            EmulationFaultType::LoadLossOfLoad, time_s);
        const bool stuck = parameters_.faults.active(
            EmulationFaultType::LoadStuck, time_s);
        result.jammed = jammed;
        result.lost = lost;
        result.stuck = stuck;
        result.fault = jammed || lost || stuck;
        result.valid = !result.fault;
        if (jammed) {
            result.torque = parameters_.jam_torque * sign_of(speed);
        } else if (stuck) {
            result.torque = parameters_.stuck_torque * sign_of(speed);
        } else if (lost) {
            result.torque = 0.0;
        } else {
            result.torque = law_.resisting_torque(speed, position);
        }
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const MechanicalLoadResult result =
            evaluate(time_s, inputs[0], inputs[1]);
        outputs.assign(6, 0.0);
        outputs[0] = result.torque;
        outputs[1] = result.jammed ? 1.0 : 0.0;
        outputs[2] = result.lost ? 1.0 : 0.0;
        outputs[3] = result.stuck ? 1.0 : 0.0;
        outputs[4] = result.valid ? 1.0 : 0.0;
        outputs[5] = result.fault ? 1.0 : 0.0;
    }

private:
    MechanicalLoadParameters parameters_;
    motors::MechanicalParameters law_;
};

[[nodiscard]] inline MechanicalLoadParameters reference_fan_load() {
    MechanicalLoadParameters p;
    p.constant_torque = 0.05;
    p.linear_coefficient = 1.0e-4;
    p.quadratic_coefficient = 1.0e-6;
    p.jam_torque = 1.0;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 fan/pump load reference",
                  "Virtual load; not an industrial limit"};
    return p;
}

}  // namespace controlcore::emulation
