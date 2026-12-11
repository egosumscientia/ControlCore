#pragma once

#include "controlcore/power/braking/braking.hpp"
#include "controlcore/power/converters/dc_dc.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/faults/faults.hpp"
#include "controlcore/power/integration/front_ends.hpp"
#include "controlcore/power/integration/motor_adapter.hpp"
#include "controlcore/power/inverters/inverter.hpp"
#include "controlcore/power/rectifiers/rectifier.hpp"
#include "controlcore/power/sources/sources.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::power {

enum class DriveFrontEnd { DcDirect, DcDc, AcRectifier };

struct ThreePhaseDriveConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    DriveFrontEnd front_end = DriveFrontEnd::DcDirect;
    DcSourceParameters dc_source;
    AcSourceParameters ac_source;
    RectifierParameters rectifier;
    DcDcParameters dc_dc;
    DcLinkParameters link;
    InverterParameters inverter;
    BrakingParameters braking;
    bool has_braking = false;
    FaultSchedule faults;
    double motor_pole_pairs = 1.0;
    double overcurrent_threshold = kInfiniteCurrent;
    double simulation_step_s = 0.0;
    ParameterMetadata metadata;
};

class ThreePhaseDriveModel final : public sim::PhysicalModel {
public:
    explicit ThreePhaseDriveModel(ThreePhaseDriveConfig config)
        : config_(std::move(config)),
          adapter_(MotorAdapter::build(config_.motor)),
          link_model_(config_.link),
          inverter_model_(config_.inverter),
          braking_model_(config_.braking) {
        if (adapter_.kind != MotorKind::Bldc &&
            adapter_.kind != MotorKind::Pmsm &&
            adapter_.kind != MotorKind::Induction &&
            adapter_.kind != MotorKind::Synchronous) {
            throw std::invalid_argument(
                "ThreePhaseDriveModel requires a three-phase B7 motor");
        }
        if (config_.front_end == DriveFrontEnd::DcDirect ||
            config_.front_end == DriveFrontEnd::DcDc) {
            if (!(config_.dc_source.series_resistance > 0.0)) {
                throw std::invalid_argument(
                    "DC front end requires a non-zero source series "
                    "resistance");
            }
            validate_source_link_step(
                config_.simulation_step_s,
                config_.dc_source.series_resistance + config_.link.esr(),
                config_.link.capacitance());
        } else {
            validate_source_link_step(
                config_.simulation_step_s,
                2.0 * config_.rectifier.source_resistance +
                    config_.link.esr(),
                config_.link.capacitance());
        }
        if (config_.front_end == DriveFrontEnd::AcRectifier) {
            if (config_.rectifier.topology !=
                RectifierTopology::ThreePhaseSixPulse) {
                throw std::invalid_argument(
                    "three-phase drive requires a three-phase rectifier");
            }
            rectifier_model_ = std::make_unique<RectifierModel>(
                rectifier_parameters(config_));
            ac_source_model_ =
                std::make_unique<AcSourceModel>(config_.ac_source);
        }
        if (config_.front_end == DriveFrontEnd::DcDc) {
            converter_model_ =
                std::make_unique<DcDcConverterModel>(config_.dc_dc);
        }
        if (config_.front_end == DriveFrontEnd::DcDc) {
            if (config_.dc_dc.mode == DcDcMode::Explicit) {
                if (!(config_.simulation_step_s > 0.0)) {
                    throw std::invalid_argument(
                        "explicit DC-DC switching requires the simulation "
                        "step");
                }
                config_.dc_dc.switching.validate_step(
                    config_.simulation_step_s);
            }
        }
        if (config_.inverter.mode == BridgeMode::Explicit) {
            if (!(config_.simulation_step_s > 0.0)) {
                throw std::invalid_argument(
                    "explicit inverter switching requires the simulation "
                    "step");
            }
            config_.inverter.switching.validate_step(
                config_.simulation_step_s);
        }
        if (config_.has_braking) config_.braking.validate();
        motor_state_count_ = adapter_.state_count;
        motor_offset_ = 1 + (config_.front_end == DriveFrontEnd::DcDc ? 1 : 0);
    }

