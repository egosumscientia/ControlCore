#pragma once

#include "controlcore/power/common/modulation.hpp"
#include "controlcore/power/common/parameters.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::power {

enum class BrakeMode {
    Freewheel,
    DynamicResistor,
    Chopper,
    Regenerative
};

struct BrakingParameters {
    BrakeMode mode = BrakeMode::Freewheel;
    double resistance = 0.0;              // ohm, brake resistor
    double chopper_on_voltage = 0.0;      // V
    double chopper_full_on_voltage = 0.0; // V
    double max_absorption_current = kInfiniteCurrent;  // A
    double max_bus_voltage = kInfiniteCurrent;         // V
    SwitchingParameters switching;
    SemiconductorParameters switch_device = reference_ideal_switch();
    ParameterMetadata metadata;

    void validate() const {
        if (mode == BrakeMode::DynamicResistor ||
            mode == BrakeMode::Chopper) {
            require_positive(resistance, "braking resistance");
        }
        if (mode == BrakeMode::Chopper) {
            require_condition(chopper_full_on_voltage >
                                  chopper_on_voltage,
                              "chopper full-on voltage must exceed on voltage");
        }
        if (std::isfinite(max_absorption_current)) {
            require_positive(max_absorption_current,
                             "maximum absorption current");
        }
        require_condition(max_bus_voltage > 0.0,
                          "maximum bus voltage must be positive");
        switching.validate();
        switch_device.validate();
    }
};

struct BrakingResult {
    double bus_current = 0.0;       // A, positive into the brake
    double resistor_power = 0.0;    // W
    double switch_loss = 0.0;       // W
    double dissipated_power = 0.0;  // W
    double duty = 0.0;
    bool active = false;
    bool overvoltage = false;
    bool regenerative_path = false;
};

// Braking actuator. The chopper duty is a proportional voltage controller, not
// a protection function: the protection response belongs to B15.
class BrakingModel final : public sim::PhysicalModel {
public:
    explicit BrakingModel(BrakingParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const BrakingParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"braking",
                {},
                {{"bus_voltage", "V"}, {"enable", "1"}},
                {{"bus_current", "A"},
                 {"resistor_power", "W"},
                 {"switch_loss", "W"},
                 {"dissipated_power", "W"},
                 {"duty", "1"},
                 {"active", "1"},
                 {"overvoltage", "1"},
                 {"regenerative_path", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(2, 0.0);
        inputs[1] = 1.0;
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] BrakingResult evaluate(double bus_voltage,
                                         bool enabled) const noexcept {
        BrakingResult result;
        result.overvoltage =
            std::abs(bus_voltage) > parameters_.max_bus_voltage;
        if (!enabled) return result;
        switch (parameters_.mode) {
            case BrakeMode::Freewheel:
                return result;
            case BrakeMode::DynamicResistor: {
                double current = bus_voltage / parameters_.resistance;
                const double magnitude = std::abs(current);
                if (std::isfinite(parameters_.max_absorption_current) &&
                    magnitude > parameters_.max_absorption_current) {
                    current = sign_of(current) *
                              parameters_.max_absorption_current;
                }
                result.bus_current = current;
                result.resistor_power =
                    current * current * parameters_.resistance;
                result.dissipated_power = result.resistor_power;
                result.active = std::abs(current) > 0.0;
                result.regenerative_path = true;
                return result;
            }
            case BrakeMode::Chopper: {
                const double span = parameters_.chopper_full_on_voltage -
                                    parameters_.chopper_on_voltage;
                const double commanded = std::clamp(
                    (bus_voltage - parameters_.chopper_on_voltage) / span,
                    0.0, 1.0);
                result.regenerative_path = true;
                if (commanded > 0.0 &&
                    std::abs(bus_voltage) > 1.0e-12) {
                    const double on_current =
                        bus_voltage / parameters_.resistance;
                    const double desired_average = commanded * on_current;
                    double average = desired_average;
                    if (std::isfinite(parameters_.max_absorption_current) &&
                        std::abs(average) >
                            parameters_.max_absorption_current) {
                        average = sign_of(average) *
                                  parameters_.max_absorption_current;
                    }
                    const double effective_duty =
                        on_current != 0.0 ? average / on_current : 0.0;
                    result.duty = std::clamp(effective_duty, 0.0, 1.0);
                    result.active = std::abs(average) > 0.0;
                    result.resistor_power = bus_voltage * average;
                    const double switch_current = std::abs(on_current);
                    result.switch_loss =
                        std::abs(effective_duty) *
                            parameters_.switch_device.on_resistance *
                            switch_current * switch_current +
                        parameters_.switch_device.switching_loss(
                            bus_voltage, switch_current,
                            parameters_.switching.frequency_hz);
                    result.dissipated_power =
                        result.resistor_power + result.switch_loss;
                    result.bus_current =
                        result.dissipated_power / bus_voltage;
                }
                return result;
            }
            case BrakeMode::Regenerative:
                result.regenerative_path = true;
                return result;
        }
        return result;
    }

    void outputs(double, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const BrakingResult result =
            evaluate(inputs[0], inputs[1] >= 0.5);
        outputs.assign(8, 0.0);
        outputs[0] = result.bus_current;
        outputs[1] = result.resistor_power;
        outputs[2] = result.switch_loss;
        outputs[3] = result.dissipated_power;
        outputs[4] = result.duty;
        outputs[5] = result.active ? 1.0 : 0.0;
        outputs[6] = result.overvoltage ? 1.0 : 0.0;
        outputs[7] = result.regenerative_path ? 1.0 : 0.0;
    }

private:
    BrakingParameters parameters_;
};

}  // namespace controlcore::power
