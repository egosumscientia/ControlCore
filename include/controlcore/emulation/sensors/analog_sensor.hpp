#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/noise.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>


namespace controlcore::emulation {

enum class SensorQuantity { Current, Voltage, Temperature, Speed, Other };

struct AnalogSensorParameters {
    SensorQuantity quantity = SensorQuantity::Other;
    std::string name = "sensor";
    std::string unit = "1";
    double gain = 1.0;
    double offset = 0.0;
    double bandwidth_hz = 0.0;  // <= 0: algebraic, no filter state
    double minimum = -kInfinite;
    double maximum = kInfinite;
    double initial_value = 0.0;
    double noise_amplitude = 0.0;
    double noise_frequency_hz = 50.0;
    std::uint64_t seed = 0;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_finite(gain, "sensor gain");
        require_finite(offset, "sensor offset");
        require_nonnegative(bandwidth_hz, "sensor bandwidth");
        require_finite(minimum, "sensor minimum");
        require_finite(maximum, "sensor maximum");
        require_condition(minimum < maximum, "sensor range is invalid");
        require_finite(initial_value, "sensor initial value");
        require_nonnegative(noise_amplitude, "sensor noise amplitude");
        require_nonnegative(noise_frequency_hz, "sensor noise frequency");
    }

    [[nodiscard]] double maximum_step_s() const noexcept {
        if (bandwidth_hz <= 0.0) return kInfinite;
        return 1.0 / (20.0 * bandwidth_hz);
    }

    void validate_step(double step_s) const {
        require_positive(step_s, "simulation step");
        if (bandwidth_hz > 0.0) {
            require_condition(
                step_s <= maximum_step_s(),
                "simulation step does not resolve the sensor bandwidth");
        }
    }
};

struct AnalogSensorResult {
    double measured_value = 0.0;
    bool valid = true;
    bool saturated = false;
    bool out_of_range = false;
    bool stuck = false;
    bool fault = false;
};

class AnalogSensorModel final : public sim::PhysicalModel {
public:
    explicit AnalogSensorModel(AnalogSensorParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const AnalogSensorParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"analog_sensor_" + parameters_.name,
                {{"measured_value", parameters_.unit}},
                {{"true_value", parameters_.unit}},
                {{"measured_value", parameters_.unit},
                 {"valid", "1"},
                 {"saturated", "1"},
                 {"out_of_range", "1"},
                 {"stuck", "1"},
                 {"fault", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(1, parameters_.initial_value);
        inputs.assign(1, 0.0);
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), 1, "analog sensor state");
        require_size(inputs.size(), 1, "analog sensor input");
        require_size(derivative.size(), 1, "analog sensor derivative");
        Target target = compute_target(time_s, inputs[0]);
        if (target.disconnected || target.stuck) {
            derivative[0] = 0.0;
            return;
        }
        if (parameters_.bandwidth_hz <= 0.0) {
            derivative[0] = 0.0;
            return;
        }
        derivative[0] = kTwoPi * parameters_.bandwidth_hz *
                        (target.value - state[0]);
    }

    [[nodiscard]] AnalogSensorResult evaluate(double time_s, double true_value,
                                              double filtered_state) const {
        Target target = compute_target(time_s, true_value);
        AnalogSensorResult result;
        result.fault = target.fault;
        if (target.disconnected) {
            result.measured_value = 0.0;
            result.valid = false;
            return result;
        }
        if (target.stuck) {
            result.measured_value = target.value;
            result.valid = false;
            result.stuck = true;
            result.out_of_range = target.forced_out_of_range;
            return result;
        }
        const double base =
            parameters_.bandwidth_hz > 0.0 ? filtered_state : target.value;
        result.measured_value =
            base + deterministic_noise(time_s,
                                       parameters_.noise_amplitude +
                                           target.extra_noise,
                                       parameters_.noise_frequency_hz,
                                       parameters_.seed);
        result.out_of_range = target.forced_out_of_range ||
                              true_value < parameters_.minimum ||
                              true_value > parameters_.maximum;
        if (result.measured_value < parameters_.minimum) {
            result.measured_value = parameters_.minimum;
        } else if (result.measured_value > parameters_.maximum) {
            result.measured_value = parameters_.maximum;
        }
        // A reading exactly at a range limit is valid; saturation requires the
        // physical value to be strictly outside the admitted interval.
        result.saturated = target.forced_out_of_range ||
                           true_value < parameters_.minimum ||
                           true_value > parameters_.maximum;
        result.valid = !target.gain_fault && !target.offset_fault &&
                       !result.out_of_range && !result.saturated;
        return result;
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const AnalogSensorResult result =
            evaluate(time_s, inputs[0], state[0]);
        outputs.assign(6, 0.0);
        outputs[0] = result.measured_value;
        outputs[1] = result.valid ? 1.0 : 0.0;
        outputs[2] = result.saturated ? 1.0 : 0.0;
        outputs[3] = result.out_of_range ? 1.0 : 0.0;
        outputs[4] = result.stuck ? 1.0 : 0.0;
        outputs[5] = result.fault ? 1.0 : 0.0;
    }