    [[nodiscard]] sim::ModelSchema schema() const override {
        sim::ModelSchema result;
        result.name = "three_phase_drive";
        result.states.push_back({"bus_voltage", "V"});
        if (config_.front_end == DriveFrontEnd::DcDc) {
            result.states.push_back({"converter_inductor_current", "A"});
        }
        for (const auto& state : adapter_.schema.states) {
            result.states.push_back(state);
        }
        result.inputs = {{"external_load_torque", "N m"},
                         {"modulation_index", "1"},
                         {"electrical_angle", "rad"},
                         {"stage_enable", "1"},
                         {"source_enable", "1"},
                         {"brake_enable", "1"},
                         {"regen_allowed", "1"},
                         {"bleed_enable", "1"},
                         {"field_voltage", "V"},
                         {"synchronous_speed", "rad/s"},
                         {"stator_frequency", "rad/s"},
                         {"rotor_d_voltage", "V"},
                         {"rotor_q_voltage", "V"},
                         {"converter_duty", "1"}};
        result.outputs = {{"bus_voltage", "V"},
                          {"source_current", "A"},
                          {"source_power", "W"},
                          {"source_loss", "W"},
                          {"bus_stored_energy", "J"},
                          {"inverter_bus_current", "A"},
                          {"inverter_conduction_loss", "W"},
                          {"inverter_switching_loss", "W"},
                          {"converter_conduction_loss", "W"},
                          {"converter_switching_loss", "W"},
                          {"brake_power", "W"},
                          {"energy_residual_rate", "W"},
                          {"overvoltage", "1"},
                          {"undervoltage", "1"},
                          {"overcurrent", "1"},
                          {"shoot_through", "1"},
                          {"phase_open_circuit", "1"},
                          {"branch_short", "1"},
                          {"rectifier_current", "A"},
                          {"converter_inductor_current", "A"},
                          {"regenerative_path", "1"}};
        for (const auto& output : adapter_.schema.outputs) {
            result.outputs.push_back({"motor_" + output.name, output.unit});
        }
        // Averaged phase voltages actually applied to the motor terminals. The
        // voltage-model observer needs the fundamental period average, not the
        // instantaneous PWM waveform, which is not resolvable at the control
        // period. They are appended after the motor outputs so no existing
        // index changes.
        result.outputs.push_back({"phase_a_voltage", "V"});
        result.outputs.push_back({"phase_b_voltage", "V"});
        result.outputs.push_back({"phase_c_voltage", "V"});
        return result;
    }

    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.assign(motor_offset_ + motor_state_count_, 0.0);
        state[0] = config_.link.initial_voltage;
        if (config_.front_end == DriveFrontEnd::DcDc) state[1] = 0.0;
        sim::State motor_state(motor_state_count_, 0.0);
        sim::Inputs motor_inputs(adapter_.schema.inputs.size(), 0.0);
        config_.motor->initialize(motor_state, motor_inputs);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            state[motor_offset_ + i] = motor_state[i];
        }
        inputs.assign(14, 0.0);
        inputs[1] = 0.0;
        inputs[3] = 1.0;
        inputs[4] = 1.0;
        inputs[5] = 0.0;
        inputs[6] = 0.0;
        inputs[7] = 1.0;
        inputs[13] = 0.5;
    }

    void derivative(double time_s, const sim::State& state,
                    const sim::Inputs& inputs,
                    sim::State& derivative) const override {
        require_size(state.size(), motor_offset_ + motor_state_count_,
                     "three-phase drive state");
        require_size(inputs.size(), 14, "three-phase drive inputs");
        require_size(derivative.size(), motor_offset_ + motor_state_count_,
                     "three-phase drive derivative");
        const Computation computation = compute(time_s, state, inputs);
        derivative[0] = computation.link.capacitor_current /
                        config_.link.capacitance();
        if (config_.front_end == DriveFrontEnd::DcDc) {
            derivative[1] = computation.converter_derivative;
        }
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            derivative[motor_offset_ + i] = computation.motor_derivative[i];
        }
    }

    void outputs(double time_s, const sim::State& state,
                 const sim::Inputs& inputs,
                 sim::Outputs& outputs) const override {
        const Computation computation = compute(time_s, state, inputs);
        outputs.assign(schema().outputs.size(), 0.0);
        outputs[0] = computation.terminal_voltage;
        outputs[1] = computation.source_current;
        outputs[2] = computation.source_power;
        outputs[3] = computation.source_loss;
        outputs[4] = computation.link.stored_energy;
        outputs[5] = computation.inverter.bus_current;
        outputs[6] = computation.inverter.conduction_loss;
        outputs[7] = computation.inverter.switching_loss;
        outputs[8] = computation.converter_losses.first;
        outputs[9] = computation.converter_losses.second;
        outputs[10] = computation.brake.dissipated_power;
        outputs[11] = computation.energy_residual_rate;
        outputs[12] = computation.link.overvoltage ? 1.0 : 0.0;
        outputs[13] = computation.link.undervoltage ? 1.0 : 0.0;
        outputs[14] = computation.overcurrent ? 1.0 : 0.0;
        outputs[15] = computation.inverter.shoot_through ? 1.0 : 0.0;
        outputs[16] = computation.phase_open_circuit ? 1.0 : 0.0;
        outputs[17] = computation.branch_short ? 1.0 : 0.0;
        outputs[18] = computation.rectifier_current;
        outputs[19] = computation.converter_inductor_current;
        outputs[20] = computation.regenerative_path ? 1.0 : 0.0;
        for (std::size_t i = 0; i < computation.motor_outputs.size(); ++i) {
            outputs[21 + i] = computation.motor_outputs[i];
        }
        const std::size_t phase_voltage_first =
            21 + computation.motor_outputs.size();
        for (std::size_t k = 0; k < 3; ++k) {
            outputs[phase_voltage_first + k] =
                computation.inverter.phase_voltage[k];
        }
    }

