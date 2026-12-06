#pragma once

#include "controlcore/emulation/actuators/linear_actuator.hpp"
#include "controlcore/emulation/integration/motor_sensor_suite.hpp"
#include "controlcore/emulation/integration/motor_with_loads.hpp"
#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/emulation/sensors/encoder.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/h_bridges/h_bridge.hpp"
#include "controlcore/power/integration/dc_motor_drive.hpp"
#include "controlcore/power/sources/sources.hpp"
#include "controlcore/scenarios/fault_plan.hpp"
#include "controlcore/scenarios/runner.hpp"

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::scenarios {

[[nodiscard]] inline sim::TimeNs to_ns(double seconds) {
    return static_cast<sim::TimeNs>(std::llround(seconds * 1.0e9));
}

[[nodiscard]] inline motors::DcMotorParameters dc_motor_parameters(
    double ambient_k = 293.15) {
    motors::DcMotorParameters p;
    p.variant = motors::DcVariant::PermanentMagnet;
    p.armature_resistance = 1.2;
    p.armature_inductance = 0.004;
    p.back_emf_constant = 0.055;
    p.torque_constant = 0.055;
    p.mechanical.rotor_inertia = 0.0005;
    p.mechanical.viscous_friction = 5.0e-5;
    p.mechanical.dry_friction = 0.0;
    p.mechanical.constant_load_torque = 0.1;
    p.mechanical.stiction_epsilon = 1.0e-3;
    p.thermal = motors::ThermalParameters::two_node(80.0, 5.0, 2.5, 0.5,
                                                    ambient_k);
    p.reference_temperature = 293.15;
    p.copper_temperature_coefficient = 0.0;
    p.metadata = {motors::ParameterSource::ReferenceVirtual,
                  "B12 scenario DC reference profile",
                  "Virtual bench values; not industrial limits"};
    return p;
}

[[nodiscard]] inline power::DcSourceParameters dc_source_parameters() {
    power::DcSourceParameters p;
    p.open_circuit_voltage = 24.0;
    p.series_resistance = 0.05;
    p.current_limit = 10.0;
    p.foldback_resistance = 0.5;
    return p;
}

[[nodiscard]] inline power::DcLinkParameters dc_link_parameters() {
    power::DcLinkParameters p;
    p.cell_capacitance = 470.0e-6;
    p.cell_esr = 0.01;
    p.series_cells = 1;
    p.parallel_cells = 1;
    p.bleed_resistance = 1000.0;
    p.initial_voltage = 24.0;
    p.overvoltage_threshold = 30.0;
    p.undervoltage_threshold = 10.0;
    return p;
}

[[nodiscard]] inline power::BridgeParameters dc_bridge_parameters() {
    power::BridgeParameters p;
    p.mode = power::BridgeMode::Averaged;
    p.modulation = power::BridgeModulation::Unipolar;
    p.switching.frequency_hz = 20'000.0;
    p.switching.dead_time_s = 0.0;
    p.switch_device = power::reference_ideal_switch();
    p.diode_device = power::reference_ideal_switch();
    p.synchronous = false;
    return p;
}

[[nodiscard]] inline emulation::MechanicalLoadParameters load_parameters() {
    emulation::MechanicalLoadParameters p;
    p.constant_torque = 0.02;
    p.linear_coefficient = 1.0e-4;
    p.quadratic_coefficient = 1.0e-6;
    p.jam_torque = 5.0;
    p.stuck_torque = 0.0;
    p.metadata = {emulation::ParameterSource::ReferenceVirtual,
                  "B12 scenario load reference",
                  "Virtual load; not an industrial limit"};
    return p;
}

[[nodiscard]] inline emulation::AnalogSensorParameters sensor_parameters(
    emulation::SensorQuantity quantity, std::string name, std::string unit,
    double minimum, double maximum) {
    emulation::AnalogSensorParameters p;
    p.quantity = quantity;
    p.name = std::move(name);
    p.unit = std::move(unit);
    p.gain = 1.0;
    p.bandwidth_hz = 1000.0;
    p.minimum = minimum;
    p.maximum = maximum;
    p.noise_amplitude = 0.0;
    p.seed = 0;
    p.metadata = {emulation::ParameterSource::ReferenceVirtual,
                  "B12 scenario sensor reference",
                  "Virtual sensor; no manufacturer data"};
    return p;
}

[[nodiscard]] inline ScenarioSpec nominal_dc_motor() {
    ScenarioSpec spec;
    spec.id = "nominal_dc_motor";
    spec.title = "Arranque nominal de motor DC";
    spec.description =
        "Escala de tensión de armadura y retorno a cero sin fallas.";
    spec.category = ScenarioCategory::Nominal;
    spec.engine = {0, 100'000, 11};
    spec.duration_ns = 50'000'000;
    spec.initial = {
        {{SignalKind::Input, "armature_voltage"}, 0.0},
        {{SignalKind::Input, "external_load_torque"}, 0.0}};
    spec.stimuli = {
        {to_ns(0.005), {SignalKind::Input, "armature_voltage"}, 12.0},
        {to_ns(0.030), {SignalKind::Input, "armature_voltage"}, 0.0}};
    spec.criteria = {
        {"speed_rises", {SignalKind::Output, "rotor_speed"},
         Comparison::AtLeast, 5.0, 0.0, to_ns(0.025)},
        {"current_positive", {SignalKind::Output, "armature_current"},
         Comparison::AtLeast, 0.1, 0.0, to_ns(0.025)},
        {"thermal_unchanged", {SignalKind::Output, "winding_temperature"},
         Comparison::Near, 293.15, 0.5, to_ns(0.045)}};
    spec.evidence_times = {0, to_ns(0.025), to_ns(0.045)};
    spec.requirements = {"RF-005", "RF-007", "RF-011"};
    spec.hazards = {};
    spec.model_factory = [](const ScenarioSpec&) {
        return std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec electrical_switch_short_transient() {
    ScenarioSpec spec;
    spec.id = "electrical_switch_short_transient";
    spec.title = "Cortocircuito transitorio de rama";
    spec.description =
        "Dos interruptores de la misma rama en cortocircuito durante 10 ms; "
        "el puente debe señalizar shoot-through y recuperarse.";
    spec.category = ScenarioCategory::Electrical;
    spec.engine = {0, 2'000, 21};
    spec.duration_ns = 20'000'000;
    spec.faults = {
        power::FaultSpec{power::FaultType::ShortedSwitch, 0, 0.005, 0.010, 0.0},
        power::FaultSpec{power::FaultType::ShortedSwitch, 1, 0.005, 0.010, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "duty"}, 0.8},
        {{SignalKind::Input, "stage_enable"}, 1.0},
        {{SignalKind::Input, "source_enable"}, 1.0},
        {{SignalKind::Input, "bleed_enable"}, 1.0}};
    spec.criteria = {
        {"shoot_through_detected", {SignalKind::Output, "shoot_through"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.006)},
        {"shoot_through_cleared", {SignalKind::Output, "shoot_through"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.019)}};
    spec.evidence_times = {to_ns(0.006), to_ns(0.019)};
    spec.requirements = {"RF-015", "RF-019"};
    spec.hazards = {"HZ-009"};
    spec.model_factory = [](const ScenarioSpec& source) {
        power::DcDriveConfig config;
        config.motor =
            std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
        config.source = dc_source_parameters();
        config.link = dc_link_parameters();
        config.bridge = dc_bridge_parameters();
        config.faults = power_schedule(source.faults);
        config.overcurrent_threshold = 10.0;
        config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
        return std::make_shared<power::DcMotorDriveModel>(config);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec electrical_power_loss_persistent() {
    ScenarioSpec spec;
    spec.id = "electrical_power_loss_persistent";
    spec.title = "Pérdida de alimentación persistente";
    spec.description =
        "Pérdida de la fuente a 5 ms; la corriente de fuente debe anularse.";
    spec.category = ScenarioCategory::Electrical;
    spec.engine = {0, 2'000, 22};
    spec.duration_ns = 15'000'000;
    spec.faults = {
        power::FaultSpec{power::FaultType::PowerLoss, 0, 0.005, 0.0, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "duty"}, 0.8},
        {{SignalKind::Input, "stage_enable"}, 1.0},
        {{SignalKind::Input, "source_enable"}, 1.0},
        {{SignalKind::Input, "bleed_enable"}, 1.0}};
    spec.criteria = {
        {"bus_collapsed", {SignalKind::Output, "bus_voltage"},
         Comparison::AtMost, 10.0, 0.0, to_ns(0.010)},
        {"undervoltage", {SignalKind::Output, "undervoltage"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.010)}};
    spec.evidence_times = {to_ns(0.004), to_ns(0.010)};
    spec.requirements = {"RF-021", "RF-015"};
    spec.hazards = {"HZ-011", "HZ-018"};
    spec.model_factory = [](const ScenarioSpec& source) {
        power::DcDriveConfig config;
        config.motor =
            std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
        config.source = dc_source_parameters();
        config.link = dc_link_parameters();
        config.bridge = dc_bridge_parameters();
        config.faults = power_schedule(source.faults);
        config.overcurrent_threshold = 10.0;
        config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
        return std::make_shared<power::DcMotorDriveModel>(config);
    };
    return spec;
}

namespace detail {

[[nodiscard]] inline ScenarioSpec motor_load_scenario(
    std::string id, std::string title, std::string description,
    std::vector<FaultEvent> faults, std::vector<Criterion> criteria,
    std::vector<sim::TimeNs> evidence_times, bool brake) {
    ScenarioSpec spec;
    spec.id = std::move(id);
    spec.title = std::move(title);
    spec.description = std::move(description);
    spec.category = ScenarioCategory::Mechanical;
    spec.engine = {0, 100'000, 31};
    spec.duration_ns = 60'000'000;
    spec.faults = std::move(faults);
    spec.initial = {
        {{SignalKind::Input, "armature_voltage"}, 12.0},
        {{SignalKind::Input, "load_enable"}, 1.0},
        {{SignalKind::Input, "brake_command"}, 1.0}};
    spec.criteria = std::move(criteria);
    spec.evidence_times = std::move(evidence_times);
    spec.requirements = {"RF-017"};
    spec.hazards = {"HZ-007", "HZ-008"};
    spec.model_factory = [brake](const ScenarioSpec& source) {
        emulation::MotorWithLoadsConfig config;
        config.motor =
            std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
        config.has_load = true;
        config.load = load_parameters();
        config.has_brake = brake;
        config.brake = emulation::reference_holding_brake();
        config.brake.nominal_torque = 1.0;
        const emulation::FaultSchedule schedule =
            emulation_schedule(source.faults);
        config.brake.faults = schedule;
        config.load.faults = schedule;
        config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
        return std::make_shared<emulation::MotorWithLoadsModel>(config);
    };
    return spec;
}

}  // namespace detail

[[nodiscard]] inline ScenarioSpec mechanical_load_jam_transient() {
    return detail::motor_load_scenario(
        "mechanical_load_jam_transient", "Atasco mecánico transitorio",
        "Atasco de carga entre 20 y 40 ms; debe señalizarse y desaparecer.",
        {emulation::FaultWindow{emulation::EmulationFaultType::LoadJam,
                                0.020, 0.020, 0.0}},
        {{"jam_detected", {SignalKind::Output, "load_jammed"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
         {"jam_cleared", {SignalKind::Output, "load_jammed"},
          Comparison::AtMost, 0.0, 0.0, to_ns(0.050)}},
        {to_ns(0.010), to_ns(0.030), to_ns(0.050)}, false);
}

[[nodiscard]] inline ScenarioSpec mechanical_load_loss_persistent() {
    return detail::motor_load_scenario(
        "mechanical_load_loss_persistent", "Pérdida de carga persistente",
        "Pérdida de carga desde 20 ms; el par de carga debe anularse.",
        {emulation::FaultWindow{emulation::EmulationFaultType::LoadLossOfLoad,
                                0.020, 0.0, 0.0}},
        {{"load_lost", {SignalKind::Output, "load_lost"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
         {"load_torque_zero", {SignalKind::Output, "load_torque"},
          Comparison::Near, 0.0, 1.0e-12, to_ns(0.030)}},
        {to_ns(0.010), to_ns(0.030)}, false);
}

[[nodiscard]] inline ScenarioSpec mechanical_brake_stuck() {
    return detail::motor_load_scenario(
        "mechanical_brake_stuck", "Freno bloqueado aplicado",
        "Freno atascado aplicado desde 10 ms; la orden de liberación no "
        "debe liberarlo.",
        {emulation::FaultWindow{
            emulation::EmulationFaultType::BrakeStuckEngaged, 0.010, 0.0, 0.0}},
        {{"brake_stuck", {SignalKind::Output, "brake_stuck"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
         {"brake_engaged", {SignalKind::Output, "brake_engaged"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
         {"brake_not_released", {SignalKind::Output, "brake_released"},
          Comparison::AtMost, 0.0, 0.0, to_ns(0.030)}},
        {to_ns(0.005), to_ns(0.030)}, true);
}

[[nodiscard]] inline ScenarioSpec mechanical_actuator_stuck() {
    ScenarioSpec spec;
    spec.id = "mechanical_actuator_stuck";
    spec.title = "Actuador lineal bloqueado";
    spec.description =
        "Actuador en movimiento bloqueado desde 20 ms; la posición se "
        "congela y la falla se señaliza.";
    spec.category = ScenarioCategory::Mechanical;
    spec.engine = {0, 1'000'000, 32};
    spec.duration_ns = 100'000'000;
    spec.faults = {emulation::FaultWindow{
        emulation::EmulationFaultType::ActuatorStuck, 0.020, 0.0, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "command"}, 1.0},
        {{SignalKind::Input, "supply_voltage"}, 24.0}};
    spec.criteria = {
        {"position_advanced", {SignalKind::Output, "position"},
         Comparison::AtLeast, 0.001, 0.0, to_ns(0.010)},
        {"stuck_detected", {SignalKind::Output, "stuck"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.060)},
        {"velocity_zero", {SignalKind::Output, "velocity"},
         Comparison::Near, 0.0, 1.0e-12, to_ns(0.060)}};
    spec.evidence_times = {to_ns(0.010), to_ns(0.060)};
    spec.requirements = {"RF-017"};
    spec.hazards = {"HZ-007"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::LinearActuatorParameters p =
            emulation::reference_linear_actuator();
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::LinearActuatorModel>(p);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec thermal_overload_high_ambient() {
    ScenarioSpec spec;
    spec.id = "thermal_overload_high_ambient";
    spec.title = "Sobrecarga térmica con ambiente elevado";
    spec.description =
        "Motor bloqueado a 12 V con ambiente de 60 °C durante 2 s; la "
        "temperatura de devanado debe aumentar.";
    spec.category = ScenarioCategory::Thermal;
    spec.engine = {0, 100'000, 41};
    spec.duration_ns = 2'000'000'000;
    spec.initial = {
        {{SignalKind::Input, "armature_voltage"}, 12.0},
        {{SignalKind::Input, "external_load_torque"}, 5.0}};
    spec.criteria = {
        {"winding_heated", {SignalKind::Output, "winding_temperature"},
         Comparison::AtLeast, 334.15, 0.0, 2'000'000'000}};
    spec.evidence_times = {0, 2'000'000'000};
    spec.requirements = {"RF-016"};
    spec.hazards = {"HZ-012"};
    spec.model_factory = [](const ScenarioSpec&) {
        return std::make_shared<motors::DcMotorModel>(
            dc_motor_parameters(333.15));
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec thermal_cooling_degraded() {
    ScenarioSpec spec;
    spec.id = "thermal_cooling_degraded";
    spec.title = "Degradación térmica parametrizada";
    spec.description =
        "Conductancia ambiente del bastidor reducida y ambiente de 60 °C; "
        "condición térmica parametrizada, no un nuevo modelo de falla B7.";
    spec.category = ScenarioCategory::Thermal;
    spec.engine = {0, 100'000, 42};
    spec.duration_ns = 4'000'000'000;
    spec.initial = {
        {{SignalKind::Input, "armature_voltage"}, 24.0}};
    spec.criteria = {
        {"winding_heated", {SignalKind::Output, "winding_temperature"},
         Comparison::AtLeast, 333.9, 0.0, 4'000'000'000}};
    spec.evidence_times = {0, 4'000'000'000};
    spec.requirements = {"RF-016"};
    spec.hazards = {"HZ-012"};
    spec.model_factory = [](const ScenarioSpec&) {
        motors::DcMotorParameters p = dc_motor_parameters(333.15);
        p.thermal.ambient_conductance[1] = 0.01;
        return std::make_shared<motors::DcMotorModel>(p);
    };
    return spec;
}

namespace detail {

[[nodiscard]] inline emulation::MotorSensorSuiteConfig sensor_suite_config(
    const ScenarioSpec& source) {
    emulation::MotorSensorSuiteConfig config;
    config.motor =
        std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
    config.has_encoder = true;
    config.encoder = emulation::reference_encoder();
    const emulation::FaultSchedule schedule =
        emulation_schedule(source.faults);
    config.encoder.faults = schedule;
    config.current_sensor = sensor_parameters(
        emulation::SensorQuantity::Current, "current", "A", -20.0, 20.0);
    config.current_sensor.faults = schedule;
    config.voltage_sensor = sensor_parameters(
        emulation::SensorQuantity::Voltage, "voltage", "V", -30.0, 30.0);
    config.voltage_sensor.faults = schedule;
    config.temperature_sensor = sensor_parameters(
        emulation::SensorQuantity::Temperature, "temperature", "degC",
        -40.0, 150.0);
    config.temperature_sensor.faults = schedule;
    config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
    return config;
}

[[nodiscard]] inline ScenarioSpec sensor_scenario(
    std::string id, std::string title, std::string description,
    std::vector<FaultEvent> faults, std::vector<Criterion> criteria) {
    ScenarioSpec spec;
    spec.id = std::move(id);
    spec.title = std::move(title);
    spec.description = std::move(description);
    spec.category = ScenarioCategory::Sensory;
    spec.engine = {0, 10'000, 51};
    spec.duration_ns = 50'000'000;
    spec.faults = std::move(faults);
    spec.initial = {
        {{SignalKind::Input, "armature_voltage"}, 12.0}};
    spec.criteria = std::move(criteria);
    spec.evidence_times = {to_ns(0.010), to_ns(0.040)};
    spec.requirements = {"RF-011", "RF-012", "RF-013"};
    spec.hazards = {"HZ-013", "HZ-004"};
    spec.model_factory = [](const ScenarioSpec& source) {
        return std::make_shared<emulation::MotorSensorSuiteModel>(
            sensor_suite_config(source));
    };
    return spec;
}

}  // namespace detail

[[nodiscard]] inline ScenarioSpec sensory_encoder_disconnect() {
    return detail::sensor_scenario(
        "sensory_encoder_disconnect", "Desconexión de encoder",
        "Encoder desconectado desde 20 ms; la realimentación debe "
        "declararse inválida.",
        {emulation::FaultWindow{
            emulation::EmulationFaultType::EncoderDisconnected, 0.020, 0.0,
            0.0}},
        {{"encoder_invalid", {SignalKind::Output, "encoder_valid"},
          Comparison::AtMost, 0.0, 0.0, to_ns(0.040)},
         {"encoder_fault", {SignalKind::Output, "encoder_fault"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.040)}});
}

[[nodiscard]] inline ScenarioSpec sensory_sensor_stuck_and_out_of_range() {
    return detail::sensor_scenario(
        "sensory_sensor_stuck_and_out_of_range",
        "Sensor atascado y fuera de rango",
        "Corriente atascada y tensión fuera de rango desde 20 ms; ambas "
        "condiciones deben señalizarse.",
        {emulation::FaultWindow{emulation::EmulationFaultType::SensorStuck,
                                0.020, 0.0, 0.0},
         emulation::FaultWindow{
             emulation::EmulationFaultType::SensorOutOfRange, 0.020, 0.0,
             0.0}},
        {{"current_stuck", {SignalKind::Output, "current_stuck"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.040)},
         {"voltage_out_of_range",
          {SignalKind::Output, "voltage_out_of_range"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.040)},
         {"current_invalid", {SignalKind::Output, "current_valid"},
          Comparison::AtMost, 0.0, 0.0, to_ns(0.040)}});
}

[[nodiscard]] inline ScenarioSpec sensory_sensor_disconnected() {
    return detail::sensor_scenario(
        "sensory_sensor_disconnected", "Desconexión de sensor",
        "Sensor de corriente desconectado desde 20 ms; la medida debe "
        "declararse inválida.",
        {emulation::FaultWindow{
            emulation::EmulationFaultType::SensorDisconnected, 0.020, 0.0,
            0.0}},
        {{"current_invalid", {SignalKind::Output, "current_valid"},
          Comparison::AtMost, 0.0, 0.0, to_ns(0.040)},
         {"current_fault", {SignalKind::Output, "current_fault"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.040)}});
}

}  // namespace controlcore::scenarios
