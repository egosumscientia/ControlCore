#pragma once

#include "controlcore/emulation/actuators/holding_brake.hpp"
#include "controlcore/emulation/actuators/linear_actuator.hpp"
#include "controlcore/emulation/loads/electrical_load.hpp"
#include "controlcore/emulation/loads/mechanical_load.hpp"
#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/emulation/sensors/encoder.hpp"
#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/power/integration/dc_motor_drive.hpp"
#include "controlcore/power/integration/three_phase_drive.hpp"
#include "controlcore/power/inverters/inverter.hpp"
#include "controlcore/scenarios/fault_plan.hpp"
#include "controlcore/scenarios/library.hpp"
#include "controlcore/scenarios/runner.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::scenarios {

[[nodiscard]] inline motors::BldcParameters bldc_parameters() {
    motors::BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical.rotor_inertia = 0.0002;
    p.mechanical.viscous_friction = 1.0e-5;
    p.mechanical.dry_friction = 0.0;
    p.mechanical.constant_load_torque = 0.0;
    p.mechanical.stiction_epsilon = 1.0e-3;
    p.thermal = motors::ThermalParameters::two_node(80.0, 5.0, 2.5, 0.5);
    return p;
}

[[nodiscard]] inline power::InverterParameters scenario_inverter() {
    power::InverterParameters p;
    p.mode = power::BridgeMode::Averaged;
    p.modulation = power::PwmModulation::Sinusoidal;
    p.switching.frequency_hz = 20'000.0;
    p.switching.dead_time_s = 0.0;
    p.switch_device = power::reference_ideal_switch();
    p.diode_device = power::reference_ideal_switch();
    return p;
}

