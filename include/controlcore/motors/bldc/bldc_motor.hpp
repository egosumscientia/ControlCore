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
                         {"external_load_torque", "N m"},
                         // -1: no floating phase; 0..2: phase left open. In
                         // six-step operation the converter disables both
                         // legs of one phase, so its terminal voltage is set
                         // by the neutral and the back-EMF, not by the bus.
                         {"floating_phase", "1"}};
        result.outputs = {{"phase_a_current", "A"},
                          {"phase_b_current", "A"},
                          {"phase_c_current", "A"},
                          {"rotor_speed", "rad/s"},
                          {"rotor_speed", "rpm"},
                          {"electromagnetic_torque", "N m"},
                          {"electrical_power", "W"},
                          {"mechanical_power", "W"},
                          {"winding_temperature", "K"},
                          {"frame_temperature", "K"},
                          {"neutral_voltage" , "V"},
                          {"phase_a_terminal_voltage", "V"},
                          {"phase_b_terminal_voltage", "V"},
                          {"phase_c_terminal_voltage", "V"}};
        return result;
    }

    void initialize(controlcore::sim::State& state,
                    controlcore::sim::Inputs& inputs) const override {
        state.assign(schema().states.size(), 0.0);
        state[4] = parameters_.thermal.initial_temperature[0];
        state[5] = parameters_.thermal.initial_temperature[1];
        inputs.assign(schema().inputs.size(), 0.0);
        if (inputs.size() > 4) inputs[4] = -1.0;
    }

    void derivative(double, const controlcore::sim::State& state,
                    const controlcore::sim::Inputs& inputs,
                    controlcore::sim::State& derivative) const override {
        require_size(state.size(), 6, "state");
        require_input_size(inputs.size(), "inputs");
        require_size(derivative.size(), 6, "derivative");

        const ElectricalState electrical = evaluate_electrical(state, inputs);
        const double ia = state[0];
        const double ib = state[1];
        const double ic = -ia - ib;
        const double omega = state[2];
        const double resistance = electrical.resistance;

        derivative[0] = electrical.di_a;
        derivative[1] = electrical.di_b;

        const double torque =
            parameters_.torque_constant *
            (electrical.fa * ia + electrical.fb * ib + electrical.fc * ic);
        const double iron_torque = iron_loss_torque(
            parameters_.iron_loss_hysteresis, parameters_.iron_loss_eddy,
            parameters_.pole_pairs * omega, omega,
            parameters_.mechanical.stiction_epsilon);
        const double windage_torque = mechanical_loss_torque(
            parameters_.mechanical_loss_coefficient, omega);
        double domega = 0.0;
        double dtheta = 0.0;
        parameters_.mechanical.derivative(
            torque - iron_torque - windage_torque - inputs[3], omega, state[3],
            domega, dtheta);
        derivative[2] = domega;
        derivative[3] = dtheta;

        const double copper = resistance * (ia * ia + ib * ib + ic * ic);
        const double frame_losses = (iron_torque + windage_torque) * omega +
                                    parameters_.mechanical.friction_power(omega);
        const double thermal_losses[2] = {copper, frame_losses};
        parameters_.thermal.derivative(&state[4], thermal_losses, &derivative[4]);
    }

    void outputs(double, const controlcore::sim::State& state,
                 const controlcore::sim::Inputs& inputs,
                 controlcore::sim::Outputs& outputs) const override {
        require_input_size(inputs.size(), "inputs");
        const ElectricalState electrical = evaluate_electrical(state, inputs);
        const double ia = state[0];
        const double ib = state[1];
        const double ic = -ia - ib;
        const double omega = state[2];
        const double torque =
            parameters_.torque_constant *
            (electrical.fa * ia + electrical.fb * ib + electrical.fc * ic);
        outputs.assign(14, 0.0);
        outputs[0] = ia;
        outputs[1] = ib;
        outputs[2] = ic;
        outputs[3] = omega;
        outputs[4] = omega * kRadPerSecondToRpm;
        outputs[5] = torque;
        outputs[6] = electrical.terminal[0] * ia +
                     electrical.terminal[1] * ib +
                     electrical.terminal[2] * ic;
        outputs[7] = torque * omega;
        outputs[8] = state[4];
        outputs[9] = state[5];
        outputs[10] = electrical.neutral;
        outputs[11] = electrical.terminal[0];
        outputs[12] = electrical.terminal[1];
        outputs[13] = electrical.terminal[2];
    }

