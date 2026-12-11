#pragma once

#include "../../sim/physical_model.hpp"
#include "../common/constants.hpp"
#include "../common/losses.hpp"
#include "../common/parameter_source.hpp"
#include "../common/validation.hpp"
#include "../mechanical/mechanical.hpp"
#include "../thermal/thermal.hpp"

#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::motors {

enum class StepperVariant {
    PermanentMagnet,
    VariableReluctance,
    Hybrid
};

struct StepperParameters {
    StepperVariant variant = StepperVariant::Hybrid;
    int phase_count = 2;
    int rotor_teeth = 50;
    double phase_resistance = 0.0;       // ohm
    double inductance_base = 0.0;        // H
    double inductance_amplitude = 0.0;   // H
    double magnet_flux = 0.0;            // Wb
    double detent_torque = 0.0;          // N m, PM/hybrid detent amplitude
    double reference_temperature = 293.15;  // K
    double copper_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;   // W/(rad/s)
    double iron_loss_eddy = 0.0;         // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;  // nodes: winding, frame
    ParameterMetadata metadata;

    void validate() const {
        require_condition(phase_count >= 2 && phase_count <= 8,
                          "phase_count must be between 2 and 8");
        require_condition(rotor_teeth > 0, "rotor_teeth must be positive");
        require_positive(phase_resistance, "phase_resistance");
        require_positive(inductance_base, "inductance_base");
        require_nonnegative(inductance_amplitude, "inductance_amplitude");
        require_condition(inductance_base > inductance_amplitude,
                          "inductance_base must exceed inductance_amplitude");
        if (variant == StepperVariant::PermanentMagnet ||
            variant == StepperVariant::Hybrid) {
            require_nonnegative(magnet_flux, "magnet_flux");
        }
        if (variant == StepperVariant::VariableReluctance) {
            require_condition(magnet_flux == 0.0,
                              "variable-reluctance stepper must have zero magnet flux");
            require_condition(detent_torque == 0.0,
                              "variable-reluctance stepper must have zero detent torque");
        }
        require_nonnegative(detent_torque, "detent_torque");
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
                          "stepper model requires two thermal nodes");
    }
};

