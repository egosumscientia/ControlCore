#pragma once

#include "controlcore/motors/common/transforms.hpp"
#include "controlcore/power/common/parameters.hpp"
#include "controlcore/power/common/schema.hpp"
#include "controlcore/sim/physical_model.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace controlcore::power {

enum class MotorKind {
    Dc,
    Bldc,
    Pmsm,
    Induction,
    Synchronous,
    Stepper,
    Srm
};

// Maps the existing B7 schemas to the electrical ports needed by B8. No motor
// model is modified and no index is guessed: every port is resolved by name.
struct MotorAdapter {
    static constexpr std::size_t kMissing = static_cast<std::size_t>(-1);

    MotorKind kind = MotorKind::Dc;
    sim::ModelSchema schema;
    std::size_t load_torque_input = kMissing;
    std::vector<std::size_t> voltage_inputs;
    std::size_t field_voltage_input = kMissing;
    // Optional open-phase selector used by the BLDC six-step model.
    std::size_t floating_input = kMissing;
    std::size_t field_current_output = kMissing;
    std::size_t synchronous_speed_input = kMissing;
    std::size_t stator_frequency_input = kMissing;
    std::size_t rotor_d_voltage_input = kMissing;
    std::size_t rotor_q_voltage_input = kMissing;
    std::vector<std::size_t> phase_current_outputs;
    std::size_t d_current_output = kMissing;
    std::size_t q_current_output = kMissing;
    std::size_t stator_d_current_output = kMissing;
    std::size_t stator_q_current_output = kMissing;
    std::size_t armature_current_output = kMissing;
    std::size_t armature_current_state = kMissing;
    std::size_t speed_output = kMissing;
    std::size_t torque_output = kMissing;
    std::size_t electrical_power_output = kMissing;
    std::size_t mechanical_power_output = kMissing;
    std::size_t angle_state = kMissing;
    bool angle_is_stator = false;
    std::size_t state_count = 0;