private:
    struct ElectricalState {
        double fa = 0.0;
        double fb = 0.0;
        double fc = 0.0;
        double neutral = 0.0;
        double terminal[3] = {0.0, 0.0, 0.0};
        double di_a = 0.0;
        double di_b = 0.0;
        double resistance = 0.0;
    };

    static void require_input_size(std::size_t size, const char* what) {
        require_condition(size == 4 || size == 5,
                          "BLDC inputs must be 4 or 5");
        (void)what;
    }

    // -1 means no floating phase. Older callers that provide only the four
    // original inputs keep the fully driven behaviour.
    [[nodiscard]] static int floating_phase(
        const controlcore::sim::Inputs& inputs) noexcept {
        if (inputs.size() <= 4 || !std::isfinite(inputs[4])) return -1;
        const int phase = static_cast<int>(std::lround(inputs[4]));
        return (phase >= 0 && phase <= 2) ? phase : -1;
    }

    // Shared electrical evaluation for the derivative and the outputs. With a
    // floating phase the two conducting phases close the loop through the
    // neutral; the open phase carries no current and its terminal voltage is
    // v_n + e. Without a floating phase the three terminal voltages are inputs
    // and the neutral follows the three-phase balance.
    [[nodiscard]] ElectricalState evaluate_electrical(
        const controlcore::sim::State& state,
        const controlcore::sim::Inputs& inputs) const {
        ElectricalState result;
        const double ia = state[0];
        const double ib = state[1];
        const double ic = -ia - ib;
        const double omega = state[2];
        const double current[3] = {ia, ib, ic};
        result.resistance = parameters_.phase_resistance *
            temperature_factor(state[4], parameters_.reference_temperature,
                               parameters_.copper_temperature_coefficient);
        bldc_waveforms(parameters_.pole_pairs * state[3], result.fa,
                       result.fb, result.fc);
        const double emf[3] = {
            parameters_.back_emf_constant * result.fa * omega,
            parameters_.back_emf_constant * result.fb * omega,
            parameters_.back_emf_constant * result.fc * omega};
        const double voltage[3] = {inputs[0], inputs[1], inputs[2]};
        const double effective_inductance =
            parameters_.phase_inductance - parameters_.mutual_inductance;
        const int floating = floating_phase(inputs);
        if (floating < 0) {
            result.neutral = (voltage[0] + voltage[1] + voltage[2] -
                              (emf[0] + emf[1] + emf[2])) /
                             3.0;
            for (int k = 0; k < 3; ++k) result.terminal[k] = voltage[k];
            result.di_a = (voltage[0] - result.neutral -
                           result.resistance * ia - emf[0]) /
                          effective_inductance;
            result.di_b = (voltage[1] - result.neutral -
                           result.resistance * ib - emf[1]) /
                          effective_inductance;
            return result;
        }
        // Driven pair for each possible floating phase: a->(b,c),
        // b->(a,c), c->(a,b). The independent current is i1 - i2 = 2 i1
        // because the floating phase forces i2 = -i1.
        static constexpr int kDriven1[3] = {1, 0, 0};
        static constexpr int kDriven2[3] = {2, 2, 1};
        const int d1 = kDriven1[floating];
        const int d2 = kDriven2[floating];
        const double i1 = 0.5 * (current[d1] - current[d2]);
        result.neutral =
            (voltage[d1] + voltage[d2] - (emf[d1] + emf[d2])) / 2.0;
        for (int k = 0; k < 3; ++k) result.terminal[k] = voltage[k];
        result.terminal[floating] = result.neutral + emf[floating];
        const double di1 =
            (voltage[d1] - voltage[d2] - 2.0 * result.resistance * i1 -
             (emf[d1] - emf[d2])) /
            (2.0 * effective_inductance);
        if (floating == 0) {
            result.di_a = -di1;
            result.di_b = di1;
        } else {
            result.di_a = di1;
            result.di_b = -di1;
        }
        return result;
    }

    BldcParameters parameters_;
};

}  // namespace controlcore::motors
