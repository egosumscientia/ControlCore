#pragma once

#include "controlcore/power/braking/braking.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/faults/faults.hpp"
#include "controlcore/power/h_bridges/h_bridge.hpp"
#include "controlcore/power/sources/sources.hpp"
#include "controlcore/power/integration/front_ends.hpp"
#include "controlcore/power/integration/motor_adapter.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::power {

struct DcDriveConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    DcSourceParameters source;
    DcLinkParameters link;
    BridgeParameters bridge;
    BrakingParameters braking;
    bool has_braking = false;
    FaultSchedule faults;
    double overcurrent_threshold = kInfiniteCurrent;  // A
    double simulation_step_s = 0.0;  // s, required for explicit switching
    ParameterMetadata metadata;
};

// Composite DC drive: source -> DC link -> H-bridge -> B7 DC motor, with an
// optional braking actuator. B6 is not modified; this class is a PhysicalModel.
class DcMotorDriveModel final : public sim::PhysicalModel {
public:
    explicit DcMotorDriveModel(DcDriveConfig config)
        : config_(std::move(config)),
          adapter_(MotorAdapter::build(config_.motor)),
          link_model_(config_.link),
          bridge_model_(config_.bridge),
          braking_model_(config_.braking) {
        config_.source.validate();
        if (adapter_.kind != MotorKind::Dc) {
            throw std::invalid_argument(
                "DcMotorDriveModel requires a DC motor model");
        }
        if (!(config_.source.series_resistance > 0.0)) {
            throw std::invalid_argument(
                "DC drive requires a non-zero source series resistance for an "
                "explicit source/link coupling");
        }
        validate_source_link_step(
            config_.simulation_step_s,
            config_.source.series_resistance + config_.link.esr(),
            config_.link.capacitance());
        if (config_.bridge.mode == BridgeMode::Explicit) {
            if (!(config_.simulation_step_s > 0.0)) {
                throw std::invalid_argument(
                    "explicit switching requires the simulation step");
            }
            config_.bridge.switching.validate_step(config_.simulation_step_s);
        }
        if (config_.has_braking) config_.braking.validate();
        motor_state_count_ = adapter_.state_count;
    }

    [[nodiscard]] const MotorAdapter& motor_adapter() const noexcept {
        return adapter_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "dc_motor_drive";
        result.states.push_back({"bus_voltage", "V"});
        for (const auto& state : adapter_.schema.states) {
            result.states.push_back(state);
        }
        result.inputs = {{"external_load_torque", "N m"},
                         {"duty", "1"},
                         {"stage_enable", "1"},
                         {"source_enable", "1"},
                         {"brake_enable", "1"},
                         {"regen_allowed", "1"},
                         {"bleed_enable", "1"},
                         {"field_voltage", "V"}};
        result.outputs = {{"bus_voltage", "V"},
                          {"source_current", "A"},
                          {"source_power", "W"},
                          {"source_loss", "W"},
                          {"bus_stored_energy", "J"},
                          {"bridge_output_voltage", "V"},
                          {"bridge_bus_current", "A"},
                          {"bridge_conduction_loss", "W"},
                          {"bridge_switching_loss", "W"},
                          {"brake_power", "W"},
                          {"energy_residual_rate", "W"},
                          {"overvoltage", "1"},
                          {"undervoltage", "1"},
                          {"overcurrent", "1"},
                          {"shoot_through", "1"},
                          {"freewheeling", "1"},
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
        inputs.assign(8, 0.0);
        inputs[1] = 0.5;
        inputs[2] = 1.0;
        inputs[3] = 1.0;
        inputs[4] = 0.0;
        inputs[5] = 0.0;
        inputs[6] = 1.0;
        inputs[7] = 0.0;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1 + motor_state_count_, "DC drive state");
        require_size(inputs.size(), 8, "DC drive inputs");
        require_size(derivative.size(), 1 + motor_state_count_,
                     "DC drive derivative");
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
        outputs[5] = computation.bridge.output_voltage;
        outputs[6] = computation.bridge.bus_current;
        outputs[7] = computation.bridge.conduction_loss;
        outputs[8] = computation.bridge.switching_loss;
        outputs[9] = computation.brake.dissipated_power;
        outputs[10] = computation.energy_residual_rate;
        outputs[11] = computation.link.overvoltage ? 1.0 : 0.0;
        outputs[12] = computation.link.undervoltage ? 1.0 : 0.0;
        outputs[13] = computation.overcurrent ? 1.0 : 0.0;
        outputs[14] = computation.bridge.shoot_through ? 1.0 : 0.0;
        outputs[15] = computation.bridge.freewheeling ? 1.0 : 0.0;
        outputs[16] = computation.regenerative_path ? 1.0 : 0.0;
        for (std::size_t i = 0; i < computation.motor_outputs.size(); ++i) {
            outputs[17 + i] = computation.motor_outputs[i];
        }
    }

private:
    struct Computation {
        double source_current = 0.0;
        double source_power = 0.0;
        double source_loss = 0.0;
        bool regenerative_path = false;
        bool overcurrent = false;
        double energy_residual_rate = 0.0;
        DcLinkResult link;
        BridgeResult bridge;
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
        const bool source_enabled = inputs[3] >= 0.5;
        const bool stage_enabled = inputs[2] >= 0.5;
        const bool brake_enabled = inputs[4] >= 0.5 && config_.has_braking;
        const bool regen_allowed = inputs[5] >= 0.5;
        const bool bleed_enabled = inputs[6] >= 0.5;
        const double open_circuit_voltage =
            faults.power_loss ? 0.0 : config_.source.open_circuit_voltage;
        const double armature_current =
            motor_state[adapter_.armature_current_state];
        double duty = std::clamp(inputs[1], 0.0, 1.0);
        if (!regen_allowed && (2.0 * duty - 1.0) * armature_current < 0.0) {
            duty = 0.5;  // freewheel instead of returning energy to the bus
        }

