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
#include <utility>
#include <string>
#include <vector>

namespace controlcore::motors {

enum class DcVariant {
    PermanentMagnet,
    SeparatelyExcited,
    Shunt,
    Series
};

struct DcMotorParameters {
    DcVariant variant = DcVariant::PermanentMagnet;
    double armature_resistance = 0.0;   // ohm
    double armature_inductance = 0.0;   // H
    double field_resistance = 0.0;      // ohm
    double field_inductance = 0.0;      // H
    double series_resistance = 0.0;     // ohm
    double series_inductance = 0.0;     // H
    double back_emf_constant = 0.0;     // V/(rad/s), PM or at reference flux
    double torque_constant = 0.0;       // N m/A, PM or at reference flux
    double flux_reference_current = 1.0;  // A
    double flux_saturation_current = 100.0;  // A
    double reference_temperature = 293.15;    // K
    double copper_temperature_coefficient = 0.0;  // 1/K
    double iron_loss_hysteresis = 0.0;   // W/(rad/s)
    double iron_loss_eddy = 0.0;         // W/(rad/s)^2
    double mechanical_loss_coefficient = 0.0;  // W/(rad/s)^2
    MechanicalParameters mechanical;
    ThermalParameters thermal;
    ParameterMetadata metadata;

    [[nodiscard]] bool has_field_state() const {
        return variant == DcVariant::SeparatelyExcited ||
               variant == DcVariant::Shunt;
    }

    [[nodiscard]] bool has_separate_field_input() const {
        return variant == DcVariant::SeparatelyExcited;
    }