[[nodiscard]] inline ScenarioSpec electrical_open_switch_diode() {
    ScenarioSpec spec;
    spec.id = "electrical_open_switch_diode";
    spec.title = "Interruptor y diodo abiertos";
    spec.description =
        "Apertura de interruptor y de diodo de rueda libre en el puente "
        "explícito, con recuperación tras cada ventana.";
    spec.category = ScenarioCategory::Electrical;
    spec.engine = {0, 2'000, 23};
    spec.duration_ns = 40'000'000;
    spec.faults = {
        power::FaultSpec{power::FaultType::OpenSwitch, 0, 0.004, 0.006, 0.0},
        power::FaultSpec{power::FaultType::OpenDiode, 1, 0.020, 0.006, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "duty"}, 0.8},
        {{SignalKind::Input, "stage_enable"}, 1.0},
        {{SignalKind::Input, "source_enable"}, 1.0},
        {{SignalKind::Input, "bleed_enable"}, 1.0}};
    spec.stimuli = {
        {to_ns(0.018), {SignalKind::Input, "stage_enable"}, 0.0}};
    spec.criteria = {
        {"open_switch_voltage", {SignalKind::Output, "bridge_output_voltage"},
         Comparison::AtMost, 5.0, 0.0, to_ns(0.006)},
        {"open_switch_recovery",
         {SignalKind::Output, "bridge_output_voltage"}, Comparison::AtLeast,
         20.0, 0.0, to_ns(0.012)},
        {"open_diode_freewheel", {SignalKind::Output, "freewheeling"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.022)},
        // With stage disabled and positive load current (A -> B), the normal
        // freewheel path is A low diode / B high diode, so Vout = -Vbus.
        // Opening the A low diode removes that path and leaves A floating at
        // Vbus/2 while B remains at +Vbus: Vout = -Vbus/2, i.e. the freewheel
        // voltage is raised from -24 V to -12 V (KVL, ideal devices).
        {"open_diode_voltage", {SignalKind::Output, "bridge_output_voltage"},
         Comparison::Near, -12.0, 0.5, to_ns(0.022)},
        // After the diode fault clears, the normal freewheel path returns:
        // A low diode / B high diode, Vout = -Vbus with the still-positive
        // load current.
        {"open_diode_recovery", {SignalKind::Output, "bridge_output_voltage"},
         Comparison::Near, -24.0, 0.5, to_ns(0.030)}};
    spec.evidence_times = {to_ns(0.006), to_ns(0.012), to_ns(0.022),
                           to_ns(0.030)};
    spec.requirements = {"RF-015", "RF-019"};
    spec.hazards = {"HZ-009"};
    spec.model_factory = [](const ScenarioSpec& source) {
        power::DcDriveConfig config;
        config.motor =
            std::make_shared<motors::DcMotorModel>(dc_motor_parameters());
        config.source = dc_source_parameters();
        config.link = dc_link_parameters();
        config.bridge = dc_bridge_parameters();
        config.bridge.mode = power::BridgeMode::Explicit;
        config.faults = power_schedule(source.faults);
        config.overcurrent_threshold = 20.0;
        config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
        return std::make_shared<power::DcMotorDriveModel>(config);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec electrical_phase_loss_branch_short() {
    ScenarioSpec spec;
    spec.id = "electrical_phase_loss_branch_short";
    spec.title = "Pérdida de fase y cortocircuito de rama";
    spec.description =
        "Pérdida de fase y cortocircuito de rama en un accionamiento "
        "trifásico, con recuperación tras cada ventana.";
    spec.category = ScenarioCategory::Electrical;
    spec.engine = {0, 2'000, 24};
    spec.duration_ns = 40'000'000;
    spec.faults = {
        power::FaultSpec{power::FaultType::PhaseLoss, 0, 0.005, 0.007, 0.0},
        power::FaultSpec{power::FaultType::BranchShort, 0, 0.020, 0.006,
                         0.01}};
    spec.initial = {
        {{SignalKind::Input, "external_load_torque"}, 0.0},
        {{SignalKind::Input, "modulation_index"}, 0.3},
        {{SignalKind::Input, "electrical_angle"}, 0.0},
        {{SignalKind::Input, "stage_enable"}, 1.0},
        {{SignalKind::Input, "source_enable"}, 1.0},
        {{SignalKind::Input, "bleed_enable"}, 1.0}};
    spec.criteria = {
        {"phase_loss_flag", {SignalKind::Output, "phase_open_circuit"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.006)},
        {"phase_loss_current", {SignalKind::Output, "source_current"},
         Comparison::AtMost, 0.5, 0.0, to_ns(0.006)},
        {"phase_loss_recovery", {SignalKind::Output, "phase_open_circuit"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.015)},
        {"branch_short_flag", {SignalKind::Output, "branch_short"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.021)},
        {"branch_short_current", {SignalKind::Output, "source_current"},
         Comparison::AtLeast, 20.0, 0.0, to_ns(0.021)},
        {"branch_short_bus", {SignalKind::Output, "bus_voltage"},
         Comparison::AtMost, 5.0, 0.0, to_ns(0.021)},
        {"branch_short_recovery", {SignalKind::Output, "branch_short"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.030)},
        {"branch_short_bus_recovery", {SignalKind::Output, "bus_voltage"},
         Comparison::AtLeast, 10.0, 0.0, to_ns(0.030)}};
    spec.evidence_times = {to_ns(0.006), to_ns(0.015), to_ns(0.021),
                           to_ns(0.030)};
    spec.requirements = {"RF-015", "RF-019"};
    spec.hazards = {"HZ-009"};
    spec.model_factory = [](const ScenarioSpec& source) {
        power::ThreePhaseDriveConfig config;
        const motors::BldcParameters motor_parameters = bldc_parameters();
        config.motor =
            std::make_shared<motors::BldcMotorModel>(motor_parameters);
        config.front_end = power::DriveFrontEnd::DcDirect;
        config.dc_source = dc_source_parameters();
        config.link = dc_link_parameters();
        config.inverter = scenario_inverter();
        config.motor_pole_pairs = motor_parameters.pole_pairs;
        config.overcurrent_threshold = 20.0;
        config.simulation_step_s = sim::to_seconds(source.engine.step_ns);
        config.faults = power_schedule(source.faults);
        return std::make_shared<power::ThreePhaseDriveModel>(config);
    };
    return spec;
}

[[nodiscard]] inline emulation::AnalogSensorParameters
analog_fault_parameters() {
    emulation::AnalogSensorParameters p;
    p.quantity = emulation::SensorQuantity::Current;
    p.name = "current";
    p.unit = "A";
    p.gain = 1.0;
    p.offset = 0.0;
    p.bandwidth_hz = 0.0;
    p.minimum = -20.0;
    p.maximum = 20.0;
    p.noise_amplitude = 0.0;
    p.noise_frequency_hz = 50.0;
    p.seed = 1;
    return p;
}

[[nodiscard]] inline ScenarioSpec sensory_analog_faults() {
    ScenarioSpec spec;
    spec.id = "sensory_analog_faults";
    spec.title = "Ganancia, desplazamiento y ruido de sensor";
    spec.description =
        "Error de ganancia, error de desplazamiento y ruido determinista "
        "sobre un sensor analógico, con valores medidos alterados.";
    spec.category = ScenarioCategory::Sensory;
    spec.engine = {0, 100'000, 52};
    spec.duration_ns = 80'000'000;
    spec.faults = {
        emulation::FaultWindow{emulation::EmulationFaultType::SensorGainError,
                               0.010, 0.010, 0.5},
        emulation::FaultWindow{
            emulation::EmulationFaultType::SensorOffsetError, 0.030, 0.010,
            1.0},
        emulation::FaultWindow{emulation::EmulationFaultType::SensorNoise,
                               0.050, 0.010, 0.5}};
    spec.initial = {
        {{SignalKind::Input, "true_value"}, 2.0}};
    spec.criteria = {
        {"gain_error_value", {SignalKind::Output, "measured_value"},
         Comparison::Near, 3.0, 1.0e-12, to_ns(0.015)},
        {"gain_error_invalid", {SignalKind::Output, "valid"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.015)},
        {"offset_error_value", {SignalKind::Output, "measured_value"},
         Comparison::Near, 3.0, 1.0e-12, to_ns(0.035)},
        {"offset_error_invalid", {SignalKind::Output, "valid"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.035)},
        {"noise_value", {SignalKind::Output, "measured_value"},
         Comparison::AtMost, 1.95, 0.0, to_ns(0.0525)},
        {"noise_fault", {SignalKind::Output, "fault"}, Comparison::AtLeast,
         0.5, 0.0, to_ns(0.0525)},
        {"noise_recovery", {SignalKind::Output, "measured_value"},
         Comparison::Near, 2.0, 1.0e-12, to_ns(0.065)}};
    spec.evidence_times = {to_ns(0.015), to_ns(0.035), to_ns(0.0525),
                           to_ns(0.065)};
    spec.requirements = {"RF-013"};
    spec.hazards = {"HZ-013"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::AnalogSensorParameters p = analog_fault_parameters();
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::AnalogSensorModel>(p);
    };
    return spec;
}

[[nodiscard]] inline emulation::EncoderParameters encoder_fault_parameters() {
    emulation::EncoderParameters p = emulation::reference_encoder();
    p.initial_count = 0;
    p.maximum_speed_rad_s = 400.0;
    return p;
}

[[nodiscard]] inline ScenarioSpec sensory_encoder_signal_faults() {
    ScenarioSpec spec;
    spec.id = "sensory_encoder_signal_faults";
    spec.title = "Fallas de señal de encoder";
    spec.description =
        "Índice ausente, eje bloqueado y pérdida de canales A/B con "
        "recuperación de la validez.";
    spec.category = ScenarioCategory::Sensory;
    spec.engine = {0, 100'000, 53};
    spec.duration_ns = 100'000'000;
    spec.faults = {
        emulation::FaultWindow{
            emulation::EmulationFaultType::EncoderIndexMissing, 0.010, 0.010,
            0.0},
        emulation::FaultWindow{emulation::EmulationFaultType::EncoderStuck,
                               0.030, 0.010, 0.0},
        emulation::FaultWindow{emulation::EmulationFaultType::EncoderLossOfA,
                               0.050, 0.010, 0.0},
        emulation::FaultWindow{emulation::EmulationFaultType::EncoderLossOfB,
                               0.070, 0.010, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "shaft_speed"}, 0.0}};
    spec.stimuli = {
        {to_ns(0.030), {SignalKind::Input, "shaft_speed"}, 10.0}};
    spec.criteria = {
        {"index_missing", {SignalKind::Output, "index_pulse"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.015)},
        {"index_missing_fault", {SignalKind::Output, "fault"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.015)},
        {"index_recovery", {SignalKind::Output, "index_pulse"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.024)},
        {"stuck_position", {SignalKind::Output, "position_rad"},
         Comparison::Near, 0.0, 1.0e-9, to_ns(0.035)},
        {"stuck_flag", {SignalKind::Output, "stuck"}, Comparison::AtLeast,
         0.5, 0.0, to_ns(0.035)},
        {"loss_a_channel", {SignalKind::Output, "channel_a"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.055)},
        {"loss_a_position", {SignalKind::Output, "position_rad"},
         Comparison::AtLeast, 0.01, 0.0, to_ns(0.055)},
        {"loss_b_channel", {SignalKind::Output, "channel_b"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.075)},
        {"loss_b_position", {SignalKind::Output, "position_rad"},
         Comparison::AtLeast, 0.10, 0.0, to_ns(0.075)},
        {"encoder_recovery", {SignalKind::Output, "valid"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.090)}};
    spec.evidence_times = {to_ns(0.015), to_ns(0.024), to_ns(0.035),
                           to_ns(0.055), to_ns(0.075), to_ns(0.090)};
    spec.requirements = {"RF-011", "RF-012", "RF-013"};
    spec.hazards = {"HZ-013", "HZ-004"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::EncoderParameters p = encoder_fault_parameters();
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::IncrementalEncoderModel>(p);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec sensory_brake_faults() {
    ScenarioSpec spec;
    spec.id = "sensory_brake_faults";
    spec.title = "Fallas de freno";
    spec.description =
        "Freno atascado liberado, bobina abierta y bobina en cortocircuito, "
        "con par aplicado observable.";
    spec.category = ScenarioCategory::Mechanical;
    spec.engine = {0, 100'000, 54};
    spec.duration_ns = 750'000'000;
    spec.faults = {
        emulation::FaultWindow{
            emulation::EmulationFaultType::BrakeStuckReleased, 0.050, 0.080,
            0.0},
        emulation::FaultWindow{
            emulation::EmulationFaultType::BrakeCoilOpen, 0.300, 0.080,
            0.0},
        emulation::FaultWindow{
            emulation::EmulationFaultType::BrakeCoilShort, 0.550, 0.080,
            0.0}};
    spec.initial = {
        {{SignalKind::Input, "command"}, 0.0},
        {{SignalKind::Input, "supply_voltage"}, 24.0}};
    spec.stimuli = {
        {to_ns(0.250), {SignalKind::Input, "command"}, 1.0}};
    spec.criteria = {
        {"stuck_released_torque", {SignalKind::Output, "torque_magnitude"},
         Comparison::AtMost, 0.05, 0.0, to_ns(0.120)},
        {"stuck_released_flag", {SignalKind::Output, "stuck"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.120)},
        {"coil_open_engaged", {SignalKind::Output, "engaged"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.350)},
        {"coil_open_fault", {SignalKind::Output, "fault"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.350)},
        {"coil_open_not_released", {SignalKind::Output, "released"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.350)},
        {"coil_short_engaged", {SignalKind::Output, "engaged"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.600)},
        {"coil_short_fault", {SignalKind::Output, "fault"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.600)}};
    spec.evidence_times = {to_ns(0.120), to_ns(0.350), to_ns(0.600)};
    spec.requirements = {"RF-017"};
    spec.hazards = {"HZ-007"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::HoldingBrakeParameters p =
            emulation::reference_holding_brake();
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::HoldingBrakeModel>(p);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec sensory_load_stuck() {
    ScenarioSpec spec;
    spec.id = "sensory_load_stuck";
    spec.title = "Carga mecánica atascada";
    spec.description =
        "Par de carga atascado con eje en movimiento y recuperación.";
    spec.category = ScenarioCategory::Mechanical;
    spec.engine = {0, 1'000'000, 55};
    spec.duration_ns = 60'000'000;
    spec.faults = {emulation::FaultWindow{
        emulation::EmulationFaultType::LoadStuck, 0.020, 0.020, 0.0}};
    spec.initial = {
        {{SignalKind::Input, "shaft_speed"}, 10.0},
        {{SignalKind::Input, "shaft_position"}, 0.0}};
    spec.criteria = {
        {"load_stuck_torque", {SignalKind::Output, "load_torque"},
         Comparison::Near, 2.0, 1.0e-12, to_ns(0.030)},
        {"load_stuck_flag", {SignalKind::Output, "stuck"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
        {"load_stuck_recovery", {SignalKind::Output, "stuck"},
         Comparison::AtMost, 0.0, 0.0, to_ns(0.050)}};
    spec.evidence_times = {to_ns(0.030), to_ns(0.050)};
    spec.requirements = {"RF-017"};
    spec.hazards = {"HZ-007"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::MechanicalLoadParameters p;
        p.constant_torque = 0.0;
        p.stuck_torque = 2.0;
        p.jam_torque = 5.0;
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::MechanicalLoadModel>(p);
    };
    return spec;
}

[[nodiscard]] inline ScenarioSpec sensory_load_open_short() {
    ScenarioSpec spec;
    spec.id = "sensory_load_open_short";
    spec.title = "Carga eléctrica abierta y en cortocircuito";
    spec.description =
        "Carga eléctrica abierta y cortocircuitada, con corriente y "
        "recuperación observables.";
    spec.category = ScenarioCategory::Electrical;
    spec.engine = {0, 1'000'000, 56};
    spec.duration_ns = 100'000'000;
    spec.faults = {
        emulation::FaultWindow{emulation::EmulationFaultType::LoadOpen,
                               0.020, 0.020, 0.0},
        emulation::FaultWindow{emulation::EmulationFaultType::LoadShort,
                               0.060, 0.020, 0.01}};
    spec.initial = {
        {{SignalKind::Input, "voltage"}, 12.0}};
    spec.criteria = {
        {"load_open_current", {SignalKind::Output, "current"},
         Comparison::Near, 0.0, 0.0, to_ns(0.030)},
        {"load_open_flag", {SignalKind::Output, "open"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.030)},
        {"load_open_recovery", {SignalKind::Output, "current"},
         Comparison::Near, 1.2, 1.0e-12, to_ns(0.050)},
        {"load_short_current", {SignalKind::Output, "current"},
         Comparison::AtLeast, 100.0, 0.0, to_ns(0.070)},
        {"load_short_flag", {SignalKind::Output, "short"},
         Comparison::AtLeast, 0.5, 0.0, to_ns(0.070)},
        {"load_short_recovery", {SignalKind::Output, "current"},
         Comparison::Near, 1.2, 1.0e-12, to_ns(0.090)}};
    spec.evidence_times = {to_ns(0.030), to_ns(0.050), to_ns(0.070),
                           to_ns(0.090)};
    spec.requirements = {"RF-017", "RF-019"};
    spec.hazards = {"HZ-007", "HZ-009"};
    spec.model_factory = [](const ScenarioSpec& source) {
        emulation::ElectricalLoadParameters p;
        p.mode = emulation::ElectricalLoadMode::Resistive;
        p.resistance = 10.0;
        p.maximum_voltage = 40.0;
        p.short_resistance = 0.01;
        p.faults = emulation_schedule(source.faults);
        return std::make_shared<emulation::ElectricalLoadModel>(p);
    };
    return spec;
}

namespace detail {

[[nodiscard]] inline ScenarioSpec actuator_scenario(
    std::string id, std::string title, std::string description,
    std::vector<FaultEvent> faults, std::vector<Criterion> criteria,
    std::vector<sim::TimeNs> evidence_times) {
    ScenarioSpec spec;
    spec.id = std::move(id);
    spec.title = std::move(title);
    spec.description = std::move(description);
    spec.category = ScenarioCategory::Mechanical;
    spec.engine = {0, 1'000'000, 57};
    spec.duration_ns = 150'000'000;
    spec.faults = std::move(faults);
    spec.initial = {
        {{SignalKind::Input, "command"}, 1.0},
        {{SignalKind::Input, "supply_voltage"}, 24.0}};
    spec.criteria = std::move(criteria);
    spec.evidence_times = std::move(evidence_times);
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

}  // namespace detail

[[nodiscard]] inline ScenarioSpec mechanical_actuator_open() {
    ScenarioSpec spec = detail::actuator_scenario(
        "mechanical_actuator_open", "Actuador lineal abierto",
        "Actuador sin movimiento durante la ventana y recuperación posterior.",
        {emulation::FaultWindow{emulation::EmulationFaultType::ActuatorOpen,
                                0.020, 0.060, 0.0}},
        {{"open_velocity", {SignalKind::Output, "velocity"},
          Comparison::Near, 0.0, 1.0e-12, to_ns(0.050)},
         {"open_position", {SignalKind::Output, "position"},
          Comparison::Near, 0.0, 1.0e-12, to_ns(0.050)},
         {"open_flag", {SignalKind::Output, "open"}, Comparison::AtLeast,
          0.5, 0.0, to_ns(0.050)},
         {"open_recovery", {SignalKind::Output, "velocity"},
          Comparison::AtLeast, 0.1, 0.0, to_ns(0.120)}},
        {to_ns(0.050), to_ns(0.120)});
    spec.initial[0].value = 0.0;
    spec.stimuli = {
        {to_ns(0.020), {SignalKind::Input, "command"}, 1.0}};
    return spec;
}

[[nodiscard]] inline ScenarioSpec mechanical_actuator_short() {
    ScenarioSpec spec = detail::actuator_scenario(
        "mechanical_actuator_short", "Actuador lineal en cortocircuito",
        "Actuador que avanza a máxima velocidad hasta el final de carrera y "
        "señaliza el cortocircuito.",
        {emulation::FaultWindow{emulation::EmulationFaultType::ActuatorShort,
                                0.020, 0.600, 0.0}},
        {{"short_velocity", {SignalKind::Output, "velocity"},
          Comparison::Near, 0.2, 1.0e-12, to_ns(0.025)},
         {"short_flag", {SignalKind::Output, "short"}, Comparison::AtLeast,
          0.5, 0.0, to_ns(0.025)},
         {"short_at_maximum", {SignalKind::Output, "at_maximum"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.620)}},
        {to_ns(0.025), to_ns(0.620)});
    spec.duration_ns = 700'000'000;
    return spec;
}

[[nodiscard]] inline ScenarioSpec mechanical_actuator_degraded() {
    return detail::actuator_scenario(
        "mechanical_actuator_degraded", "Actuador lineal degradado",
        "Velocidad limitada al 50 % durante la ventana y recuperación.",
        {emulation::FaultWindow{
            emulation::EmulationFaultType::ActuatorDegraded, 0.020, 0.040,
            0.5}},
        {{"degraded_velocity", {SignalKind::Output, "velocity"},
          Comparison::Near, 0.1, 1.0e-12, to_ns(0.040)},
         {"degraded_flag", {SignalKind::Output, "fault"},
          Comparison::AtLeast, 0.5, 0.0, to_ns(0.040)},
         {"degraded_recovery", {SignalKind::Output, "velocity"},
          Comparison::Near, 0.2, 1.0e-12, to_ns(0.080)}},
        {to_ns(0.040), to_ns(0.080)});
}

}  // namespace controlcore::scenarios
