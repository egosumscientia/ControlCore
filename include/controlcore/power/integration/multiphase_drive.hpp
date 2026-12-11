#pragma once

#include "controlcore/power/braking/braking.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/faults/faults.hpp"
#include "controlcore/power/integration/front_ends.hpp"
#include "controlcore/power/integration/motor_adapter.hpp"
#include "controlcore/power/inverters/multiphase_bridge.hpp"
#include "controlcore/power/sources/sources.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::power {

struct MultiPhaseDriveConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    DcSourceParameters source;
    DcLinkParameters link;
    MultiPhaseBridgeParameters bridge;
    BrakingParameters braking;
    bool has_braking = false;
    FaultSchedule faults;
    double motor_pole_pairs = 1.0;
    double overcurrent_threshold = kInfiniteCurrent;
    double simulation_step_s = 0.0;
    ParameterMetadata metadata;
};

class MultiPhaseDriveModel final : public sim::PhysicalModel {
public:
    explicit MultiPhaseDriveModel(MultiPhaseDriveConfig config)
        : config_(std::move(config)),
          adapter_(MotorAdapter::build(config_.motor)),
          link_model_(config_.link),
          bridge_model_(config_.bridge),
          braking_model_(config_.braking) {
        if (adapter_.kind != MotorKind::Stepper &&
            adapter_.kind != MotorKind::Srm &&
            adapter_.kind != MotorKind::Bldc) {
            throw std::invalid_argument(
                "MultiPhaseDriveModel requires a stepper, SRM or BLDC model");
        }
        if (adapter_.voltage_inputs.size() !=
            static_cast<std::size_t>(config_.bridge.phase_count)) {
            throw std::invalid_argument(
                "bridge phase count does not match the motor phase count");
        }
        if (!(config_.source.series_resistance > 0.0)) {
            throw std::invalid_argument(
                "multiphase drive requires a non-zero source series "
                "resistance");
        }
        validate_source_link_step(
            config_.simulation_step_s,
            config_.source.series_resistance + config_.link.esr(),
            config_.link.capacitance());
        if (config_.bridge.mode == BridgeMode::Explicit) {
            if (!(config_.simulation_step_s > 0.0)) {
                throw std::invalid_argument(
                    "explicit bridge switching requires the simulation step");
            }
            config_.bridge.switching.validate_step(config_.simulation_step_s);
        }
        if (config_.has_braking) config_.braking.validate();
        motor_state_count_ = adapter_.state_count;
        phase_count_ = static_cast<std::size_t>(config_.bridge.phase_count);
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "multiphase_drive";
        result.states.push_back({"bus_voltage", "V"});
        for (const auto& state : adapter_.schema.states) {
            result.states.push_back(state);
        }
        result.inputs = {{"external_load_torque", "N m"},
                         {"stage_enable", "1"},
                         {"source_enable", "1"},
                         {"brake_enable", "1"},
                         {"regen_allowed", "1"},
                         {"bleed_enable", "1"}};
        for (std::size_t k = 0; k < phase_count_; ++k) {
            result.inputs.push_back(
                {"phase_" + std::to_string(k + 1) + "_duty", "1"});
        }
        result.outputs = {{"bus_voltage", "V"},
                          {"source_current", "A"},
                          {"source_power", "W"},
                          {"source_loss", "W"},
                          {"bus_stored_energy", "J"},
                          {"bridge_bus_current", "A"},
                          {"bridge_conduction_loss", "W"},
                          {"bridge_switching_loss", "W"},
                          {"brake_power", "W"},
                          {"energy_residual_rate", "W"},
                          {"overvoltage", "1"},
                          {"undervoltage", "1"},
                          {"overcurrent", "1"},
                          {"shoot_through", "1"},
                          {"open_circuit", "1"},
                          {"regenerative_path", "1"}};
        for (const auto& output : adapter_.schema.outputs) {
            result.outputs.push_back({"motor_" + output.name, output.unit});
        }
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1 + motor_state_count_, 0.0);
        state[0] = config_.link.initial_voltage;
        sim::State motor_state(motor_state_count_, 0.0);
        sim::Inputs motor_inputs(adapter_.schema.inputs.size(), 0.0);
        config_.motor->initialize(motor_state, motor_inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            state[1 + i] = motor_state[i];
        }
        inputs.assign(6 + phase_count_, 0.0);
        inputs[1] = 1.0;
        inputs[2] = 1.0;
        inputs[3] = 0.0;
        inputs[4] = 0.0;
        inputs[5] = 1.0;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1 + motor_state_count_,
                     "multiphase drive state");
        require_size(inputs.size(), 6 + phase_count_,
                     "multiphase drive inputs");
        require_size(derivative.size(), 1 + motor_state_count_,
                     "multiphase drive derivative");
        const Computation computation = compute(time_s, state, inputs);
        derivative[0] = computation.link.capacitor_current /
                        config_.link.capacitance();
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            derivative[1 + i] = computation.motor_derivative[i];
        }
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const Computation computation = compute(time_s, state, inputs);
        outputs.assign(schema().outputs.size(), 0.0);
        outputs[0] = computation.link.terminal_voltage;
        outputs[1] = computation.source_current;
        outputs[2] = computation.source_power;
        outputs[3] = computation.source_loss;
        outputs[4] = computation.link.stored_energy;
        outputs[5] = computation.bridge.bus_current;
        outputs[6] = computation.bridge.conduction_loss;
        outputs[7] = computation.bridge.switching_loss;
        outputs[8] = computation.brake.dissipated_power;
        outputs[9] = computation.energy_residual_rate;
        outputs[10] = computation.link.overvoltage ? 1.0 : 0.0;
        outputs[11] = computation.link.undervoltage ? 1.0 : 0.0;
        outputs[12] = computation.overcurrent ? 1.0 : 0.0;
        outputs[13] = computation.bridge.shoot_through ? 1.0 : 0.0;
        outputs[14] = computation.bridge.open_circuit ? 1.0 : 0.0;
        outputs[15] = computation.regenerative_path ? 1.0 : 0.0;
        for (std::size_t i = 0; i < computation.motor_outputs.size(); ++i) {
            outputs[16 + i] = computation.motor_outputs[i];
        }
    }

