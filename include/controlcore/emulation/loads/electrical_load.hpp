#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/emulation/common/parameters.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace controlcore::emulation {

enum class ElectricalLoadMode {
    Resistive,
    ConstantCurrent,
    ConstantPower
};

struct ElectricalLoadParameters {
    ElectricalLoadMode mode = ElectricalLoadMode::Resistive;
    double resistance = 10.0;          // ohm
    double current_setpoint = 0.0;     // A
    double power_setpoint = 0.0;       // W
    double minimum_voltage = 0.0;      // V, compliance
    double maximum_voltage = 40.0;     // V
    double maximum_current = kInfinite;  // A
    double rating_power = kInfinite;   // W
    double short_resistance = 0.01;    // ohm, fault path
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_positive(resistance, "load resistance");
        require_nonnegative(current_setpoint, "load current setpoint");
        require_nonnegative(power_setpoint, "load power setpoint");
        require_nonnegative(minimum_voltage, "load minimum voltage");
        require_positive(maximum_voltage, "load maximum voltage");
        require_condition(minimum_voltage < maximum_voltage,
                          "load voltage limits are inconsistent");
        require_condition(maximum_current > 0.0,
                          "load maximum current must be positive");
        require_condition(rating_power > 0.0,
                          "load rating power must be positive");
        require_positive(short_resistance, "load short resistance");
        if (mode == ElectricalLoadMode::ConstantCurrent) {
            require_positive(current_setpoint,
                             "constant-current load setpoint");
        }
        if (mode == ElectricalLoadMode::ConstantPower) {
            require_positive(power_setpoint, "constant-power load setpoint");
        }
    }

    // Worst nominal equivalent resistance, used to validate the step of a link
    // feeding this load. The short fault is a separate, faster condition.
    [[nodiscard]] double minimum_resistance() const noexcept {
        double value = resistance;
        if (mode == ElectricalLoadMode::ConstantCurrent) {
            value = std::min(value, maximum_voltage / current_setpoint);
        } else if (mode == ElectricalLoadMode::ConstantPower) {
            // Equivalent resistance V^2/P is smallest at the lowest
            // admitted voltage, not at the maximum.
            value = std::min(value,
                             minimum_voltage * minimum_voltage /
                                 power_setpoint);
        }
        return std::max(value, short_resistance);
    }
};

struct ElectricalLoadResult {
    double current = 0.0;   // A, positive into the load
    double power = 0.0;     // W
    bool valid = true;
    bool overload = false;
    bool overvoltage = false;
    bool open = false;
    bool shorted = false;
    bool fault = false;
};

class ElectricalLoadModel final : public sim::PhysicalModel {
public:
    explicit ElectricalLoadModel(ElectricalLoadParameters parameters)
        : parameters_(std::move(parameters)) {
        parameters_.validate();
    }

    [[nodiscard]] const ElectricalLoadParameters& parameters() const noexcept {
        return parameters_;
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"electrical_load",
                {},
                {{"voltage", "V"}},
                {{"current", "A"},
                 {"power", "W"},
                 {"valid", "1"},
                 {"overload", "1"},
                 {"overvoltage", "1"},
                 {"open", "1"},
                 {"short", "1"},
                 {"fault", "1"}}};
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.assign(1, 0.0);
    }

    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }

    [[nodiscard]] ElectricalLoadResult evaluate(double time_s,
                                                double voltage) const {
        ElectricalLoadResult result;
        const bool open = parameters_.faults.active(
            EmulationFaultType::LoadOpen, time_s);
        double short_scale = 0.0;
        const bool shorted = parameters_.faults.active(
            EmulationFaultType::LoadShort, time_s, &short_scale);
        result.open = open;
        result.shorted = shorted;
        if (open) {
            result.valid = false;
            result.fault = true;
            return result;
        }
        if (shorted) {
            const double resistance =
                short_scale > 0.0 ? short_scale : parameters_.short_resistance;
            result.current = voltage / resistance;
            result.power = voltage * result.current;
            result.valid = false;
            result.fault = true;
            return result;
        }
        if (voltage > parameters_.maximum_voltage) {
            result.overvoltage = true;
        }
        switch (parameters_.mode) {
            case ElectricalLoadMode::Resistive:
                if (voltage > 0.0) {
                    result.current = voltage / parameters_.resistance;
                }
                break;
            case ElectricalLoadMode::ConstantCurrent:
                if (voltage >= parameters_.minimum_voltage) {
                    result.current = parameters_.current_setpoint;
                } else {
                    result.valid = false;
                }
                break;
            case ElectricalLoadMode::ConstantPower:
                if (voltage >= parameters_.minimum_voltage && voltage > 0.0) {
                    result.current =
                        parameters_.power_setpoint / voltage;
                } else {
                    result.valid = false;
                }
                break;
        }
        if (std::abs(result.current) > parameters_.maximum_current) {
            result.current = sign_of(result.current) *
                             parameters_.maximum_current;
            result.overload = true;
            result.valid = false;
        }
        result.power = voltage * result.current;
        if (std::abs(result.power) > parameters_.rating_power) {
            result.overload = true;
            result.valid = false;
        }
        if (result.overvoltage) result.valid = false;
        result.fault = result.overload || result.overvoltage;
        return result;
    }

    void outputs(double time_s, const sim::State&, const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const ElectricalLoadResult result =
            evaluate(time_s, inputs[0]);
        outputs.assign(8, 0.0);
        outputs[0] = result.current;
        outputs[1] = result.power;
        outputs[2] = result.valid ? 1.0 : 0.0;
        outputs[3] = result.overload ? 1.0 : 0.0;
        outputs[4] = result.overvoltage ? 1.0 : 0.0;
        outputs[5] = result.open ? 1.0 : 0.0;
        outputs[6] = result.shorted ? 1.0 : 0.0;
        outputs[7] = result.fault ? 1.0 : 0.0;
    }

private:
    ElectricalLoadParameters parameters_;
};

[[nodiscard]] inline ElectricalLoadParameters reference_resistive_load() {
    ElectricalLoadParameters p;
    p.mode = ElectricalLoadMode::Resistive;
    p.resistance = 10.0;
    p.maximum_voltage = 40.0;
    p.rating_power = 200.0;
    p.metadata = {ParameterSource::ReferenceVirtual,
                  "B9 resistive load reference",
                  "Virtual load; not a hardware specification"};
    return p;
}

}  // namespace controlcore::emulation
