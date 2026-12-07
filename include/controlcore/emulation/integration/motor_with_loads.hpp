#pragma once

#include "controlcore/emulation/actuators/holding_brake.hpp"
#include "controlcore/emulation/common/schema.hpp"
#include "controlcore/emulation/loads/mechanical_load.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::emulation {

struct MotorWithLoadsConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    bool has_load = true;
    MechanicalLoadParameters load = reference_fan_load();
    bool has_brake = false;
    HoldingBrakeParameters brake = reference_holding_brake();
    double simulation_step_s = 0.0;
    ParameterMetadata metadata;
};

// Adds B9 mechanical load and brake torques to the B7 external load port. The
// motor model and its contract are unchanged.
class MotorWithLoadsModel final : public sim::PhysicalModel {
public:
    explicit MotorWithLoadsModel(MotorWithLoadsConfig config)
        : config_(std::move(config)),
          load_(config_.has_load ? std::make_unique<MechanicalLoadModel>(
                                       config_.load)
                                 : nullptr),
          brake_(config_.has_brake
                     ? std::make_unique<HoldingBrakeModel>(config_.brake)
                     : nullptr) {
        if (!config_.motor) {
            throw std::invalid_argument("load composite requires a motor");
        }
        motor_schema_ = config_.motor->schema();
        motor_state_count_ = motor_schema_.states.size();
        load_torque_input_ =
            find_input(motor_schema_, "external_load_torque");
        speed_output_ = find_output(motor_schema_, "rotor_speed");
        position_state_ = find_first_named(motor_schema_, PortKind::State,
                                           {"rotor_angle"});
        if (!(config_.simulation_step_s > 0.0)) {
            throw std::invalid_argument("load composite requires the step");
        }
        if (brake_) {
            const double tau = std::min(config_.brake.engage_time_s,
                                        config_.brake.release_time_s);
            require_condition(
                config_.simulation_step_s <= tau / 5.0,
                "simulation step does not resolve the brake dynamics");
        }
        brake_offset_ = motor_state_count_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "motor_with_loads";
        for (const auto& state : motor_schema_.states) {
            result.states.push_back(state);
        }
        if (brake_) result.states.push_back({"brake_torque_magnitude", "N m"});
        result.inputs = motor_schema_.inputs;
        result.inputs.push_back({"load_enable", "1"});
        result.inputs.push_back({"brake_command", "1"});
        for (const auto& output : motor_schema_.outputs) {
            result.outputs.push_back({"motor_" + output.name, output.unit});
        }
        result.outputs.push_back({"load_torque", "N m"});
        result.outputs.push_back({"load_jammed", "1"});
        result.outputs.push_back({"load_lost", "1"});
        result.outputs.push_back({"load_stuck", "1"});
        result.outputs.push_back({"load_fault", "1"});
        if (brake_) {
            result.outputs.push_back({"brake_applied_torque", "N m"});
            result.outputs.push_back({"brake_torque_magnitude", "N m"});
            result.outputs.push_back({"brake_coil_current", "A"});
            result.outputs.push_back({"brake_engaged", "1"});
            result.outputs.push_back({"brake_released", "1"});
            result.outputs.push_back({"brake_valid", "1"});
            result.outputs.push_back({"brake_fault", "1"});
            result.outputs.push_back({"brake_stuck", "1"});
        }
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(motor_state_count_ + (brake_ ? 1 : 0), 0.0);
        inputs.assign(motor_schema_.inputs.size() + 2, 0.0);
        sim::State motor_state(motor_state_count_, 0.0);
        sim::Inputs motor_inputs(motor_schema_.inputs.size(), 0.0);
        config_.motor->initialize(motor_state, motor_inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            state[i] = motor_state[i];
        }
        for (std::size_t i = 0; i < motor_inputs.size(); ++i) {
            inputs[i] = motor_inputs[i];
        }
        inputs[motor_schema_.inputs.size()] = 1.0;  // load enabled
        inputs[motor_schema_.inputs.size() + 1] = 0.0;  // brake engaged
        if (brake_) {
            sim::State brake_state;
            sim::Inputs brake_inputs;
            brake_->initialize(brake_state, brake_inputs);
            state[brake_offset_] = brake_state[0];
        }
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), motor_state_count_ + (brake_ ? 1 : 0),
                     "load composite state");
        require_size(inputs.size(), motor_schema_.inputs.size() + 2,
                     "load composite inputs");
        require_size(derivative.size(), motor_state_count_ + (brake_ ? 1 : 0),
                     "load composite derivative");
        const Computation computation = compute(time_s, state, inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            derivative[i] = computation.motor_derivative[i];
        }
        if (brake_) derivative[brake_offset_] = computation.brake_derivative;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const Computation computation = compute(time_s, state, inputs);
        outputs.assign(schema().outputs.size(), 0.0);
        std::size_t index = 0;
        for (double value : computation.motor_outputs) {
            outputs[index++] = value;
        }
        outputs[index++] = computation.load_torque;
        outputs[index++] = computation.load_jammed ? 1.0 : 0.0;
        outputs[index++] = computation.load_lost ? 1.0 : 0.0;
        outputs[index++] = computation.load_stuck ? 1.0 : 0.0;
        outputs[index++] = computation.load_fault ? 1.0 : 0.0;
        if (brake_) {
            outputs[index++] = computation.brake.applied_torque;
            outputs[index++] = computation.brake.torque_magnitude;
            outputs[index++] = computation.brake.coil_current;
            outputs[index++] = computation.brake.engaged ? 1.0 : 0.0;
            outputs[index++] = computation.brake.released ? 1.0 : 0.0;
            outputs[index++] = computation.brake.valid ? 1.0 : 0.0;
            outputs[index++] = computation.brake.fault ? 1.0 : 0.0;
            outputs[index++] = computation.brake.stuck ? 1.0 : 0.0;
        }
    }

