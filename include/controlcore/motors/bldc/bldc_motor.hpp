#pragma once

#include "../../sim/physical_model.hpp"
#include "../common/constants.hpp"
#include "../common/losses.hpp"
#include "../common/parameter_source.hpp"
#include "../common/transforms.hpp"
#include "../common/validation.hpp"
#include "../mechanical/mechanical.hpp"
#include "../thermal/thermal.hpp"

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace controlcore::motors {

struct BldcParameters {
    double phase_resistance = 0.0;       // ohm
    double phase_inductance = 0.0;       // H
    double mutual_inductance = 0.0;      // H
    double back_emf_constant = 0.0;      // V/(rad/s), flat-top value
    double torque_constant = 0.0;        // N m/A, flat-top value
    int pole_pairs = 1;
    double reference_temperature = 293.15;  // K
    double copper_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;   // W/(rad/s)
    double iron_loss_eddy = 0.0;         // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(phase_resistance, "phase_resistance");
        require_positive(phase_inductance, "phase_inductance");
        require_nonnegative(mutual_inductance, "mutual_inductance");
        require_condition(phase_inductance > mutual_inductance,
                          "phase_inductance must exceed mutual_inductance");
        require_positive(back_emf_constant, "back_emf_constant");
        require_positive(torque_constant, "torque_constant");
        require_condition(pole_pairs > 0, "pole_pairs must be positive");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(copper_temperature_coefficient,
                            "copper_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 2,
                          "BLDC model requires exactly two thermal nodes");
    }
};

// M02: three-phase BLDC electromagnetic model. Phase voltages are inputs;
// six-step commutation belongs to a controller, not to this physical model.
class BldcMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit BldcMotorModel(BldcParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const BldcParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        controlcore::sim::ModelSchema result;
        result.name = "bldc_motor";
        result.states = {{"phase_a_current", "A"},
                         {"phase_b_current", "A"},
                         {"rotor_speed", "rad/s"},
                         {"rotor_angle", "rad"},
                         {"winding_temperature", "K"},
                         {"frame_temperature", "K"}};
        result.inputs = {{"phase_a_voltage", "V"},
                         {"phase_b_voltage", "V"},
                         {"phase_c_voltage", "V"},
                         {"external_load_torque", "N m"}};
        result.outputs = {{"phase_a_current", "A"},
                          {"phase_b_current", "A"},
                          {"phase_c_current", "A"},
                          {"rotor_speed", "rad/s"},
                          {"rotor_speed", "rpm"},
                          {"electromagnetic_torque", "N m"},
                          {"electrical_power", "W"},
                          {"mechanical_power", "W"},
                          {"winding_temperature", "K"},
                          {"frame_temperature", "K"}};
        return result;
    }

    void initialize(controlcore::sim::State& state,
                    controlcore::sim::Inputs& inputs) const override {
        state.assign(schema().states.size(), 0.0);
        state[4] = parameters_.thermal.initial_temperature[0];
        state[5] = parameters_.thermal.initial_temperature[1];
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        require_size(state.size(), 6, "state");
        require_size(inputs.size(), 4, "inputs");
        require_size(derivative.size(), 6, "derivative");

        const double ia = state[0];
        const double ib = state[1];
        const double ic = -ia - ib;
        const double omega = state[2];
        const double theta = state[3];
        const double winding_temperature = state[4];
        const double theta_e = parameters_.pole_pairs * theta;

        double fa, fb, fc;
        bldc_waveforms(theta_e, fa, fb, fc);
        const double ea = parameters_.back_emf_constant * fa * omega;
        const double eb = parameters_.back_emf_constant * fb * omega;
        const double ec = parameters_.back_emf_constant * fc * omega;
        const double neutral =
            (inputs[0] + inputs[1] + inputs[2] - (ea + eb + ec)) / 3.0;
        const double resistance = parameters_.phase_resistance *
            temperature_factor(winding_temperature,
                               parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);
        const double effective_inductance =
            parameters_.phase_inductance - parameters_.mutual_inductance;

        derivative[0] = (inputs[0] - neutral - resistance * ia - ea) /
                        effective_inductance;
        derivative[1] = (inputs[1] - neutral - resistance * ib - eb) /
                        effective_inductance;

        const double torque =
            parameters_.torque_constant * (fa * ia + fb * ib + fc * ic);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(torque - inputs[3], omega, theta,
                                          domega, dtheta);
        derivative[2] = domega;
        derivative[3] = dtheta;

        const double copper = resistance * (ia * ia + ib * ib + ic * ic);
        const double frame_losses =
            iron_loss(parameters_.iron_loss_hysteresis,
                      parameters_.iron_loss_eddy, parameters_.pole_pairs * omega) +
            mechanical_loss(parameters_.mechanical_loss_coefficient, omega);
        const double thermal_losses[2] = {copper, frame_losses};
        parameters_.thermal.derivative(&state[4], thermal_losses, &derivative[4]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const double ia = state[0];
        const double ib = state[1];
        const double ic = -ia - ib;
        const double omega = state[2];
        double fa, fb, fc;
        bldc_waveforms(parameters_.pole_pairs * state[3], fa, fb, fc);
        const double torque =
            parameters_.torque_constant * (fa * ia + fb * ib + fc * ic);
        outputs.assign(10, 0.0);
        outputs[0] = ia;
        outputs[1] = ib;
        outputs[2] = ic;
        outputs[3] = omega;
        outputs[4] = omega * kRadPerSecondToRpm;
        outputs[5] = torque;
        outputs[6] = inputs[0] * ia + inputs[1] * ib + inputs[2] * ic;
        outputs[7] = torque * omega;
        outputs[8] = state[4];
        outputs[9] = state[5];
    }

private:
    BldcParameters parameters_;
};

}  // namespace controlcore::motors
