#pragma once

#include "../../sim/physical_model.hpp"
#include "../common/constants.hpp"
#include "../common/losses.hpp"
#include "../common/parameter_source.hpp"
#include "../common/validation.hpp"
#include "../mechanical/mechanical.hpp"
#include "../thermal/thermal.hpp"
#include "flux_map.hpp"

#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <memory>
#include <vector>

namespace controlcore::motors {

struct SrmParameters {
    int phase_count = 3;
    int rotor_teeth = 6;
    double phase_resistance = 0.0;       // ohm
    double reference_temperature = 293.15;  // K
    double copper_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;   // W/(rad/s)
    double iron_loss_eddy = 0.0;         // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    std::shared_ptr<const FluxMap> flux_map;
    MechanicalParameters mechanical;
    ThermalParameters thermal;  // nodes: winding, frame
    ParameterMetadata metadata;

    void validate() const {
        require_condition(phase_count >= 2 && phase_count <= 8,
                          "phase_count must be between 2 and 8");
        require_condition(rotor_teeth > 0, "rotor_teeth must be positive");
        require_positive(phase_resistance, "phase_resistance");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(copper_temperature_coefficient,
                            "copper_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        require_condition(flux_map != nullptr, "flux_map must not be null");
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 2,
                          "SRM model requires two thermal nodes");
    }
};

// M07: switched reluctance machine driven by phase voltages. The magnetic
// behaviour comes from a FluxMap; nonlinear saturation is therefore preserved
// and manufacturer/experimental maps can replace the analytic reference map.
class SrmMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit SrmMotorModel(SrmParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const SrmParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        const std::size_t phases = static_cast<std::size_t>(parameters_.phase_count);
        controlcore::sim::ModelSchema result;
        result.name = "srm_motor";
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
        double torque = 0.0;
        double copper = 0.0;

        for (std::size_t k = 0; k < phases; ++k) {
            const double offset = kTwoPi * static_cast<double>(k) /
                                  static_cast<double>(phases);
            // The flux map expects mechanical angle and applies the rotor
            // tooth factor internally. The phase displacement is electrical,
            // so it is converted back to mechanical before the map call.
            const double angle =
                theta - offset / static_cast<double>(parameters_.rotor_teeth);
            const double current = state[k];
            const double dflux_di = parameters_.flux_map->dflux_dcurrent(current, angle);
            require_condition(dflux_di > 0.0,
                              "flux map incremental inductance must be positive");
            const double dflux_dtheta =
                parameters_.flux_map->dflux_dtheta(current, angle);
            derivative[k] = (inputs[k] - resistance * current -
                             dflux_dtheta * omega) / dflux_di;
            torque += parameters_.flux_map->torque(current, angle);
            copper += resistance * current * current;
        }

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
        double torque = 0.0;
        double electrical_power = 0.0;
        for (std::size_t k = 0; k < phases; ++k) {
            const double offset = kTwoPi * static_cast<double>(k) /
                                  static_cast<double>(phases);
            const double phase_theta =
                theta - offset / static_cast<double>(parameters_.rotor_teeth);
            torque += parameters_.flux_map->torque(state[k], phase_theta);
            electrical_power += inputs[k] * state[k];
        }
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
    [[nodiscard]] std::size_t thermal_index() const {
        return static_cast<std::size_t>(parameters_.phase_count) + 2;
    }

    SrmParameters parameters_;
};

}  // namespace controlcore::motors
