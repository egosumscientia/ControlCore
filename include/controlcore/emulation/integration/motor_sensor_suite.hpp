#pragma once

#include "controlcore/emulation/common/schema.hpp"
#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/emulation/sensors/encoder.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::emulation {

struct MotorSensorSuiteConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    bool has_encoder = true;
    EncoderParameters encoder = reference_encoder();
    AnalogSensorParameters current_sensor = reference_current_sensor();
    AnalogSensorParameters voltage_sensor = reference_voltage_sensor();
    AnalogSensorParameters temperature_sensor = reference_temperature_sensor();
    double simulation_step_s = 0.0;
    ParameterMetadata metadata;
};

// Wraps an unmodified B7 motor and exposes its electrical/mechanical outputs
// through B9 sensors. The motor contract and B6 are unchanged.
class MotorSensorSuiteModel final : public sim::PhysicalModel {
public:
    explicit MotorSensorSuiteModel(MotorSensorSuiteConfig config)
        : config_(std::move(config)),
          encoder_(config_.has_encoder
                       ? std::make_unique<IncrementalEncoderModel>(
                             config_.encoder)
                       : nullptr),
          current_sensor_(config_.current_sensor),
          voltage_sensor_(config_.voltage_sensor),
          temperature_sensor_(config_.temperature_sensor) {
        if (!config_.motor) {
            throw std::invalid_argument("sensor suite requires a motor");
        }
        motor_schema_ = config_.motor->schema();
        motor_state_count_ = motor_schema_.states.size();
        voltage_input_ = find_input_named_or_unit(
            motor_schema_, {"armature_voltage", "phase_a_voltage"}, "V");
        current_output_ = find_output_named_or_unit(
            motor_schema_,
            {"armature_current", "phase_a_current", "stator_q_current"}, "A");
        temperature_output_ = find_output_named_or_unit(
            motor_schema_,
            {"winding_temperature", "stator_temperature", "frame_temperature"},
            "K");
        speed_output_ = find_output(motor_schema_, "rotor_speed");
        if (!(config_.simulation_step_s > 0.0)) {
            throw std::invalid_argument("sensor suite requires the step");
        }
        if (encoder_) encoder_->parameters().validate_step(
            config_.simulation_step_s);
        current_sensor_.parameters().validate_step(config_.simulation_step_s);
        voltage_sensor_.parameters().validate_step(config_.simulation_step_s);
        temperature_sensor_.parameters().validate_step(
            config_.simulation_step_s);
        encoder_offset_ = motor_state_count_;
        current_offset_ = encoder_offset_ + (encoder_ ? 1 : 0);
        voltage_offset_ = current_offset_ + 1;
        temperature_offset_ = voltage_offset_ + 1;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "motor_sensor_suite";
        for (const auto& state : motor_schema_.states) {
            result.states.push_back(state);
        }
        if (encoder_) result.states.push_back({"encoder_count", "count"});
        result.states.push_back(
            {"current_measured", config_.current_sensor.unit});
        result.states.push_back(
            {"voltage_measured", config_.voltage_sensor.unit});
        result.states.push_back(
            {"temperature_measured", config_.temperature_sensor.unit});
        result.inputs = motor_schema_.inputs;
        for (const auto& output : motor_schema_.outputs) {
            result.outputs.push_back({"motor_" + output.name, output.unit});
        }
        if (encoder_) {
            result.outputs.push_back({"encoder_count", "count"});
            result.outputs.push_back({"encoder_position_rad", "rad"});
            result.outputs.push_back({"encoder_channel_a", "1"});
            result.outputs.push_back({"encoder_channel_b", "1"});
            result.outputs.push_back({"encoder_index_pulse", "1"});
            result.outputs.push_back({"encoder_direction", "1"});
            result.outputs.push_back({"encoder_quadrature_state", "1"});
            result.outputs.push_back({"encoder_valid", "1"});
            result.outputs.push_back({"encoder_stuck", "1"});
            result.outputs.push_back({"encoder_fault", "1"});
        }
        const AnalogSensorParameters* sensors[3] = {
            &config_.current_sensor, &config_.voltage_sensor,
            &config_.temperature_sensor};
        const char* prefixes[3] = {"current", "voltage", "temperature"};
        for (int k = 0; k < 3; ++k) {
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_measured_value",
                 sensors[k]->unit});
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_valid", "1"});
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_saturated", "1"});
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_out_of_range", "1"});
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_stuck", "1"});
            result.outputs.push_back(
                {std::string(prefixes[k]) + "_fault", "1"});
        }
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(temperature_offset_ + 1, 0.0);
        inputs.assign(motor_schema_.inputs.size(), 0.0);
        sim::State motor_state(motor_state_count_, 0.0);
        sim::Inputs motor_inputs(motor_schema_.inputs.size(), 0.0);
        config_.motor->initialize(motor_state, motor_inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            state[i] = motor_state[i];
        }
        for (std::size_t i = 0; i < motor_inputs.size(); ++i) {
            inputs[i] = motor_inputs[i];
        }
        if (encoder_) {
            sim::State sensor_state;
            sim::Inputs sensor_inputs;
            encoder_->initialize(sensor_state, sensor_inputs);
            state[encoder_offset_] = sensor_state[0];
        }
        initialize_sensor(state, current_offset_, current_sensor_);
        initialize_sensor(state, voltage_offset_, voltage_sensor_);
        initialize_sensor(state, temperature_offset_, temperature_sensor_);
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), temperature_offset_ + 1,
                     "sensor suite state");
        require_size(inputs.size(), motor_schema_.inputs.size(),
                     "sensor suite inputs");
        require_size(derivative.size(), temperature_offset_ + 1,
                     "sensor suite derivative");
        Computation computation = compute(time_s, state, inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            derivative[i] = computation.motor_derivative[i];
        }
        if (encoder_) {
            derivative[encoder_offset_] = computation.encoder_derivative;
        }
        derivative[current_offset_] = computation.current_derivative;
        derivative[voltage_offset_] = computation.voltage_derivative;
        derivative[temperature_offset_] =
            computation.temperature_derivative;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        Computation computation = compute(time_s, state, inputs);
        outputs.assign(schema().outputs.size(), 0.0);
        std::size_t index = 0;
        for (double value : computation.motor_outputs) {
            outputs[index++] = value;
        }
        if (encoder_) {
            for (double value : computation.encoder_outputs) {
                outputs[index++] = value;
            }
        }
        for (double value : computation.current_outputs) outputs[index++] = value;
        for (double value : computation.voltage_outputs) outputs[index++] = value;
        for (double value : computation.temperature_outputs) {
            outputs[index++] = value;
        }
    }

