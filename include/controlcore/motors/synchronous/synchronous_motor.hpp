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

struct SynchronousParameters {
    double stator_resistance = 0.0;   // ohm
    double d_inductance = 0.0;        // H
    double q_inductance = 0.0;        // H
    double field_inductance = 0.0;    // H
    double magnetizing_inductance = 0.0;  // H, d-axis mutual
    double field_resistance = 0.0;    // ohm
    int pole_pairs = 1;
    double reference_temperature = 293.15;  // K
    double resistance_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;    // W/(rad/s)
    double iron_loss_eddy = 0.0;          // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;  // nodes: stator, rotor/field, frame
    ParameterMetadata metadata;

    void validate() const {
        require_positive(stator_resistance, "stator_resistance");
        require_positive(d_inductance, "d_inductance");
        require_positive(q_inductance, "q_inductance");
        require_positive(field_inductance, "field_inductance");
        require_positive(magnetizing_inductance, "magnetizing_inductance");
        require_positive(field_resistance, "field_resistance");
        require_condition(pole_pairs > 0, "pole_pairs must be positive");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(resistance_temperature_coefficient,
                            "resistance_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        const double determinant = d_inductance * field_inductance -
                                   1.5 * magnetizing_inductance *
                                       magnetizing_inductance;
        require_positive(determinant, "d-axis inductance matrix determinant");
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 3,
                          "synchronous model requires three thermal nodes");
    }
};

