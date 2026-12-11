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

enum class InductionRotor {
    SquirrelCage,
    WoundRotor
};

struct InductionParameters {
    InductionRotor rotor = InductionRotor::SquirrelCage;
    double stator_resistance = 0.0;   // ohm
    double rotor_resistance = 0.0;    // ohm, referred to stator
    double stator_inductance = 0.0;   // H
    double rotor_inductance = 0.0;    // H, referred to stator
    double magnetizing_inductance = 0.0;  // H
    int pole_pairs = 1;
    double reference_temperature = 293.15;  // K
    double resistance_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;    // W/(rad/s)
    double iron_loss_eddy = 0.0;          // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;  // nodes: stator, rotor, frame
    ParameterMetadata metadata;

    void validate() const {
        require_positive(stator_resistance, "stator_resistance");
        require_positive(rotor_resistance, "rotor_resistance");
        require_positive(stator_inductance, "stator_inductance");
        require_positive(rotor_inductance, "rotor_inductance");
        require_positive(magnetizing_inductance, "magnetizing_inductance");
        require_condition(
            stator_inductance * rotor_inductance >
                magnetizing_inductance * magnetizing_inductance,
            "leakage inductance must be positive");
        require_condition(pole_pairs > 0, "pole_pairs must be positive");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(resistance_temperature_coefficient,
                            "resistance_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 3,
                          "induction model requires three thermal nodes");
    }
};