private:
    struct Computation {
        std::vector<double> motor_derivative;
        std::vector<double> motor_outputs;
        double encoder_derivative = 0.0;
        std::vector<double> encoder_outputs;
        double current_derivative = 0.0;
        double voltage_derivative = 0.0;
        double temperature_derivative = 0.0;
        std::vector<double> current_outputs;
        std::vector<double> voltage_outputs;
        std::vector<double> temperature_outputs;
    };

    static void initialize_sensor(sim::State& state, std::size_t offset,
                                  const AnalogSensorModel& sensor) {
        sim::State s;
        sim::Inputs in;
        sensor.initialize(s, in);
        state[offset] = s[0];
    }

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
        const double true_current = result.motor_outputs[current_output_];
        const double true_voltage = motor_inputs[voltage_input_];
        const double true_temperature =
            result.motor_outputs[temperature_output_];
        const double true_speed = result.motor_outputs[speed_output_];

        if (encoder_) {
            sim::Inputs encoder_inputs = {true_speed};
            sim::State encoder_state = {state[encoder_offset_]};
            sim::State encoder_derivative(1, 0.0);
            encoder_->derivative(time_s, encoder_state, encoder_inputs,
                                 encoder_derivative);
            result.encoder_derivative = encoder_derivative[0];
            result.encoder_outputs.assign(10, 0.0);
            encoder_->outputs(time_s, encoder_state, encoder_inputs,
                              result.encoder_outputs);
        }
        result.current_derivative = sensor_derivative(
            time_s, current_sensor_, state[current_offset_], true_current,
            result.current_outputs);
        result.voltage_derivative = sensor_derivative(
            time_s, voltage_sensor_, state[voltage_offset_], true_voltage,
            result.voltage_outputs);
        result.temperature_derivative = sensor_derivative(
            time_s, temperature_sensor_, state[temperature_offset_],
            true_temperature, result.temperature_outputs);

        config_.motor->derivative(time_s, motor_state, motor_inputs,
                                  result.motor_derivative);
        return result;
    }

    [[nodiscard]] static double sensor_derivative(
        double time_s, const AnalogSensorModel& sensor, double state,
        double true_value, std::vector<double>& outputs) {
        sim::State sensor_state = {state};
        sim::Inputs sensor_inputs = {true_value};
        sim::State derivative(1, 0.0);
        sensor.derivative(time_s, sensor_state, sensor_inputs, derivative);
        outputs.assign(6, 0.0);
        sensor.outputs(time_s, sensor_state, sensor_inputs, outputs);
        return derivative[0];
    }

    MotorSensorSuiteConfig config_;
    sim::ModelSchema motor_schema_;
    std::unique_ptr<IncrementalEncoderModel> encoder_;
    AnalogSensorModel current_sensor_;
    AnalogSensorModel voltage_sensor_;
    AnalogSensorModel temperature_sensor_;
    std::size_t motor_state_count_ = 0;
    std::size_t encoder_offset_ = 0;
    std::size_t current_offset_ = 0;
    std::size_t voltage_offset_ = 0;
    std::size_t temperature_offset_ = 0;
    std::size_t voltage_input_ = 0;
    std::size_t current_output_ = 0;
    std::size_t temperature_output_ = 0;
    std::size_t speed_output_ = 0;
};

}  // namespace controlcore::emulation