// M05: wound-field synchronous machine in the rotor reference frame.
// The field circuit is a dynamic state; rotor saliency is retained through
// independent Ld and Lq. Because the field flux is a scalar state fixed to
// the rotor, the dq frame must rotate at omega_e = pole_pairs * omega; the
// cross-coupling terms below use that speed. This is not a PMSM model.
class SynchronousMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit SynchronousMotorModel(SynchronousParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const SynchronousParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        controlcore::sim::ModelSchema result;
        result.name = "synchronous_motor";
        result.states = {{"stator_d_flux", "Wb"},
                         {"stator_q_flux", "Wb"},
                         {"field_flux", "Wb"},
                         {"rotor_speed", "rad/s"},
                         {"rotor_angle", "rad"},
                         {"stator_angle", "rad"},
                         {"stator_temperature", "K"},
                         {"rotor_temperature", "K"},
                         {"frame_temperature", "K"}};
        result.inputs = {{"phase_a_voltage", "V"},
                         {"phase_b_voltage", "V"},
                         {"phase_c_voltage", "V"},
                         {"field_voltage", "V"},
                         {"stator_frequency", "rad/s"},
                         {"external_load_torque", "N m"}};
        result.outputs = {{"stator_d_current", "A"},
                          {"stator_q_current", "A"},
                          {"field_current", "A"},
                          {"rotor_speed", "rad/s"},
                          {"rotor_speed", "rpm"},
                          {"electromagnetic_torque", "N m"},
                          {"load_angle", "rad"},
                          {"electrical_power", "W"},
                          {"mechanical_power", "W"},
                          {"stator_temperature", "K"},
                          {"rotor_temperature", "K"},
                          {"frame_temperature", "K"}};
        return result;
    }

    void initialize(controlcore::sim::State& state,
                    controlcore::sim::Inputs& inputs) const override {
        state.assign(schema().states.size(), 0.0);
        for (std::size_t i = 0; i < parameters_.thermal.size(); ++i) {
            state[6 + i] = parameters_.thermal.initial_temperature[i];
        }
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        require_size(state.size(), 9, "state");
        require_size(inputs.size(), 6, "inputs");
        require_size(derivative.size(), 9, "derivative");

        const double psid = state[0];
        const double psiq = state[1];
        const double psif = state[2];
        const double omega = state[3];
        const double theta = state[4];
        const double omega_s = inputs[4];
        // The field winding and the magnetic saliency are fixed to the rotor.
        // The stator equations must therefore be evaluated in the rotor
        // reference frame; using an arbitrary "stator angle" here makes the
        // field appear stationary and destroys synchronous operation.
        const double theta_r =
            static_cast<double>(parameters_.pole_pairs) * theta;
        // F04: theta_r is the angle used by the transform, so its derivative
        // omega_e = pole_pairs * omega is the frame speed in the cross terms.
        const double omega_e = static_cast<double>(parameters_.pole_pairs) * omega;

        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_r);
        const double determinant =
            parameters_.d_inductance * parameters_.field_inductance -
            1.5 * parameters_.magnetizing_inductance *
                parameters_.magnetizing_inductance;
        const double id = (parameters_.field_inductance * psid -
                           parameters_.magnetizing_inductance * psif) / determinant;
        const double ifield = (parameters_.d_inductance * psif -
                               1.5 * parameters_.magnetizing_inductance * psid) /
                              determinant;
        const double iq = psiq / parameters_.q_inductance;

        const double rs = parameters_.stator_resistance *
            temperature_factor(state[6], parameters_.reference_temperature,
                               parameters_.resistance_temperature_coefficient);
        const double rf = parameters_.field_resistance *
            temperature_factor(state[7], parameters_.reference_temperature,
                               parameters_.resistance_temperature_coefficient);

        derivative[0] = voltage.d - rs * id + omega_e * psiq;
        derivative[1] = voltage.q - rs * iq - omega_e * psid;
        derivative[2] = inputs[3] - rf * ifield;
        derivative[5] = omega_s;

        const double torque = 1.5 * parameters_.pole_pairs *
            (psid * iq - psiq * id);
        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            omega_s, omega, parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[5], omega, theta,
            domega, dtheta);
        derivative[3] = domega;
        derivative[4] = dtheta;

        // F03: amplitude-invariant Park in the stator; balanced three-phase
        // copper loss is (3/2) R (id^2 + iq^2). The field branch stays a
        // single DC winding: Rf * if^2.
        const double stator_copper = 1.5 * rs * (id * id + iq * iq);
        const double rotor_copper = rf * ifield * ifield;
        const double frame_losses = (iron_torque + windage_torque) * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[3] = {stator_copper, rotor_copper,
                                          frame_losses};
        parameters_.thermal.derivative(&state[6], thermal_losses, &derivative[6]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const double psid = state[0];
        const double psiq = state[1];
        const double psif = state[2];
        const double omega = state[3];
        const double determinant =
            parameters_.d_inductance * parameters_.field_inductance -
            1.5 * parameters_.magnetizing_inductance *
                parameters_.magnetizing_inductance;
        const double id = (parameters_.field_inductance * psid -
                           parameters_.magnetizing_inductance * psif) / determinant;
        const double ifield = (parameters_.d_inductance * psif -
                               1.5 * parameters_.magnetizing_inductance * psid) /
                              determinant;
        const double iq = psiq / parameters_.q_inductance;
        const double torque = 1.5 * parameters_.pole_pairs *
            (psid * iq - psiq * id);
        outputs.assign(12, 0.0);
        outputs[0] = id;
        outputs[1] = iq;
        outputs[2] = ifield;
        outputs[3] = omega;
        outputs[4] = omega * kRadPerSecondToRpm;
        outputs[5] = torque;
        // Load angle between the rotor field (d axis) and the stator flux
        // vector, evaluated in the rotor frame.
        outputs[6] = std::atan2(psiq, psid);
        const double theta_r =
            static_cast<double>(parameters_.pole_pairs) * state[4];
        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_r);
        outputs[7] = 1.5 * (voltage.d * id + voltage.q * iq) + inputs[3] * ifield;
        outputs[8] = torque * omega;
        outputs[9] = state[6];
        outputs[10] = state[7];
        outputs[11] = state[8];
    }

private:
    SynchronousParameters parameters_;
};

}  // namespace controlcore::motors
