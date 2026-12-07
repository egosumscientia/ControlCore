#include "controlcore/emulation/actuators/holding_brake.hpp"
#include "controlcore/emulation/actuators/linear_actuator.hpp"
#include "controlcore/emulation/integration/dc_bus_load.hpp"
#include "controlcore/emulation/integration/motor_sensor_suite.hpp"
#include "controlcore/emulation/integration/motor_with_loads.hpp"
#include "controlcore/emulation/loads/electrical_load.hpp"
#include "controlcore/emulation/loads/mechanical_load.hpp"
#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/emulation/sensors/encoder.hpp"
#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::emulation;
using controlcore::motors::BldcMotorModel;
using controlcore::motors::BldcParameters;
using controlcore::motors::DcMotorModel;
using controlcore::motors::DcMotorParameters;
using controlcore::motors::DcVariant;
using controlcore::motors::MechanicalParameters;
using controlcore::motors::ThermalParameters;
namespace sim = controlcore::sim;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase {
    std::string name;
    std::function<void()> fn;
};
std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}
struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                          \
    void name();                                                            \
    static Registrar registrar_##name(#name, name);                         \
    void name()

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                             \
    do {                                                                    \
        ++g_checks;                                                         \
        const double a_ = (actual);                                         \
        const double e_ = (expected);                                       \
        if (std::abs(a_ - e_) > (tolerance)) {                              \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_          \
                      << ", expected " << e_ << " +/- " << (tolerance)      \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_THROWS_AS(expression, exception_type)                         \
    do {                                                                    \
        ++g_checks;                                                         \
        bool threw_ = false;                                                \
        try {                                                               \
            (void)(expression);                                             \
        } catch (const exception_type&) {                                   \
            threw_ = true;                                                  \
        } catch (...) {                                                     \
        }                                                                   \
        if (!threw_) {                                                      \
            std::cerr << "Expected " #exception_type " from " #expression   \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

MechanicalParameters mechanical(double inertia, double viscous, double dry,
                                double constant_load) {
    MechanicalParameters parameters;
    parameters.rotor_inertia = inertia;
    parameters.viscous_friction = viscous;
    parameters.dry_friction = dry;
    parameters.constant_load_torque = constant_load;
    parameters.stiction_epsilon = 1.0e-3;
    return parameters;
}

ThermalParameters two_node_thermal() {
    return ThermalParameters::two_node(80.0, 5.0, 2.5, 0.5, 293.15);
}

DcMotorParameters dc_pm_parameters() {
    DcMotorParameters p;
    p.variant = DcVariant::PermanentMagnet;
    p.armature_resistance = 1.2;
    p.armature_inductance = 0.004;
    p.back_emf_constant = 0.055;
    p.torque_constant = 0.055;
    p.mechanical = mechanical(0.0005, 5.0e-5, 0.0, 0.1);
    p.thermal = two_node_thermal();
    p.metadata = {ParameterSource::ReferenceVirtual, "B4 DC reference profile",
                  "Virtual bench values; not industrial limits"};
    return p;
}

}  // namespace

TEST(analog_sensor_nominal_filter_noise_and_saturation) {
    AnalogSensorParameters parameters = reference_current_sensor();
    parameters.bandwidth_hz = 0.0;
    parameters.noise_amplitude = 0.0;
    parameters.gain = 2.0;
    parameters.offset = 1.0;
    AnalogSensorModel sensor(parameters);
    AnalogSensorResult result = sensor.evaluate(0.0, 3.0, 0.0);
    CHECK_NEAR(result.measured_value, 7.0, 1e-12);
    CHECK(result.valid);

    parameters = reference_current_sensor();
    parameters.noise_amplitude = 0.0;
    parameters.bandwidth_hz = 1000.0;
    AnalogSensorModel filtered(parameters);
    sim::State state = {0.0};
    sim::Inputs inputs = {2.0};
    sim::State derivative = {0.0};
    filtered.derivative(0.0, state, inputs, derivative);
    CHECK_NEAR(derivative[0], 2.0 * kTwoPi * 1000.0, 1e-9);
    result = filtered.evaluate(0.0, 2.0, 2.0);
    CHECK_NEAR(result.measured_value, 2.0, 1e-12);

    AnalogSensorParameters saturating = reference_current_sensor();
    saturating.noise_amplitude = 0.0;
    saturating.bandwidth_hz = 0.0;
    AnalogSensorModel saturated(saturating);
    result = saturated.evaluate(0.0, 30.0, 0.0);
    CHECK_NEAR(result.measured_value, 20.0, 1e-12);
    CHECK(result.saturated);
    CHECK(result.out_of_range);
    CHECK(!result.valid);

    AnalogSensorParameters noisy = reference_current_sensor();
    noisy.noise_amplitude = 0.2;
    noisy.bandwidth_hz = 0.0;
    AnalogSensorModel noise_sensor(noisy);
    const double first = noise_sensor.evaluate(0.1, 1.0, 0.0).measured_value;
    const double second = noise_sensor.evaluate(0.1, 1.0, 0.0).measured_value;
    CHECK_NEAR(first, second, 1e-15);
}

TEST(analog_sensor_faults) {
    AnalogSensorParameters parameters = reference_current_sensor();
    parameters.bandwidth_hz = 0.0;
    parameters.noise_amplitude = 0.0;
    parameters.faults = FaultSchedule({
        {EmulationFaultType::SensorDisconnected, 0.01, 0.01, 0.0},
        {EmulationFaultType::SensorStuck, 0.02, 0.01, 5.0},
        {EmulationFaultType::SensorGainError, 0.03, 0.01, 0.1},
        {EmulationFaultType::SensorOffsetError, 0.04, 0.01, 2.0},
        {EmulationFaultType::SensorOutOfRange, 0.05, 0.01, 0.0},
    });
    AnalogSensorModel sensor(parameters);
    AnalogSensorResult result = sensor.evaluate(0.005, 2.0, 0.0);
    CHECK(result.valid);
    result = sensor.evaluate(0.015, 2.0, 0.0);
    CHECK(!result.valid);
    CHECK(result.fault);
    CHECK_NEAR(result.measured_value, 0.0, 1e-12);
    result = sensor.evaluate(0.025, 2.0, 0.0);
    CHECK(result.stuck);
    CHECK(!result.valid);
    CHECK_NEAR(result.measured_value, 5.0, 1e-12);
    result = sensor.evaluate(0.035, 10.0, 0.0);
    CHECK(result.fault);
    CHECK_NEAR(result.measured_value, 11.0, 1e-12);
    CHECK(!result.valid);
    result = sensor.evaluate(0.045, 3.0, 0.0);
    CHECK_NEAR(result.measured_value, 5.0, 1e-12);
    result = sensor.evaluate(0.055, 3.0, 0.0);
    CHECK(result.out_of_range);
    CHECK(result.saturated);
    CHECK_NEAR(result.measured_value, 20.0, 1e-12);
}

TEST(sensor_bandwidth_step_validation) {
    AnalogSensorParameters parameters = reference_current_sensor();
    parameters.bandwidth_hz = 1000.0;
    parameters.validate_step(10.0e-6);
    CHECK_THROWS_AS(parameters.validate_step(100.0e-6),
                    std::invalid_argument);
}

TEST(encoder_counts_quadrature_and_index) {
    EncoderParameters parameters = reference_encoder();
    parameters.validate_step(10.0e-6);
    auto encoder = std::make_shared<IncrementalEncoderModel>(parameters);
    sim::SimulationEngine engine({0, 10'000, 51}, encoder);
    engine.inputs()[0] = kTwoPi;
    engine.start();
    engine.advance(500'000'000);
    const auto& outputs = engine.outputs();
    CHECK_NEAR(outputs[0], 2000.0, 2.0);
    CHECK_NEAR(outputs[1], kPi, 0.01);
    CHECK(outputs[5] > 0.5);
    CHECK(outputs[7] > 0.5);
    CHECK(outputs[9] < 0.5);

    sim::State state = {0.0};
    sim::Inputs inputs = {kTwoPi};
    sim::Outputs sample(10, 0.0);
    encoder->outputs(0.0, state, inputs, sample);
    CHECK(sample[4] > 0.5);
    state[0] = 10.0;
    encoder->outputs(0.0, state, inputs, sample);
    CHECK(sample[4] < 0.5);
    state[0] = 3.0;
    encoder->outputs(0.0, state, inputs, sample);
    CHECK(sample[4] > 0.5);
    CHECK(sample[2] < 0.5);
    CHECK(sample[3] > 0.5);

    inputs[0] = -kTwoPi;
    state[0] = 100.0;
    encoder->outputs(0.0, state, inputs, sample);
    CHECK(sample[5] < -0.5);
}

TEST(encoder_faults_and_step_validation) {
    EncoderParameters parameters = reference_encoder();
    parameters.faults = FaultSchedule({
        {EmulationFaultType::EncoderStuck, 0.01, 0.01, 0.0},
        {EmulationFaultType::EncoderLossOfA, 0.02, 0.01, 0.0},
        {EmulationFaultType::EncoderIndexMissing, 0.03, 0.01, 0.0},
    });
    IncrementalEncoderModel encoder(parameters);
    sim::State state = {100.0};
    sim::Inputs inputs = {kTwoPi};
    sim::Outputs outputs(10, 0.0);
    encoder.outputs(0.0, state, inputs, outputs);
    CHECK(outputs[7] > 0.5);
    encoder.outputs(0.015, state, inputs, outputs);
    CHECK(outputs[8] > 0.5);
    CHECK(outputs[7] < 0.5);
    encoder.outputs(0.025, state, inputs, outputs);
    CHECK(outputs[2] < 0.5);
    CHECK(outputs[7] < 0.5);
    encoder.outputs(0.035, state, inputs, outputs);
    CHECK(outputs[4] < 0.5);

    EncoderParameters too_fast = reference_encoder();
    too_fast.maximum_speed_rad_s = 400.0;
    CHECK_THROWS_AS(too_fast.validate_step(1.0e-3), std::invalid_argument);
}

TEST(electrical_load_modes_limits_and_faults) {
    ElectricalLoadParameters resistive = reference_resistive_load();
    ElectricalLoadModel resistor(resistive);
    ElectricalLoadResult result = resistor.evaluate(0.0, 24.0);
    CHECK_NEAR(result.current, 2.4, 1e-12);
    CHECK_NEAR(result.power, 57.6, 1e-12);
    CHECK(result.valid);

    ElectricalLoadParameters constant_current = resistive;
    constant_current.mode = ElectricalLoadMode::ConstantCurrent;
    constant_current.current_setpoint = 2.0;
    constant_current.minimum_voltage = 10.0;
    constant_current.maximum_current = 5.0;
    ElectricalLoadModel current_load(constant_current);
    result = current_load.evaluate(0.0, 12.0);
    CHECK_NEAR(result.current, 2.0, 1e-12);
    result = current_load.evaluate(0.0, 5.0);
    CHECK_NEAR(result.current, 0.0, 1e-12);
    CHECK(!result.valid);
    constant_current.maximum_current = 1.0;
    ElectricalLoadModel limited(constant_current);
    result = limited.evaluate(0.0, 12.0);
    CHECK_NEAR(result.current, 1.0, 1e-12);
    CHECK(result.overload);

    ElectricalLoadParameters constant_power = resistive;
    constant_power.mode = ElectricalLoadMode::ConstantPower;
    constant_power.power_setpoint = 50.0;
    constant_power.minimum_voltage = 10.0;
    constant_power.maximum_current = 5.0;
    ElectricalLoadModel power_load(constant_power);
    result = power_load.evaluate(0.0, 24.0);
    CHECK_NEAR(result.current, 50.0 / 24.0, 1e-12);
    CHECK_NEAR(result.power, 50.0, 1e-12);
    result = power_load.evaluate(0.0, 5.0);
    CHECK_NEAR(result.current, 0.0, 1e-12);
    CHECK(!result.valid);

    ElectricalLoadParameters faulted = resistive;
    faulted.faults = FaultSchedule({
        {EmulationFaultType::LoadOpen, 0.01, 0.01, 0.0},
        {EmulationFaultType::LoadShort, 0.02, 0.01, 0.1},
    });
    ElectricalLoadModel load(faulted);
    result = load.evaluate(0.015, 24.0);
    CHECK(result.open);
    CHECK_NEAR(result.current, 0.0, 1e-12);
    result = load.evaluate(0.025, 24.0);
    CHECK(result.shorted);
    CHECK_NEAR(result.current, 240.0, 1e-9);
    CHECK(result.fault);
}

TEST(mechanical_load_reuses_b7_law_and_faults) {
    MechanicalLoadParameters parameters;
    parameters.constant_torque = 0.1;
    parameters.linear_coefficient = 0.01;
    parameters.quadratic_coefficient = 0.001;
    parameters.position_amplitude = 0.05;
    parameters.position_frequency = 2.0;
    parameters.position_phase = 0.3;
    parameters.gear_ratio = 2.0;
    parameters.jam_torque = 100.0;
    parameters.stuck_torque = 0.5;
    MechanicalLoadModel load(parameters);
    const double expected =
        parameters.to_mechanical().resisting_torque(10.0, 0.5);
    MechanicalLoadResult result = load.evaluate(0.0, 10.0, 0.5);
    CHECK_NEAR(result.torque, expected, 1e-12);
    CHECK(result.valid);

    parameters.faults = FaultSchedule({
        {EmulationFaultType::LoadJam, 0.01, 0.01, 0.0},
        {EmulationFaultType::LoadLossOfLoad, 0.02, 0.01, 0.0},
        {EmulationFaultType::LoadStuck, 0.03, 0.01, 0.0},
    });
    MechanicalLoadModel faulted(parameters);
    result = faulted.evaluate(0.015, 10.0, 0.5);
    CHECK(result.jammed);
    CHECK_NEAR(result.torque, 100.0, 1e-12);
    result = faulted.evaluate(0.025, 10.0, 0.5);
    CHECK(result.lost);
    CHECK_NEAR(result.torque, 0.0, 1e-12);
    result = faulted.evaluate(0.035, 10.0, 0.5);
    CHECK(result.stuck);
    CHECK_NEAR(result.torque, 0.5, 1e-12);
}

TEST(holding_brake_dynamics_sign_and_faults) {
    HoldingBrakeParameters parameters = reference_holding_brake();
    HoldingBrakeModel brake(parameters);
    HoldingBrakeResult result =
        brake.evaluate(0.0, parameters.nominal_torque, 0.0,
                       parameters.supply_voltage, 10.0);
    CHECK(result.engaged);
    CHECK_NEAR(result.applied_torque, parameters.nominal_torque, 1e-12);
    result = brake.evaluate(0.0, parameters.nominal_torque, 1.0,
                            parameters.supply_voltage, -10.0);
    CHECK_NEAR(result.applied_torque, -parameters.nominal_torque, 1e-12);
    CHECK(result.coil_current > 0.0);

    sim::State state = {parameters.nominal_torque};
    sim::Inputs inputs = {1.0, parameters.supply_voltage, 0.0};
    sim::State derivative = {0.0};
    brake.derivative(0.0, state, inputs, derivative);
    CHECK(derivative[0] < 0.0);
    inputs[0] = 0.0;
    brake.derivative(0.0, state, inputs, derivative);
    CHECK_NEAR(derivative[0], 0.0, 1e-12);
    inputs[1] = 10.0;
    brake.derivative(0.0, state, inputs, derivative);
    CHECK_NEAR(derivative[0], 0.0, 1e-12);

    parameters.faults = FaultSchedule({
        {EmulationFaultType::BrakeStuckEngaged, 0.01, 0.01, 0.0},
        {EmulationFaultType::BrakeCoilOpen, 0.02, 0.01, 0.0},
    });
    HoldingBrakeModel faulted(parameters);
    result = faulted.evaluate(0.015, 0.0, 1.0, 24.0, 0.0);
    CHECK(result.fault);
    CHECK(result.stuck);
    result = faulted.evaluate(0.025, 0.0, 1.0, 24.0, 0.0);
    CHECK(result.fault);
    CHECK_NEAR(result.coil_current, 0.0, 1e-12);
}

TEST(linear_actuator_limits_and_faults) {
    LinearActuatorParameters parameters = reference_linear_actuator();
    LinearActuatorModel actuator(parameters);
    CHECK_NEAR(actuator.velocity(0.0, 0.0, 1.0, 24.0, 0.0),
               parameters.maximum_speed, 1e-12);
    CHECK_NEAR(actuator.velocity(0.0, parameters.stroke, 1.0, 24.0, 0.0),
               0.0, 1e-12);
    CHECK_NEAR(actuator.velocity(0.0, 0.5 * parameters.stroke, 0.0, 24.0,
                                 0.0),
               -parameters.maximum_speed, 1e-12);
    CHECK_NEAR(actuator.velocity(0.0, 0.0, 1.0, 10.0, 0.0), 0.0, 1e-12);

    parameters.faults = FaultSchedule({
        {EmulationFaultType::ActuatorStuck, 0.01, 0.01, 0.0},
        {EmulationFaultType::ActuatorShort, 0.02, 0.01, 0.0},
        {EmulationFaultType::ActuatorDegraded, 0.03, 0.01, 0.5},
    });
    LinearActuatorModel faulted(parameters);
    CHECK_NEAR(faulted.velocity(0.015, 0.0, 1.0, 24.0, 0.0), 0.0, 1e-12);
    CHECK_NEAR(faulted.velocity(0.025, 0.0, 0.0, 24.0, 0.0),
               parameters.maximum_speed, 1e-12);
    CHECK_NEAR(faulted.velocity(0.035, 0.0, 1.0, 24.0, 0.0),
               0.5 * parameters.maximum_speed, 1e-12);
}

TEST(motor_sensor_suite_with_dc_motor_and_determinism) {
    auto make_config = [] {
        MotorSensorSuiteConfig config;
        config.motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
        config.simulation_step_s = 10.0e-6;
        return config;
    };
    auto drive_a = std::make_shared<MotorSensorSuiteModel>(make_config());
    auto drive_b = std::make_shared<MotorSensorSuiteModel>(make_config());
    sim::SimulationEngine engine_a({0, 10'000, 61}, drive_a);
    sim::SimulationEngine engine_b({0, 10'000, 61}, drive_b);
    for (sim::SimulationEngine* engine : {&engine_a, &engine_b}) {
        engine->set_input(0, 12.0);
        engine->set_input(1, 0.0);
        engine->set_input(2, 0.0);
        engine->start();
    }
    engine_a.advance(50'000'000);
    engine_b.advance(50'000'000);
    CHECK(engine_a.capture().sha256 == engine_b.capture().sha256);
    const auto schema = drive_a->schema();
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t count = find_output(schema, "encoder_count");
    const std::size_t current =
        find_output(schema, "current_measured_value");
    const std::size_t current_valid = find_output(schema, "current_valid");
    const std::size_t voltage =
        find_output(schema, "voltage_measured_value");
    const std::size_t temperature =
        find_output(schema, "temperature_measured_value");
    CHECK(engine_a.outputs()[speed] > 0.0);
    CHECK(engine_a.outputs()[count] > 0.0);
    CHECK(engine_a.outputs()[current] > 0.0);
    CHECK(engine_a.outputs()[current_valid] > 0.5);
    CHECK(engine_a.outputs()[voltage] > 10.0);
    CHECK(engine_a.outputs()[temperature] > 290.0);
}

TEST(motor_sensor_suite_with_bldc_motor) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    MotorSensorSuiteConfig config;
    config.motor = std::make_shared<BldcMotorModel>(p);
    config.simulation_step_s = 10.0e-6;
    auto drive = std::make_shared<MotorSensorSuiteModel>(config);
    sim::SimulationEngine engine({0, 10'000, 66}, drive);
    const auto schema = drive->schema();
    engine.set_state(find_state(schema, "rotor_angle"), 0.3);
    engine.set_input(0, 1.0);
    engine.set_input(1, -0.5);
    engine.set_input(2, -0.5);
    engine.set_input(3, 0.0);
    engine.start();
    engine.advance(20'000'000);
    const std::size_t current =
        find_output(schema, "current_measured_value");
    const std::size_t count = find_output(schema, "encoder_count");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    CHECK(std::abs(engine.outputs()[current]) > 0.0);
    CHECK(std::abs(engine.outputs()[count]) > 0.0);
    CHECK(std::abs(engine.outputs()[speed]) > 0.0);
}

TEST(motor_sensor_suite_reports_sensor_and_encoder_faults) {
    MotorSensorSuiteConfig config;
    config.motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
    config.simulation_step_s = 10.0e-6;
    config.current_sensor.faults = FaultSchedule(
        {{EmulationFaultType::SensorDisconnected, 0.01, 0.0, 0.0}});
    config.encoder.faults = FaultSchedule(
        {{EmulationFaultType::EncoderStuck, 0.01, 0.0, 0.0}});
    auto drive = std::make_shared<MotorSensorSuiteModel>(config);
    sim::SimulationEngine engine({0, 10'000, 62}, drive);
    engine.set_input(0, 12.0);
    engine.start();
    engine.advance(20'000'000);
    const auto schema = drive->schema();
    const std::size_t current_valid =
        find_output(schema, "current_valid");
    const std::size_t current_fault =
        find_output(schema, "current_fault");
    const std::size_t encoder_stuck =
        find_output(schema, "encoder_stuck");
    const std::size_t encoder_count = find_output(schema, "encoder_count");
    CHECK(engine.outputs()[current_valid] < 0.5);
    CHECK(engine.outputs()[current_fault] > 0.5);
    CHECK(engine.outputs()[encoder_stuck] > 0.5);
    const double frozen = engine.outputs()[encoder_count];
    engine.advance(10'000'000);
    CHECK_NEAR(engine.outputs()[encoder_count], frozen, 1e-12);
}

TEST(motor_with_loads_reduces_speed_and_brake_stops) {
    auto run = [](bool load_enabled, bool brake_enabled) {
        MotorWithLoadsConfig config;
        config.motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
        config.has_load = true;
        config.load.constant_torque = 0.2;
        config.load.quadratic_coefficient = 1.0e-5;
        config.has_brake = brake_enabled;
        config.simulation_step_s = 10.0e-6;
        auto model = std::make_shared<MotorWithLoadsModel>(config);
        sim::SimulationEngine engine({0, 10'000, 63}, model);
        const auto schema = model->schema();
        engine.set_input(0, 12.0);
        engine.set_input(1, 0.0);
        engine.set_input(2, 0.0);
        engine.set_input(3, load_enabled ? 1.0 : 0.0);
        engine.set_input(4, 1.0);  // release brake
        engine.start();
        engine.advance(100'000'000);
        const std::size_t speed = find_output(schema, "motor_rotor_speed");
        const double loaded_speed = engine.outputs()[speed];
        if (brake_enabled) {
            engine.set_input(4, 0.0);  // engage
            engine.advance(200'000'000);
        }
        return std::pair<double, double>(loaded_speed,
                                         engine.outputs()[speed]);
    };
    const auto unloaded = run(false, false);
    const auto loaded = run(true, false);
    CHECK(loaded.first < unloaded.first);
    const auto braked = run(true, true);
    CHECK(braked.second < braked.first);
}

TEST(dc_bus_load_energy_and_faults) {
    DcBusLoadConfig config;
    config.link.cell_capacitance = 1.0e-3;
    config.link.cell_esr = 0.01;
    config.link.bleed_resistance = 1000.0;
    config.link.initial_voltage = 24.0;
    config.link.overvoltage_threshold = 40.0;
    config.link.undervoltage_threshold = 1.0;
    config.load = reference_resistive_load();
    config.simulation_step_s = 100.0e-6;
    auto model = std::make_shared<DcBusLoadModel>(config);
    sim::SimulationEngine engine({0, 100'000, 64}, model);
    engine.set_input(0, 0.0);
    engine.set_input(1, 1.0);
    engine.start();
    engine.advance(50'000'000);
    const auto schema = model->schema();
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t current = find_output(schema, "load_current");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(engine.outputs()[bus] < 24.0);
    CHECK(engine.outputs()[current] > 0.0);
    CHECK_NEAR(engine.outputs()[current],
               engine.outputs()[bus] / 10.0, 1e-9);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-2);

    config.load.faults = FaultSchedule({
        {EmulationFaultType::LoadOpen, 0.0, 0.0, 0.0},
    });
    auto open_model = std::make_shared<DcBusLoadModel>(config);
    sim::SimulationEngine open_engine({0, 100'000, 65}, open_model);
    open_engine.start();
    open_engine.advance(10'000'000);
    const std::size_t open = find_output(open_model->schema(), "load_open");
    CHECK(open_engine.outputs()[open] > 0.5);
}

TEST(emulation_validation_rejects_invalid_configuration) {
    AnalogSensorParameters sensor = reference_current_sensor();
    sensor.minimum = 10.0;
    sensor.maximum = 0.0;
    CHECK_THROWS_AS(AnalogSensorModel(sensor), std::invalid_argument);

    EncoderParameters encoder = reference_encoder();
    encoder.counts_per_revolution = 0;
    CHECK_THROWS_AS(IncrementalEncoderModel(encoder), std::invalid_argument);

    ElectricalLoadParameters load = reference_resistive_load();
    load.resistance = 0.0;
    CHECK_THROWS_AS(ElectricalLoadModel(load), std::invalid_argument);

    LinearActuatorParameters actuator = reference_linear_actuator();
    actuator.stroke = 0.0;
    CHECK_THROWS_AS(LinearActuatorModel(actuator), std::invalid_argument);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: "
                      << error.what() << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ")
                  << test.name << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

TEST(analog_sensor_boundary_is_valid_and_dc_short_solves_exactly) {
    AnalogSensorParameters sensor = reference_current_sensor();
    sensor.noise_amplitude = 0.0;
    sensor.bandwidth_hz = 0.0;
    AnalogSensorModel boundary(sensor);
    const AnalogSensorResult zero = boundary.evaluate(0.0, sensor.minimum, 0.0);
    CHECK(!zero.out_of_range);
    CHECK(!zero.saturated);
    CHECK(zero.valid);

    ElectricalLoadParameters power = reference_resistive_load();
    power.mode = ElectricalLoadMode::ConstantPower;
    power.power_setpoint = 50.0;
    power.minimum_voltage = 10.0;
    power.maximum_voltage = 40.0;
    power.resistance = 10.0;
    ElectricalLoadModel load(power);
    // Equivalent resistance is smallest at Vmin: Vmin^2/P = 2 ohm.
    CHECK_NEAR(power.minimum_resistance(), 2.0, 1e-12);

    DcBusLoadConfig config;
    config.link.cell_capacitance = 1.0e-3;
    config.link.cell_esr = 0.01;
    config.link.bleed_resistance = 1000.0;
    config.link.initial_voltage = 24.0;
    config.simulation_step_s = 10.0e-6;
    config.load = reference_resistive_load();
    config.load.faults = FaultSchedule({
        {EmulationFaultType::LoadShort, 0.0, 0.0, 0.0},
    });
    auto shorted = std::make_shared<DcBusLoadModel>(config);
    sim::SimulationEngine engine({0, 10'000, 99}, shorted);
    engine.set_input(0, 0.0);
    engine.set_input(1, 1.0);
    const auto schema = shorted->schema();
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t current = find_output(schema, "load_current");
    CHECK_NEAR(engine.outputs()[bus], 12.0, 0.2);
    CHECK_NEAR(engine.outputs()[current], 1200.0, 20.0);
}

TEST(holding_brake_static_hold_opposes_external_load_at_zero_speed) {
    HoldingBrakeParameters parameters = reference_holding_brake();
    HoldingBrakeModel brake(parameters);
    const HoldingBrakeResult holding = brake.evaluate(
        0.0, parameters.nominal_torque, 0.0, parameters.supply_voltage,
        0.0, 0.5);
    CHECK_NEAR(holding.applied_torque, -0.5, 1e-12);
    const HoldingBrakeResult saturated = brake.evaluate(
        0.0, parameters.nominal_torque, 0.0, parameters.supply_voltage,
        0.0, 10.0 * parameters.nominal_torque);
    CHECK_NEAR(saturated.applied_torque, -parameters.nominal_torque, 1e-12);
}