// M04: dynamic induction machine in an arbitrary synchronous dq frame. Flux
// linkages are the electrical states; stator and rotor currents are recovered
// from the flux-current matrix. Rotor quantities are referred to the stator.
class InductionMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit InductionMotorModel(InductionParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const InductionParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        controlcore::sim::ModelSchema result;
        result.name = "induction_motor";
        result.states = {{"stator_d_flux", "Wb"},
                         {"stator_q_flux", "Wb"},
                         {"rotor_d_flux", "Wb"},
                         {"rotor_q_flux", "Wb"},
                         {"rotor_speed", "rad/s"},
                         {"rotor_angle", "rad"},
                         {"stator_angle", "rad"},
                         {"stator_temperature", "K"},
                         {"rotor_temperature", "K"},
                         {"frame_temperature", "K"}};
        result.inputs = {{"phase_a_voltage", "V"},
                         {"phase_b_voltage", "V"},
                         {"phase_c_voltage", "V"},
                         {"rotor_d_voltage", "V"},
                         {"rotor_q_voltage", "V"},
                         {"synchronous_speed", "rad/s"},
                         {"external_load_torque", "N m"}};
        result.outputs = {{"stator_d_current", "A"},
                          {"stator_q_current", "A"},
                          {"rotor_d_current", "A"},
                          {"rotor_q_current", "A"},
                          {"rotor_speed", "rad/s"},
                          {"rotor_speed", "rpm"},
                          {"electromagnetic_torque", "N m"},
                          {"slip", "1"},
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
            state[7 + i] = parameters_.thermal.initial_temperature[i];
        }
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        require_size(state.size(), 10, "state");
        require_size(inputs.size(), 7, "inputs");
        require_size(derivative.size(), 10, "derivative");

        const double psid = state[0];
        const double psiq = state[1];
        const double psidr = state[2];
        const double psiqr = state[3];
        const double omega = state[4];
        const double theta = state[5];
        const double theta_s = state[6];
        const double omega_s = inputs[5];
        const double omega_e = parameters_.pole_pairs * omega;
        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_s);

        const double det = parameters_.stator_inductance *
                               parameters_.rotor_inductance -
                           parameters_.magnetizing_inductance *
                               parameters_.magnetizing_inductance;
        const double ids = (parameters_.rotor_inductance * psid -
                            parameters_.magnetizing_inductance * psidr) / det;
        const double iqs = (parameters_.rotor_inductance * psiq -
                            parameters_.magnetizing_inductance * psiqr) / det;
        const double idr = (parameters_.stator_inductance * psidr -
                            parameters_.magnetizing_inductance * psid) / det;
        const double iqr = (parameters_.stator_inductance * psiqr -
                            parameters_.magnetizing_inductance * psiq) / det;

        const double rs = parameters_.stator_resistance *
            temperature_factor(state[7], parameters_.reference_temperature,
                               parameters_.resistance_temperature_coefficient);
        const double rr = parameters_.rotor_resistance *
            temperature_factor(state[8], parameters_.reference_temperature,
                               parameters_.resistance_temperature_coefficient);

        derivative[0] = voltage.d - rs * ids + omega_s * psiq;
        derivative[1] = voltage.q - rs * iqs - omega_s * psid;
        const double slip_omega = omega_s - omega_e;
        const double vdr = parameters_.rotor == InductionRotor::WoundRotor
                               ? inputs[3] : 0.0;
        const double vqr = parameters_.rotor == InductionRotor::WoundRotor
                               ? inputs[4] : 0.0;
        derivative[2] = vdr - rr * idr + slip_omega * psiqr;
        derivative[3] = vqr - rr * iqr - slip_omega * psidr;

        const double torque = -1.5 * parameters_.pole_pairs *
            (psidr * iqr - psiqr * idr);
        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            omega_s, omega, parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[6], omega, theta,
            domega, dtheta);
        derivative[4] = domega;
        derivative[5] = dtheta;
        derivative[6] = omega_s;

        // F03: amplitude-invariant Park. Balanced three-phase copper loss is
        // (3/2) R (id^2 + iq^2) for both the stator and the stator-referred
        // rotor; the 3/2 equals the abc-to-dq power invariant. Rotor currents
        // and resistance use the same referral as the flux-current matrix.
        const double stator_copper = 1.5 * rs * (ids * ids + iqs * iqs);
        const double rotor_copper = 1.5 * rr * (idr * idr + iqr * iqr);
        const double frame_losses = (iron_torque + windage_torque) * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[3] = {stator_copper, rotor_copper,
                                          frame_losses};
        parameters_.thermal.derivative(&state[7], thermal_losses, &derivative[7]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const double psid = state[0];
        const double psiq = state[1];
        const double psidr = state[2];
        const double psiqr = state[3];
        const double omega = state[4];
        const double det = parameters_.stator_inductance *
                               parameters_.rotor_inductance -
                           parameters_.magnetizing_inductance *
                               parameters_.magnetizing_inductance;
        const double ids = (parameters_.rotor_inductance * psid -
                            parameters_.magnetizing_inductance * psidr) / det;
        const double iqs = (parameters_.rotor_inductance * psiq -
                            parameters_.magnetizing_inductance * psiqr) / det;
        const double idr = (parameters_.stator_inductance * psidr -
                            parameters_.magnetizing_inductance * psid) / det;
        const double iqr = (parameters_.stator_inductance * psiqr -
                            parameters_.magnetizing_inductance * psiq) / det;
        const double torque = -1.5 * parameters_.pole_pairs *
            (psidr * iqr - psiqr * idr);
        const double omega_s = inputs[5];
        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], state[6]);
        outputs.assign(13, 0.0);
        outputs[0] = ids;
        outputs[1] = iqs;
        outputs[2] = idr;
        outputs[3] = iqr;
        outputs[4] = omega;
        outputs[5] = omega * kRadPerSecondToRpm;
        outputs[6] = torque;
        outputs[7] = std::abs(omega_s) > 1.0e-12
                         ? (omega_s - parameters_.pole_pairs * omega) / omega_s
                         : 0.0;
        const double rotor_power =
            parameters_.rotor == InductionRotor::WoundRotor
                ? 1.5 * (inputs[3] * idr + inputs[4] * iqr)
                : 0.0;
        outputs[8] = 1.5 * (voltage.d * ids + voltage.q * iqs) + rotor_power;
        outputs[9] = torque * omega;
        outputs[10] = state[7];
        outputs[11] = state[8];
        outputs[12] = state[9];
    }

private:
    InductionParameters parameters_;
};

}  // namespace controlcore::motors