        BridgeResult bridge;
        BrakingResult brake;
        const DcFrontEndSolution front_end = solve_dc_front_end(
            config_.source, link_model_, capacitor_voltage, source_enabled,
            bleed_enabled, open_circuit_voltage, [&](double terminal) {
                brake = config_.has_braking
                            ? braking_model_.evaluate(terminal, brake_enabled)
                            : BrakingResult{};
                bridge = bridge_model_.evaluate(
                    time_s, terminal, armature_current, duty, stage_enabled,
                    faults.leg(0), faults.leg(1));
                return bridge.bus_current + brake.bus_current;
            });
        const DcLinkResult& link = front_end.link;

        result.source_current = front_end.source_current;
        result.source_power = front_end.source_power;
        result.source_loss = front_end.source_loss;
        result.regenerative_path = regen_allowed || brake.regenerative_path;
        result.overcurrent =
            std::isfinite(config_.overcurrent_threshold) &&
            std::abs(armature_current) > config_.overcurrent_threshold;
        result.link = link;
        result.bridge = bridge;
        result.brake = brake;

        if (adapter_.field_voltage_input != MotorAdapter::kMissing) {
            motor_inputs[adapter_.field_voltage_input] = inputs[7];
        }
        motor_inputs[adapter_.voltage_inputs[0]] = bridge.output_voltage;
        motor_inputs[adapter_.load_torque_input] = inputs[0];
        config_.motor->derivative(time_s, motor_state, motor_inputs,
                                  result.motor_derivative);
        config_.motor->outputs(time_s, motor_state, motor_inputs,
                               result.motor_outputs);

        const double electrical_power =
            result.motor_outputs[adapter_.electrical_power_output];
        const double stored_rate =
            config_.link.capacitance() * capacitor_voltage *
            (link.capacitor_current / config_.link.capacitance());
        result.energy_residual_rate =
            result.source_power - electrical_power -
            (bridge.conduction_loss + bridge.switching_loss) -
            (link.esr_loss + link.bleed_loss) - brake.dissipated_power -
            stored_rate;
        return result;
    }

    DcDriveConfig config_;
    MotorAdapter adapter_;
    DcLinkModel link_model_;
    HBridgeModel bridge_model_;
    BrakingModel braking_model_;
    std::size_t motor_state_count_ = 0;
};

}  // namespace controlcore::power