    [[nodiscard]] static MotorAdapter build(
        const std::shared_ptr<sim::PhysicalModel>& motor) {
        if (!motor) throw std::invalid_argument("motor must not be null");
        MotorAdapter adapter;
        adapter.schema = motor->schema();
        adapter.state_count = adapter.schema.states.size();
        adapter.load_torque_input =
            find_input(adapter.schema, "external_load_torque");
        adapter.speed_output = find_output(adapter.schema, "rotor_speed");
        adapter.torque_output =
            find_output(adapter.schema, "electromagnetic_torque");
        adapter.electrical_power_output =
            find_output(adapter.schema, "electrical_power");
        adapter.mechanical_power_output =
            find_output(adapter.schema, "mechanical_power");

        const bool has_dc_voltage = [&] {
            for (const auto& port : adapter.schema.inputs) {
                if (port.name == "armature_voltage") return true;
            }
            return false;
        }();
        const bool has_three_phase = [&] {
            for (const auto& port : adapter.schema.inputs) {
                if (port.name == "phase_a_voltage") return true;
            }
            return false;
        }();
        const bool has_multiphase = [&] {
            for (const auto& port : adapter.schema.inputs) {
                if (port.name == "phase_1_voltage") return true;
            }
            return false;
        }();

        if (has_dc_voltage) {
            adapter.kind = MotorKind::Dc;
            adapter.voltage_inputs.push_back(
                find_input(adapter.schema, "armature_voltage"));
            adapter.armature_current_output =
                find_output(adapter.schema, "armature_current");
            adapter.armature_current_state =
                find_state(adapter.schema, "armature_current");
            for (const auto& port : adapter.schema.inputs) {
                if (port.name == "field_voltage") {
                    adapter.field_voltage_input = find_input(
                        adapter.schema, "field_voltage");
                }
            }
            adapter.field_current_output =
                find_output(adapter.schema, "field_current");
            adapter.phase_current_outputs.push_back(
                adapter.armature_current_output);
            return adapter;
        }

        if (has_three_phase) {
            adapter.voltage_inputs = {
                find_input(adapter.schema, "phase_a_voltage"),
                find_input(adapter.schema, "phase_b_voltage"),
                find_input(adapter.schema, "phase_c_voltage")};
            bool has_phase_current = false;
            for (const auto& port : adapter.schema.outputs) {
                if (port.name == "phase_a_current") has_phase_current = true;
            }
            if (has_phase_current) {
                adapter.kind = MotorKind::Bldc;
                adapter.phase_current_outputs = {
                    find_output(adapter.schema, "phase_a_current"),
                    find_output(adapter.schema, "phase_b_current"),
                    find_output(adapter.schema, "phase_c_current")};
                adapter.floating_input =
                    find_input(adapter.schema, "floating_phase");
                return adapter;
            }
            bool has_d_current = false;
            bool has_stator_d_current = false;
            for (const auto& port : adapter.schema.outputs) {
                if (port.name == "d_current") has_d_current = true;
                if (port.name == "stator_d_current") {
                    has_stator_d_current = true;
                }
            }
            if (has_d_current) {
                adapter.kind = MotorKind::Pmsm;
                adapter.d_current_output =
                    find_output(adapter.schema, "d_current");
                adapter.q_current_output =
                    find_output(adapter.schema, "q_current");
                adapter.angle_state = find_state(adapter.schema, "rotor_angle");
                adapter.angle_is_stator = false;
                return adapter;
            }
            if (has_stator_d_current) {
                adapter.stator_d_current_output =
                    find_output(adapter.schema, "stator_d_current");
                adapter.stator_q_current_output =
                    find_output(adapter.schema, "stator_q_current");
                adapter.angle_state = find_state(adapter.schema, "stator_angle");
                adapter.angle_is_stator = true;
                for (const auto& port : adapter.schema.inputs) {
                    if (port.name == "rotor_d_voltage") {
                        adapter.kind = MotorKind::Induction;
                        adapter.rotor_d_voltage_input =
                            find_input(adapter.schema, "rotor_d_voltage");
                        adapter.rotor_q_voltage_input =
                            find_input(adapter.schema, "rotor_q_voltage");
                        adapter.synchronous_speed_input =
                            find_input(adapter.schema, "synchronous_speed");
                    }
                    if (port.name == "stator_frequency") {
                        adapter.kind = MotorKind::Synchronous;
                        adapter.stator_frequency_input =
                            find_input(adapter.schema, "stator_frequency");
                        adapter.field_voltage_input =
                            find_input(adapter.schema, "field_voltage");
                        adapter.field_current_output =
                            find_output(adapter.schema, "field_current");
                    }
                }
                return adapter;
            }
            throw std::invalid_argument(
                "three-phase motor has no recognised current outputs");
        }

        if (has_multiphase) {
            adapter.kind = adapter.schema.name == "srm_motor"
                               ? MotorKind::Srm
                               : MotorKind::Stepper;
            for (std::size_t k = 1;; ++k) {
                const std::string voltage = "phase_" +
                                            std::to_string(k) + "_voltage";
                const std::string current = "phase_" +
                                            std::to_string(k) + "_current";
                bool found_voltage = false;
                for (const auto& port : adapter.schema.inputs) {
                    if (port.name == voltage) found_voltage = true;
                }
                if (!found_voltage) break;
                adapter.voltage_inputs.push_back(
                    find_input(adapter.schema, voltage));
                adapter.phase_current_outputs.push_back(
                    find_output(adapter.schema, current));
            }
            if (adapter.voltage_inputs.empty()) {
                throw std::invalid_argument(
                    "multiphase motor has no phase voltage inputs");
            }
            return adapter;
        }

        throw std::invalid_argument("motor schema is not supported by B8");
    }

    [[nodiscard]] std::vector<double> phase_currents(
        const sim::Outputs& outputs, const sim::State& motor_state,
        double pole_pairs) const {
        std::vector<double> currents;
        switch (kind) {
            case MotorKind::Dc:
                currents.push_back(outputs[armature_current_output]);
                return currents;
            case MotorKind::Bldc:
            case MotorKind::Stepper:
            case MotorKind::Srm:
                for (std::size_t index : phase_current_outputs) {
                    currents.push_back(outputs[index]);
                }
                return currents;
            case MotorKind::Pmsm: {
                const double angle = pole_pairs * motor_state[angle_state];
                double a = 0.0;
                double b = 0.0;
                double c = 0.0;
                motors::dq_to_abc(outputs[d_current_output],
                                  outputs[q_current_output], angle, a, b, c);
                return {a, b, c};
            }
            case MotorKind::Induction:
            case MotorKind::Synchronous: {
                const double angle = motor_state[angle_state];
                double a = 0.0;
                double b = 0.0;
                double c = 0.0;
                motors::dq_to_abc(outputs[stator_d_current_output],
                                  outputs[stator_q_current_output], angle, a, b,
                                  c);
                return {a, b, c};
            }
        }
        return currents;
    }

    [[nodiscard]] double electrical_angle(const sim::State& motor_state,
                                          double pole_pairs) const {
        if (angle_state == kMissing) return 0.0;
        if (angle_is_stator) return motor_state[angle_state];
        return pole_pairs * motor_state[angle_state];
    }
};

}  // namespace controlcore::power