private:
    struct Computation {
        std::vector<double> motor_derivative;
        std::vector<double> motor_outputs;
        double brake_derivative = 0.0;
        double load_torque = 0.0;
        bool load_jammed = false;
        bool load_lost = false;
        bool load_stuck = false;
        bool load_fault = false;
        HoldingBrakeResult brake;
    };

    [[nodiscard]] Computation compute(double time_s, const sim::State& state,
                                      const sim::Inputs& inputs) const {
        Computation result;
        sim::State motor_state(motor_state_count_, 0.0);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            motor_state[i] = state[i];
        }
        sim::Inputs motor_inputs(motor_schema_.inputs.size(), 0.0);
        for (std::size_t i = 0; i < motor_inputs.size(); ++i) {
            motor_inputs[i] = inputs[i];
        }
        result.motor_derivative.assign(motor_state_count_, 0.0);
        result.motor_outputs.assign(motor_schema_.outputs.size(), 0.0);
        config_.motor->outputs(time_s, motor_state, motor_inputs,
                               result.motor_outputs);
        const double speed = result.motor_outputs[speed_output_];
        const double position =
            position_state_ != static_cast<std::size_t>(-1)
                ? motor_state[position_state_]
                : 0.0;

        if (load_ && inputs[motor_schema_.inputs.size()] >= 0.5) {
            const MechanicalLoadResult load_result =
                load_->evaluate(time_s, speed, position);
            result.load_torque = load_result.torque;
            result.load_jammed = load_result.jammed;
            result.load_lost = load_result.lost;
            result.load_stuck = load_result.stuck;
            result.load_fault = load_result.fault;
        }
        const double brake_command = inputs[motor_schema_.inputs.size() + 1];
        double brake_torque = 0.0;
        if (brake_) {
            result.brake = brake_->evaluate(
                time_s, state[brake_offset_], brake_command,
                config_.brake.supply_voltage, speed, result.load_torque);
            brake_torque = result.brake.applied_torque;
        }
        motor_inputs[load_torque_input_] +=
            result.load_torque + brake_torque;
        config_.motor->derivative(time_s, motor_state, motor_inputs,
                                  result.motor_derivative);
        if (brake_) {
            sim::Inputs brake_inputs = {
                brake_command, config_.brake.supply_voltage, speed};
            sim::State brake_state = {state[brake_offset_]};
            sim::State brake_derivative(1, 0.0);
            brake_->derivative(time_s, brake_state, brake_inputs,
                               brake_derivative);
            result.brake_derivative = brake_derivative[0];
        }
        return result;
    }

    MotorWithLoadsConfig config_;
    sim::ModelSchema motor_schema_;
    std::unique_ptr<MechanicalLoadModel> load_;
    std::unique_ptr<HoldingBrakeModel> brake_;
    std::size_t motor_state_count_ = 0;
    std::size_t brake_offset_ = 0;
    std::size_t load_torque_input_ = 0;
    std::size_t speed_output_ = 0;
    std::size_t position_state_ = static_cast<std::size_t>(-1);
};

}  // namespace controlcore::emulation
