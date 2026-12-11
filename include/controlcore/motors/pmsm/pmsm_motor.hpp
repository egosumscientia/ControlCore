#pragma once

#include "../../sim/physical_model.hpp"
#include "../common/constants.hpp"
#include "../common/losses.hpp"
#include "../common/parameter_source.hpp"
#include "../common/transforms.hpp"
#include "../common/validation.hpp"
#include "../mechanical/mechanical.hpp"
#include "../thermal/thermal.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace controlcore::motors {

enum class PmsmVariant {
    SurfaceMounted,
    Interior
};

struct PmsmParameters {
    PmsmVariant variant = PmsmVariant::SurfaceMounted;
    double stator_resistance = 0.0;       // ohm
    double d_inductance = 0.0;            // H
    double q_inductance = 0.0;            // H
    double permanent_magnet_flux = 0.0;   // Wb
    int pole_pairs = 1;
    double reference_temperature = 293.15;  // K
    double resistance_temperature_coefficient = 0.0;  // 1/K
    double magnet_flux_temperature_coefficient = 0.0; // 1/K
    double iron_loss_hysteresis = 0.0;    // W/(rad/s)
    double iron_loss_eddy = 0.0;          // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;  // nodes: winding, rotor, frame
    ParameterMetadata metadata;

    void validate() const {
        require_positive(stator_resistance, "stator_resistance");
        require_positive(d_inductance, "d_inductance");
        require_positive(q_inductance, "q_inductance");
        require_positive(permanent_magnet_flux, "permanent_magnet_flux");
        require_condition(pole_pairs > 0, "pole_pairs must be positive");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(resistance_temperature_coefficient,
                            "resistance_temperature_coefficient");
        require_finite(magnet_flux_temperature_coefficient,
                       "magnet_flux_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        if (variant == PmsmVariant::SurfaceMounted) {
            require_condition(std::abs(d_inductance - q_inductance) <=
                                  1.0e-12 * std::max(d_inductance, q_inductance),
                              "SPM requires Ld == Lq");
        } else {
            require_condition(q_inductance > d_inductance,
                              "IPM requires Lq > Ld");
        }
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 3,
                          "PMSM model requires three thermal nodes");
    }
};

// M03: PMSM in the rotor dq frame, with abc terminal voltages transformed by
// the Park transform. SPM uses Ld = Lq; IPM preserves saliency and reluctance
// torque.
class PmsmMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit PmsmMotorModel(PmsmParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const PmsmParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        controlcore::sim::ModelSchema result;
        result.name = "pmsm_motor";
        result.states = {{"d_current", "A"},
                         {"q_current", "A"},
                         {"rotor_speed", "rad/s"},
                         {"rotor_angle", "rad"},
                         {"winding_temperature", "K"},
                         {"rotor_temperature", "K"},
                         {"frame_temperature", "K"}};
        result.inputs = {{"phase_a_voltage", "V"},
                         {"phase_b_voltage", "V"},
                         {"phase_c_voltage", "V"},
                         {"external_load_torque", "N m"}};
        result.outputs = {{"d_current", "A"},
                          {"q_current", "A"},
                          {"rotor_speed", "rad/s"},
                          {"rotor_speed", "rpm"},
                          {"electromagnetic_torque", "N m"},
                          {"electrical_power", "W"},
                          {"mechanical_power", "W"},
                          {"winding_temperature", "K"},
                          {"rotor_temperature", "K"},
                          {"frame_temperature", "K"}};
        return result;
    }

    void initialize(controlcore::sim::State& state,
                    controlcore::sim::Inputs& inputs) const override {
        state.assign(schema().states.size(), 0.0);
        for (std::size_t i = 0; i < parameters_.thermal.size(); ++i) {
            state[4 + i] = parameters_.thermal.initial_temperature[i];
        }
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        require_size(state.size(), 7, "state");
        require_size(inputs.size(), 4, "inputs");
        require_size(derivative.size(), 7, "derivative");

        const double id = state[0];
        const double iq = state[1];
        const double omega = state[2];
        const double theta = state[3];
        const double theta_e = parameters_.pole_pairs * theta;
        const double omega_e = parameters_.pole_pairs * omega;

        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_e);
        const double resistance = parameters_.stator_resistance *
            temperature_factor(state[4], parameters_.reference_temperature,
                               parameters_.resistance_temperature_coefficient);
        const double magnet_flux = parameters_.permanent_magnet_flux *
            temperature_factor(state[5], parameters_.reference_temperature,
                               parameters_.magnet_flux_temperature_coefficient);
        require_condition(magnet_flux > 0.0,
                          "magnet flux became non-positive at this temperature");

        derivative[0] = (voltage.d - resistance * id +
                         omega_e * parameters_.q_inductance * iq) /
                        parameters_.d_inductance;
        derivative[1] = (voltage.q - resistance * iq -
                         omega_e * (parameters_.d_inductance * id + magnet_flux)) /
                        parameters_.q_inductance;

        const double torque = 1.5 * parameters_.pole_pairs *
            (magnet_flux * iq +
             (parameters_.d_inductance - parameters_.q_inductance) * id * iq);
        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            omega_e, omega, parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[3], omega, theta,
            domega, dtheta);
        derivative[2] = domega;
        derivative[3] = dtheta;

        const double copper =
            1.5 * resistance * (id * id + iq * iq);
        const double rotor_losses = iron_torque * omega;
        const double frame_losses = windage_torque * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[3] = {copper, rotor_losses, frame_losses};
        parameters_.thermal.derivative(&state[4], thermal_losses, &derivative[4]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const double id = state[0];
        const double iq = state[1];
        const double omega = state[2];
        const double theta_e = parameters_.pole_pairs * state[3];
        const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_e);
        const double magnet_flux = parameters_.permanent_magnet_flux *
            temperature_factor(state[5], parameters_.reference_temperature,
                               parameters_.magnet_flux_temperature_coefficient);
        const double torque = 1.5 * parameters_.pole_pairs *
            (magnet_flux * iq +
             (parameters_.d_inductance - parameters_.q_inductance) * id * iq);
        outputs.assign(10, 0.0);
        outputs[0] = id;
        outputs[1] = iq;
        outputs[2] = omega;
        outputs[3] = omega * kRadPerSecondToRpm;
        outputs[4] = torque;
        outputs[5] = 1.5 * (voltage.d * id + voltage.q * iq);
        outputs[6] = torque * omega;
        outputs[7] = state[4];
        outputs[8] = state[5];
        outputs[9] = state[6];
    }

private:
    PmsmParameters parameters_;
};

}  // namespace controlcore::motors