private:
    struct Computation {
        double source_current = 0.0;
        double source_power = 0.0;
        double source_loss = 0.0;
        double energy_residual_rate = 0.0;
        bool overcurrent = false;
        bool regenerative_path = false;
        DcLinkResult link;
        MultiPhaseBridgeResult bridge;
        BrakingResult brake;
        std::vector<double> motor_derivative;
        std::vector<double> motor_outputs;
    };

    [[nodiscard]] Computation compute(double time_s, const sim::State& state,
                                      const sim::Inputs& inputs) const {
        Computation result;
        const double capacitor_voltage = state[0];
        sim::State motor_state(motor_state_count_, 0.0);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            motor_state[i] = state[1 + i];
        }
        sim::Inputs motor_inputs(adapter_.schema.inputs.size(), 0.0);
        result.motor_derivative.assign(motor_state_count_, 0.0);
        result.motor_outputs.assign(adapter_.schema.outputs.size(), 0.0);

        const FaultState faults = config_.faults.state_at(time_s);
        const bool source_enabled = inputs[2] >= 0.5;
        const bool stage_enabled = inputs[1] >= 0.5;
        const bool brake_enabled = inputs[3] >= 0.5 && config_.has_braking;
        const bool regen_allowed = inputs[4] >= 0.5;
        const bool bleed_enabled = inputs[5] >= 0.5;
        const double open_circuit_voltage =
            faults.power_loss ? 0.0 : config_.source.open_circuit_voltage;

        sim::Inputs zero_inputs(adapter_.schema.inputs.size(), 0.0);
        sim::Outputs initial_outputs(adapter_.schema.outputs.size(), 0.0);
        config_.motor->outputs(time_s, motor_state, zero_inputs,
                               initial_outputs);
        std::vector<double> currents =
            adapter_.phase_currents(initial_outputs, motor_state,
                                    config_.motor_pole_pairs);
        if (currents.size() != phase_count_) {
            throw std::logic_error(
                "multiphase drive received an unexpected phase count");
        }
        std::vector<double> duties(phase_count_, 0.0);
        for (std::size_t k = 0; k < phase_count_; ++k) {
            duties[k] = inputs[6 + k];
            if (faults.phase_lost(static_cast<int>(k))) currents[k] = 0.0;
        }
        std::vector<LegFaultState> legs;
        if (config_.bridge.full_bridge) {
            legs.reserve(2 * phase_count_);
            for (std::size_t k = 0; k < phase_count_; ++k) {
                legs.push_back(faults.leg(static_cast<int>(2 * k)));
                legs.push_back(faults.leg(static_cast<int>(2 * k + 1)));
            }
        } else {
            legs.reserve(phase_count_);
            for (std::size_t k = 0; k < phase_count_; ++k) {
                legs.push_back(faults.leg(static_cast<int>(k)));
            }
        }

        MultiPhaseBridgeResult bridge;
        BrakingResult brake;
        const auto stage_at = [&](double terminal) {
            brake = config_.has_braking
                        ? braking_model_.evaluate(terminal, brake_enabled)
                        : BrakingResult{};
            bridge = bridge_model_.evaluate(
                time_s, terminal, currents.data(), duties.data(),
                stage_enabled, legs.data());
            for (std::size_t k = 0; k < phase_count_; ++k) {
                if (faults.phase_lost(static_cast<int>(k))) {
                    bridge.phase_voltage[k] = 0.0;
                    bridge.open_circuit = true;
                }
            }
            return bridge.bus_current + brake.bus_current;
        };
        const DcFrontEndSolution front = solve_dc_front_end(
            config_.source, link_model_, capacitor_voltage, source_enabled,
            bleed_enabled, open_circuit_voltage, stage_at);
        const double terminal_voltage = front.terminal_voltage;

        for (std::size_t k = 0; k < phase_count_; ++k) {
            motor_inputs[adapter_.voltage_inputs[k]] =
                bridge.phase_voltage[k];
        }
        if (adapter_.floating_input != MotorAdapter::kMissing) {
            // Six-step operation leaves exactly one phase open; a full-bridge
            // leg commanded to zero differential duty is that open phase. If
            // the stage is off, or zero or more than one legs are neutral, no
            // phase is declared open.
            int floating = -1;
            if (stage_enabled && config_.bridge.full_bridge) {
                for (std::size_t k = 0; k < phase_count_; ++k) {
                    if (std::abs(duties[k] - 0.5) <= 1.0e-9) {
                        if (floating >= 0) {
                            floating = -1;
                            break;
                        }
                        floating = static_cast<int>(k);
                    }
                }
            }
            motor_inputs[adapter_.floating_input] =
                static_cast<double>(floating);
        }
        motor_inputs[adapter_.load_torque_input] = inputs[0];
        config_.motor->derivative(time_s, motor_state, motor_inputs,
                                  result.motor_derivative);
        config_.motor->outputs(time_s, motor_state, motor_inputs,
                               result.motor_outputs);

        double max_current = 0.0;
        for (double current : currents) {
            max_current = std::max(max_current, std::abs(current));
        }
        result.source_current = front.source_current;
        result.source_power = front.source_power;
        result.source_loss = front.source_loss;
        result.overcurrent =
            std::isfinite(config_.overcurrent_threshold) &&
            max_current > config_.overcurrent_threshold;
        result.regenerative_path = regen_allowed || brake.regenerative_path;
        result.link = front.link;
        result.bridge = bridge;
        result.brake = brake;
        const double electrical_power =
            result.motor_outputs[adapter_.electrical_power_output];
        const double stored_rate =
            capacitor_voltage * front.link.capacitor_current;
        result.energy_residual_rate =
            front.source_power - electrical_power -
            (bridge.conduction_loss + bridge.switching_loss) -
            (front.link.esr_loss + front.link.bleed_loss) -
            brake.dissipated_power - stored_rate;
        (void)terminal_voltage;
        return result;
    }

    MultiPhaseDriveConfig config_;
    MotorAdapter adapter_;
    DcLinkModel link_model_;
    MultiPhaseBridgeModel bridge_model_;
    BrakingModel braking_model_;
    std::size_t motor_state_count_ = 0;
    std::size_t phase_count_ = 0;
};

}  // namespace controlcore::power