    void validate() const {
        require_positive(armature_resistance, "armature_resistance");
        require_positive(armature_inductance, "armature_inductance");
        require_positive(back_emf_constant, "back_emf_constant");
        require_positive(torque_constant, "torque_constant");
        require_positive(flux_reference_current, "flux_reference_current");
        require_positive(flux_saturation_current, "flux_saturation_current");
        require_positive(reference_temperature, "reference_temperature");
        require_nonnegative(copper_temperature_coefficient,
                            "copper_temperature_coefficient");
        require_nonnegative(iron_loss_hysteresis, "iron_loss_hysteresis");
        require_nonnegative(iron_loss_eddy, "iron_loss_eddy");
        require_nonnegative(mechanical_loss_coefficient,
                            "mechanical_loss_coefficient");
        if (variant == DcVariant::SeparatelyExcited ||
            variant == DcVariant::Shunt) {
            require_positive(field_resistance, "field_resistance");
            require_positive(field_inductance, "field_inductance");
        }
        if (variant == DcVariant::Series) {
            require_nonnegative(series_resistance, "series_resistance");
            require_positive(series_inductance, "series_inductance");
        }
        mechanical.validate();
        thermal.validate();
        require_condition(thermal.size() == 2,
                          "DC model requires exactly two thermal nodes");
    }
};

// M01: DC machines with a common electromagnetic/mechanical/thermal core.
class DcMotorModel final : public controlcore::sim::PhysicalModel {
public:
    explicit DcMotorModel(DcMotorParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const DcMotorParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] controlcore::sim::ModelSchema schema() const override {
        using controlcore::sim::Quantity;
        const bool field = parameters_.has_field_state();
        controlcore::sim::ModelSchema result;
        result.name = "dc_motor";
        result.states.push_back({"armature_current", "A"});
        if (field) result.states.push_back({"field_current", "A"});
        result.states.push_back({"rotor_speed", "rad/s"});
        result.states.push_back({"rotor_angle", "rad"});
        result.states.push_back({"winding_temperature", "K"});
        result.states.push_back({"frame_temperature", "K"});
        result.inputs = {{"armature_voltage", "V"},
                         {"field_voltage", "V"},
                         {"external_load_torque", "N m"}};
        result.outputs = {{"armature_current", "A"},
                          {"field_current", "A"},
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
        for (std::size_t i = 0; i < parameters_.thermal.size(); ++i) {
            state[thermal_index() + i] =
                parameters_.thermal.initial_temperature[i];
        }
        inputs.assign(schema().inputs.size(), 0.0);
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        const std::size_t n = schema().states.size();
        require_size(state.size(), n, "state");
        require_size(inputs.size(), 3, "inputs");
        require_size(derivative.size(), n, "derivative");

        const double ia = state[0];
        const double ifield = parameters_.has_field_state() ? state[1] : 0.0;
        const std::size_t omega_index = 1 + (parameters_.has_field_state() ? 1 : 0);
        const double omega = state[omega_index];
        const double theta = state[omega_index + 1];
        const double winding_temperature = state[thermal_index()];

        const double ra = parameters_.armature_resistance *
            temperature_factor(winding_temperature,
                               parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);
        const double rf = parameters_.field_resistance *
            temperature_factor(winding_temperature,
                               parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);
        const double rs = parameters_.series_resistance *
            temperature_factor(winding_temperature,
                               parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);

        double flux = 1.0;
        double electrical_omega = omega;
        double field_derivative = 0.0;
        double field_loss = 0.0;

        const double va = inputs[0];
        const double vf_input = inputs[1];
        double torque = 0.0;

        switch (parameters_.variant) {
            case DcVariant::PermanentMagnet: {
                torque = parameters_.torque_constant * ia;
                derivative[0] = (va - ra * ia -
                                 parameters_.back_emf_constant * omega) /
                                parameters_.armature_inductance;
                break;
            }
            case DcVariant::SeparatelyExcited: {
                flux = normalized_flux(ifield);
                const double vf = vf_input;
                field_derivative = (vf - rf * ifield) / parameters_.field_inductance;
                derivative[1] = field_derivative;
                torque = parameters_.torque_constant * flux * ia;
                derivative[0] = (va - ra * ia -
                                 parameters_.back_emf_constant * flux * omega) /
                                parameters_.armature_inductance;
                field_loss = rf * ifield * ifield;
                break;
            }
            case DcVariant::Shunt: {
                flux = normalized_flux(ifield);
                const double vf = va;
                field_derivative = (vf - rf * ifield) / parameters_.field_inductance;
                derivative[1] = field_derivative;
                torque = parameters_.torque_constant * flux * ia;
                derivative[0] = (va - ra * ia -
                                 parameters_.back_emf_constant * flux * omega) /
                                parameters_.armature_inductance;
                field_loss = rf * ifield * ifield;
                break;
            }
            case DcVariant::Series: {
                flux = normalized_flux(ia);
                const double total_resistance = ra + rs;
                const double total_inductance =
                    parameters_.armature_inductance + parameters_.series_inductance;
                torque = parameters_.torque_constant * flux * ia;
                derivative[0] = (va - total_resistance * ia -
                                 parameters_.back_emf_constant * flux * omega) /
                                total_inductance;
                electrical_omega = omega;
                break;
            }
        }

        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            electrical_omega, omega, parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[2], omega, theta,
            domega, dtheta);
        derivative[omega_index] = domega;
        derivative[omega_index + 1] = dtheta;

        const double series_loss =
            parameters_.variant == DcVariant::Series ? rs * ia * ia : 0.0;
        const double copper = ra * ia * ia + series_loss + field_loss;
        const double frame_losses = (iron_torque + windage_torque) * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[2] = {copper, frame_losses};
        parameters_.thermal.derivative(&state[thermal_index()], thermal_losses,
                                       &derivative[thermal_index()]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        const double ia = state[0];
        const double ifield = parameters_.has_field_state() ? state[1] : 0.0;
        const std::size_t omega_index = 1 + (parameters_.has_field_state() ? 1 : 0);
        const double omega = state[omega_index];
        const double flux = parameters_.variant == DcVariant::PermanentMagnet
                                ? 1.0
                                : normalized_flux(parameters_.variant == DcVariant::Series
                                                      ? ia
                                                      : ifield);
        const double torque = parameters_.torque_constant * flux * ia;
        const double vf = parameters_.has_separate_field_input() ? inputs[1]
                          : parameters_.variant == DcVariant::Shunt ? inputs[0]
                                                                    : 0.0;
        outputs.assign(9, 0.0);
        outputs[0] = ia;
        outputs[1] = ifield;
        outputs[2] = omega;
        outputs[3] = omega * kRadPerSecondToRpm;
        outputs[4] = torque;
        outputs[5] = inputs[0] * ia + vf * ifield;
        outputs[6] = torque * omega;
        outputs[7] = state[thermal_index()];
        outputs[8] = state[thermal_index() + 1];
    }

private:
    [[nodiscard]] double normalized_flux(double current) const {
        const double isat = parameters_.flux_saturation_current;
        const double iref = parameters_.flux_reference_current;
        const double numerator = current / std::sqrt(1.0 + (current / isat) * (current / isat));
        const double reference = iref / std::sqrt(1.0 + (iref / isat) * (iref / isat));
        return numerator / reference;
    }

    [[nodiscard]] std::size_t thermal_index() const {
        return 1 + (parameters_.has_field_state() ? 1 : 0) + 2;
    }

    DcMotorParameters parameters_;
};

}  // namespace controlcore::motors