    [[nodiscard]] double maximum_step_s() const noexcept {
        return parameters_.maximum_step_s();
    }

private:
    struct Target {
        double value = 0.0;
        double extra_noise = 0.0;
        bool disconnected = false;
        bool stuck = false;
        bool gain_fault = false;
        bool offset_fault = false;
        bool forced_out_of_range = false;
        bool fault = false;
    };

    [[nodiscard]] Target compute_target(double time_s,
                                        double true_value) const {
        Target target;
        double magnitude = 0.0;
        target.disconnected = parameters_.faults.active(
            EmulationFaultType::SensorDisconnected, time_s, &magnitude);
        target.fault = target.disconnected;
        double stuck_value = 0.0;
        if (parameters_.faults.active(EmulationFaultType::SensorStuck,
                                      time_s, &stuck_value)) {
            target.stuck = true;
            target.value = stuck_value;
            target.fault = true;
        }
        double gain = parameters_.gain;
        double offset = parameters_.offset;
        if (parameters_.faults.active(EmulationFaultType::SensorGainError,
                                      time_s, &magnitude)) {
            gain *= 1.0 + magnitude;
            target.gain_fault = true;
            target.fault = true;
        }
        if (parameters_.faults.active(EmulationFaultType::SensorOffsetError,
                                      time_s, &magnitude)) {
            offset += magnitude;
            target.offset_fault = true;
            target.fault = true;
        }
        if (parameters_.faults.active(EmulationFaultType::SensorNoise,
                                      time_s, &magnitude)) {
            target.extra_noise += std::abs(magnitude);
            target.fault = true;
        }
        if (parameters_.faults.active(EmulationFaultType::SensorOutOfRange,
                                      time_s, nullptr)) {
            target.forced_out_of_range = true;
            target.fault = true;
        }
        if (!target.stuck) {
            target.value = gain * true_value + offset;
            if (target.forced_out_of_range) {
                target.value = target.value >= 0.0 ? parameters_.maximum
                                                   : parameters_.minimum;
            }
            target.fault =
                target.fault || target.value < parameters_.minimum ||
                target.value > parameters_.maximum;
        }
        return target;
    }

    AnalogSensorParameters parameters_;
};

[[nodiscard]] inline AnalogSensorParameters reference_current_sensor() {
    AnalogSensorParameters p;
    p.quantity = SensorQuantity::Current;
    p.name = "current";
    p.unit = "A";
    p.gain = 1.0;
    p.bandwidth_hz = 1000.0;
    p.minimum = -20.0;
    p.maximum = 20.0;
    p.noise_amplitude = 0.01;
    p.seed = 1;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 current sensor reference",
                  "Virtual values; not a hardware specification"};
    return p;
}

[[nodiscard]] inline AnalogSensorParameters reference_voltage_sensor() {
    AnalogSensorParameters p;
    p.quantity = SensorQuantity::Voltage;
    p.name = "voltage";
    p.unit = "V";
    p.gain = 1.0;
    p.bandwidth_hz = 1000.0;
    p.minimum = 0.0;
    p.maximum = 40.0;
    p.noise_amplitude = 0.02;
    p.seed = 2;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 voltage sensor reference",
                  "Virtual values; not a hardware specification"};
    return p;
}

[[nodiscard]] inline AnalogSensorParameters reference_temperature_sensor() {
    AnalogSensorParameters p;
    p.quantity = SensorQuantity::Temperature;
    p.name = "temperature";
    p.unit = "K";
    p.gain = 1.0;
    p.bandwidth_hz = 5.0;
    p.minimum = 233.15;
    p.maximum = 423.15;
    p.initial_value = 293.15;
    p.noise_amplitude = 0.1;
    p.seed = 3;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 temperature sensor reference",
                  "Linear virtual sensor; not an NTC/RTD curve"};
    return p;
}

[[nodiscard]] inline AnalogSensorParameters reference_speed_sensor() {
    AnalogSensorParameters p;
    p.quantity = SensorQuantity::Speed;
    p.name = "speed";
    p.unit = "rad/s";
    p.gain = 1.0;
    p.bandwidth_hz = 100.0;
    p.minimum = -400.0;
    p.maximum = 400.0;
    p.noise_amplitude = 0.1;
    p.seed = 4;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 speed sensor reference",
                  "Virtual tachometer; encoder is the primary speed source"};
    return p;
}

}  // namespace controlcore::emulation