private:
    struct Computation {
        double terminal_voltage = 0.0;
        double source_current = 0.0;
        double source_power = 0.0;
        double source_loss = 0.0;
        double rectifier_current = 0.0;
        double converter_inductor_current = 0.0;
        double converter_derivative = 0.0;
        double energy_residual_rate = 0.0;
        bool overcurrent = false;
        bool phase_open_circuit = false;
        bool branch_short = false;
        bool regenerative_path = false;
        DcLinkResult link;
        InverterResult inverter;
        BrakingResult brake;
        std::pair<double, double> converter_losses{0.0, 0.0};
        std::vector<double> motor_derivative;
        std::vector<double> motor_outputs;
    };

    [[nodiscard]] static RectifierParameters rectifier_parameters(
        const ThreePhaseDriveConfig& config) {
        RectifierParameters parameters = config.rectifier;
        if (config.front_end == DriveFrontEnd::AcRectifier) {
            parameters.source_peak_voltage = config.ac_source.peak_voltage;
            parameters.source_frequency_hz = config.ac_source.frequency_hz;
            parameters.source_resistance = config.ac_source.series_resistance;
            parameters.validate();
        }
        return parameters;
    }

    [[nodiscard]] Computation compute(double time_s, const sim::State& state,
                                      const sim::Inputs& inputs) const {
        Computation result;
        const double capacitor_voltage = state[0];
        const bool has_converter =
            config_.front_end == DriveFrontEnd::DcDc;
        const double inductor_current = has_converter ? state[1] : 0.0;
        sim::State motor_state(motor_state_count_, 0.0);
        for (std::size_t i = 0; i < motor_state_count_; ++i) {
            motor_state[i] = state[motor_offset_ + i];
        }
        sim::Inputs motor_inputs(adapter_.schema.inputs.size(), 0.0);
        result.motor_derivative.assign(motor_state_count_, 0.0);
        result.motor_outputs.assign(adapter_.schema.outputs.size(), 0.0);

        const FaultState faults = config_.faults.state_at(time_s);
        const bool source_enabled = inputs[4] >= 0.5;
        const bool stage_enabled = inputs[3] >= 0.5;
        const bool brake_enabled = inputs[5] >= 0.5 && config_.has_braking;
        const bool regen_allowed = inputs[6] >= 0.5;
        const bool bleed_enabled = inputs[7] >= 0.5;
        const double modulation = inputs[1];
        const double angle = inputs[2];
        const double converter_duty = inputs[13];
        const bool converter_enabled = stage_enabled && source_enabled;
        const double open_circuit_voltage =
            faults.power_loss ? 0.0 : config_.dc_source.open_circuit_voltage;

        // Instantaneous phase currents come from the motor state. The motor
        // outputs method is evaluated first with zero terminal voltages; the
        // currents are state functions and do not depend on the applied
        // voltage at the same instant.
        sim::Inputs zero_inputs(adapter_.schema.inputs.size(), 0.0);
        sim::Outputs initial_outputs(adapter_.schema.outputs.size(), 0.0);
        config_.motor->outputs(time_s, motor_state, zero_inputs,
                               initial_outputs);
        std::vector<double> currents =
            adapter_.phase_currents(initial_outputs, motor_state,
                                    config_.motor_pole_pairs);
        if (currents.size() != 3) {
            throw std::logic_error(
                "three-phase drive received a non-three-phase current set");
        }
        for (int k = 0; k < 3; ++k) {
            if (faults.phase_lost(k)) currents[k] = 0.0;
        }

        InverterResult inverter;
        BrakingResult brake;
        double fault_loss = 0.0;
        const auto stage_at = [&](double terminal) {
            brake = config_.has_braking
                        ? braking_model_.evaluate(terminal, brake_enabled)
                        : BrakingResult{};
            LegFaultState legs[3] = {faults.leg(0), faults.leg(1),
                                     faults.leg(2)};
            inverter = inverter_model_.evaluate(
                time_s, terminal, currents.data(), modulation, angle,
                stage_enabled, legs);
            for (int k = 0; k < 3; ++k) {
                if (faults.phase_lost(k)) {
                    inverter.phase_voltage[k] = 0.0;
                    inverter.phase_open_circuit = true;
                }
            }
            fault_loss = 0.0;
            double fault_current = 0.0;
            if (faults.branch_short_phase >= 0 &&
                faults.branch_short_phase < 3 &&
                faults.branch_short_resistance > 0.0) {
                const int phase = faults.branch_short_phase;
                fault_current = terminal / faults.branch_short_resistance;
                fault_loss = terminal * fault_current;
                inverter.phase_voltage[phase] = 0.0;
                inverter.branch_short = true;
            }
            inverter.line_voltage_ab =
                inverter.phase_voltage[0] - inverter.phase_voltage[1];
            inverter.line_voltage_bc =
                inverter.phase_voltage[1] - inverter.phase_voltage[2];
            inverter.line_voltage_ca =
                inverter.phase_voltage[2] - inverter.phase_voltage[0];
            return inverter.bus_current + fault_current + brake.bus_current;
        };

        double source_current = 0.0;
        double source_power = 0.0;
        double source_loss = 0.0;
        double rectifier_current = 0.0;
        double rectifier_loss = 0.0;
        double converter_derivative = 0.0;
        DcLinkResult link;
        if (config_.front_end == DriveFrontEnd::DcDirect) {
            const DcFrontEndSolution front = solve_dc_front_end(
                config_.dc_source, link_model_, capacitor_voltage,
                source_enabled, bleed_enabled, open_circuit_voltage,
                stage_at);
            source_current = front.source_current;
            source_power = front.source_power;
            source_loss = front.source_loss;
            link = front.link;
            result.terminal_voltage = front.terminal_voltage;
        } else if (config_.front_end == DriveFrontEnd::DcDc) {
            double terminal = capacitor_voltage;
            double input_voltage = open_circuit_voltage;
            DcDcResult converter;
            for (int iteration = 0; iteration < 4; ++iteration) {
                converter = converter_model_->evaluate(
                    inductor_current, input_voltage, terminal, converter_duty,
                    converter_enabled);
                source_current = converter.input_current;
                input_voltage = dc_source_terminal_voltage(
                    config_.dc_source, source_current, open_circuit_voltage,
                    source_enabled);
                const double load_current = stage_at(terminal);
                link = link_model_.evaluate(capacitor_voltage,
                                            converter.output_current,
                                            load_current, bleed_enabled);
                terminal = link.terminal_voltage;
            }
            converter = converter_model_->evaluate(
                inductor_current, input_voltage, terminal, converter_duty,
                converter_enabled);
            source_current = converter.input_current;
            input_voltage = dc_source_terminal_voltage(
                config_.dc_source, source_current, open_circuit_voltage,
                source_enabled);
            const double load_current = stage_at(terminal);
            link = link_model_.evaluate(capacitor_voltage,
                                        converter.output_current,
                                        load_current, bleed_enabled);
            result.terminal_voltage = terminal;
            source_power = input_voltage * source_current;
            const double source_limit = config_.dc_source.current_limit;
            const double source_excess =
                std::isfinite(source_limit)
                    ? std::max(0.0,
                               std::abs(source_current) - source_limit)
                    : 0.0;
            source_loss = config_.dc_source.series_resistance *
                              source_current * source_current +
                          config_.dc_source.foldback_resistance *
                              source_excess * std::abs(source_current);
            result.converter_losses = {converter.conduction_loss,
                                       converter.switching_loss};
            converter_derivative = converter_model_->current_derivative(
                inductor_current, input_voltage, terminal, converter_duty,
                converter_enabled);
            result.converter_inductor_current = inductor_current;
        } else {
            const RectifierFrontEndSolution front =
                solve_rectifier_front_end(*rectifier_model_,
                                          *ac_source_model_, link_model_,
                                          time_s, capacitor_voltage,
                                          bleed_enabled, faults.power_loss,
                                          stage_at);
            rectifier_loss = front.rectifier.conduction_loss;
            rectifier_current = front.rectifier.dc_current;
            source_current = front.rectifier.dc_current;
            source_power = front.source_power;
            source_loss = front.source_loss;
            link = front.link;
            result.terminal_voltage = front.terminal_voltage;
        }

        if (adapter_.field_voltage_input != MotorAdapter::kMissing) {
            motor_inputs[adapter_.field_voltage_input] = inputs[8];
        }
        if (adapter_.synchronous_speed_input != MotorAdapter::kMissing) {
            motor_inputs[adapter_.synchronous_speed_input] = inputs[9];
        }
        if (adapter_.stator_frequency_input != MotorAdapter::kMissing) {
            motor_inputs[adapter_.stator_frequency_input] = inputs[10];
        }
        if (adapter_.rotor_d_voltage_input != MotorAdapter::kMissing) {
            motor_inputs[adapter_.rotor_d_voltage_input] = inputs[11];
            motor_inputs[adapter_.rotor_q_voltage_input] = inputs[12];
        }
        motor_inputs[adapter_.load_torque_input] = inputs[0];
        if (adapter_.floating_input != MotorAdapter::kMissing) {
            // This drive applies three terminal voltages; it does not model a
            // six-step open phase, so no phase is declared floating.
            motor_inputs[adapter_.floating_input] = -1.0;
        }
        for (std::size_t k = 0; k < adapter_.voltage_inputs.size() &&
                                k < 3;
             ++k) {
            motor_inputs[adapter_.voltage_inputs[k]] =
                inverter.phase_voltage[k];
        }
        config_.motor->derivative(time_s, motor_state, motor_inputs,
                                  result.motor_derivative);
        config_.motor->outputs(time_s, motor_state, motor_inputs,
                               result.motor_outputs);

        double max_current = 0.0;
        for (double current : currents) {
            max_current = std::max(max_current, std::abs(current));
        }
        result.source_current = source_current;
        result.source_power = source_power;
        result.source_loss = source_loss;
        result.rectifier_current = rectifier_current;
        result.converter_derivative = converter_derivative;
        result.overcurrent =
            std::isfinite(config_.overcurrent_threshold) &&
            max_current > config_.overcurrent_threshold;
        result.phase_open_circuit =
            inverter.phase_open_circuit ||
            (faults.phase_loss_mask != 0u);
        result.branch_short = inverter.branch_short;
        result.regenerative_path = regen_allowed || brake.regenerative_path;
        result.link = link;
        result.inverter = inverter;
        result.brake = brake;

        double electrical_power =
            result.motor_outputs[adapter_.electrical_power_output];
        if (adapter_.kind == MotorKind::Synchronous &&
            adapter_.field_current_output != MotorAdapter::kMissing) {
            // The field supply is external to the DC bus in this composite.
            electrical_power -=
                result.motor_outputs[adapter_.field_current_output] *
                inputs[8];
        }
        const double stored_rate =
            capacitor_voltage * link.capacitor_current;
        result.energy_residual_rate =
            source_power - electrical_power -
            (inverter.conduction_loss + inverter.switching_loss) -
            result.converter_losses.first - result.converter_losses.second -
            rectifier_loss - (link.esr_loss + link.bleed_loss) -
            brake.dissipated_power - fault_loss - stored_rate;
        return result;
    }

    ThreePhaseDriveConfig config_;
    MotorAdapter adapter_;
    DcLinkModel link_model_;
    ThreePhaseInverterModel inverter_model_;
    BrakingModel braking_model_;
    std::unique_ptr<DcDcConverterModel> converter_model_;
    std::unique_ptr<RectifierModel> rectifier_model_;
    std::unique_ptr<AcSourceModel> ac_source_model_;
    std::size_t motor_state_count_ = 0;
    std::size_t motor_offset_ = 1;
};

}  // namespace controlcore::power