// M06: voltage-driven multiphase stepper. Phase currents and rotor motion are
// states, so loss of synchronism and step loss emerge from the dynamics rather
// than from an assumed step sequence.
class StepperMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit StepperMotorModel(StepperParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const StepperParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        const std::size_t phases = static_cast<std::size_t>(parameters_.phase_count);
        controlcore::sim::ModelSchema result;
        result.name = "stepper_motor";
        for (std::size_t k = 0; k < phases; ++k) {
            result.states.push_back({"phase_" + std::to_string(k + 1) + "_current", "A"});
        }
        result.states.push_back({"rotor_speed", "rad/s"});
        result.states.push_back({"rotor_angle", "rad"});
        result.states.push_back({"winding_temperature", "K"});
        result.states.push_back({"frame_temperature", "K"});
        for (std::size_t k = 0; k < phases; ++k) {
            result.inputs.push_back({"phase_" + std::to_string(k + 1) + "_voltage", "V"});
        }
        result.inputs.push_back({"external_load_torque", "N m"});
        for (std::size_t k = 0; k < phases; ++k) {
            result.outputs.push_back({"phase_" + std::to_string(k + 1) + "_current", "A"});
        }
        result.outputs.push_back({"rotor_speed", "rad/s"});
        result.outputs.push_back({"rotor_speed", "rpm"});
        result.outputs.push_back({"electromagnetic_torque", "N m"});
        result.outputs.push_back({"electrical_power", "W"});
        result.outputs.push_back({"mechanical_power", "W"});
        result.outputs.push_back({"winding_temperature", "K"});
        result.outputs.push_back({"frame_temperature", "K"});
        return result;
    }

    void initialize(controlcore::sim::State& state,
                    controlcore::sim::Inputs& inputs) const override {
        state.assign(schema().states.size(), 0.0);
        state[thermal_index()] = parameters_.thermal.initial_temperature[0];
        state[thermal_index() + 1] = parameters_.thermal.initial_temperature[1];
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        const std::size_t phases = static_cast<std::size_t>(parameters_.phase_count);
        require_size(state.size(), phases + 4, "state");
        require_size(inputs.size(), phases + 1, "inputs");
        require_size(derivative.size(), phases + 4, "derivative");

        const double omega = state[phases];
        const double theta = state[phases + 1];
        const double winding_temperature = state[thermal_index()];
        const double resistance = parameters_.phase_resistance *
            temperature_factor(winding_temperature,
                               parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);
        const double theta_e = parameters_.rotor_teeth * theta;
        double torque = 0.0;
        double copper = 0.0;

        for (std::size_t k = 0; k < phases; ++k) {
            const double offset = phase_offset(k, phases);
            const double angle = theta_e - offset;
            const double inductance =
                parameters_.inductance_base +
                parameters_.inductance_amplitude * std::cos(angle);
            const double d_inductance =
                -parameters_.inductance_amplitude * parameters_.rotor_teeth *
                std::sin(angle);
            const double d_magnet =
                -parameters_.magnet_flux * parameters_.rotor_teeth *
                std::sin(angle);
            const double current = state[k];
            const double back_emf =
                current * d_inductance * omega + d_magnet * omega;
            derivative[k] = (inputs[k] - resistance * current - back_emf) /
                            inductance;
            torque += 0.5 * current * current * d_inductance +
                      current * d_magnet;
            copper += resistance * current * current;
        }
        torque -= parameters_.detent_torque *
                  std::sin(parameters_.rotor_teeth * theta);

        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            parameters_.rotor_teeth * omega, omega,
            parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[phases], omega,
            theta, domega, dtheta);
        derivative[phases] = domega;
        derivative[phases + 1] = dtheta;

        const double frame_losses = (iron_torque + windage_torque) * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[2] = {copper, frame_losses};
        parameters_.thermal.derivative(&state[thermal_index()], thermal_losses,
                                       &derivative[thermal_index()]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const std::size_t phases = static_cast<std::size_t>(parameters_.phase_count);
        const double omega = state[phases];
        const double theta = state[phases + 1];
        const double theta_e = parameters_.rotor_teeth * theta;
        double torque = 0.0;
        double electrical_power = 0.0;
        for (std::size_t k = 0; k < phases; ++k) {
            const double offset = phase_offset(k, phases);
            const double angle = theta_e - offset;
            const double d_inductance =
                -parameters_.inductance_amplitude * parameters_.rotor_teeth *
                std::sin(angle);
            const double d_magnet =
                -parameters_.magnet_flux * parameters_.rotor_teeth *
                std::sin(angle);
            const double current = state[k];
            torque += 0.5 * current * current * d_inductance +
                      current * d_magnet;
            electrical_power += inputs[k] * current;
        }
        torque -= parameters_.detent_torque *
                  std::sin(parameters_.rotor_teeth * theta);
        outputs.assign(phases + 7, 0.0);
        for (std::size_t k = 0; k < phases; ++k) outputs[k] = state[k];
        outputs[phases] = omega;
        outputs[phases + 1] = omega * kRadPerSecondToRpm;
        outputs[phases + 2] = torque;
        outputs[phases + 3] = electrical_power;
        outputs[phases + 4] = torque * omega;
        outputs[phases + 5] = state[thermal_index()];
        outputs[phases + 6] = state[thermal_index() + 1];
    }

private:
    // Two-phase PM/hybrid steppers have orthogonal windings (90 electrical
    // degrees); three or more phases are spatially distributed over a full
    // electrical period. The B7 model uses the actual winding displacement so
    // a quadrature current vector can produce torque in a two-phase machine.
    [[nodiscard]] static double phase_offset(std::size_t phase,
                                             std::size_t phases) {
        const double span = phases == 2 ? kPi : kTwoPi;
        return span * static_cast<double>(phase) /
               static_cast<double>(phases);
    }

    [[nodiscard]] std::size_t thermal_index() const {
        return static_cast<std::size_t>(parameters_.phase_count) + 2;
    }

    StepperParameters parameters_;
};

}  // namespace controlcore::motors
