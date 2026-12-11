#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/motors/induction/induction_motor.hpp"
#include "controlcore/motors/pmsm/pmsm_motor.hpp"
#include "controlcore/motors/srm/srm_motor.hpp"
#include "controlcore/motors/stepper/stepper_motor.hpp"
#include "controlcore/motors/synchronous/synchronous_motor.hpp"
#include "controlcore/power/braking/braking.hpp"
#include "controlcore/power/common/series.hpp"
#include "controlcore/power/converters/dc_dc.hpp"
#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/faults/faults.hpp"
#include "controlcore/power/h_bridges/h_bridge.hpp"
#include "controlcore/power/integration/dc_motor_drive.hpp"
#include "controlcore/power/integration/front_ends.hpp"
#include "controlcore/power/integration/multiphase_drive.hpp"
#include "controlcore/power/integration/three_phase_drive.hpp"
#include "controlcore/power/inverters/inverter.hpp"
#include "controlcore/power/inverters/multiphase_bridge.hpp"
#include "controlcore/power/rectifiers/rectifier.hpp"
#include "controlcore/power/sources/sources.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::power;
namespace sim = controlcore::sim;
using controlcore::motors::AnalyticSrmFluxMap;
using controlcore::motors::BldcMotorModel;
using controlcore::motors::BldcParameters;
using controlcore::motors::DcMotorModel;
using controlcore::motors::DcMotorParameters;
using controlcore::motors::DcVariant;
using controlcore::motors::InductionMotorModel;
using controlcore::motors::InductionParameters;
using controlcore::motors::MechanicalParameters;
using controlcore::motors::PmsmMotorModel;
using controlcore::motors::PmsmParameters;
using controlcore::motors::PmsmVariant;
using controlcore::motors::SrmMotorModel;
using controlcore::motors::SrmParameters;
using controlcore::motors::StepperMotorModel;
using controlcore::motors::StepperParameters;
using controlcore::motors::StepperVariant;
using controlcore::motors::SynchronousMotorModel;
using controlcore::motors::SynchronousParameters;
using controlcore::motors::ThermalParameters;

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

ThermalParameters three_node_thermal() {
    return ThermalParameters::three_node(50.0, 20.0, 5.0, 1.0, 0.5, 0.5, 0.5,
                                         293.15);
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

DcSourceParameters dc_source(double voltage, double resistance) {
    DcSourceParameters p;
    p.open_circuit_voltage = voltage;
    p.series_resistance = resistance;
    p.current_limit = 10.0;
    p.foldback_resistance = 0.5;
    return p;
}

DcLinkParameters dc_link(double capacitance, double esr,
                         double initial_voltage) {
    DcLinkParameters p;
    p.cell_capacitance = capacitance;
    p.cell_esr = esr;
    p.series_cells = 1;
    p.parallel_cells = 1;
    p.bleed_resistance = 1000.0;
    p.initial_voltage = initial_voltage;
    p.overvoltage_threshold = 30.0;
    p.undervoltage_threshold = 10.0;
    return p;
}

BridgeParameters ideal_bridge(BridgeMode mode, BridgeModulation modulation,
                              double frequency = 20'000.0,
                              double dead_time = 0.0) {
    BridgeParameters p;
    p.mode = mode;
    p.modulation = modulation;
    p.switching.frequency_hz = frequency;
    p.switching.dead_time_s = dead_time;
    p.switch_device = reference_ideal_switch();
    p.diode_device = reference_ideal_switch();
    p.synchronous = false;
    return p;
}

InverterParameters ideal_inverter(BridgeMode mode,
                                  PwmModulation modulation,
                                  double frequency = 20'000.0,
                                  double dead_time = 0.0) {
    InverterParameters p;
    p.mode = mode;
    p.modulation = modulation;
    p.switching.frequency_hz = frequency;
    p.switching.dead_time_s = dead_time;
    p.switch_device = reference_ideal_switch();
    p.diode_device = reference_ideal_switch();
    return p;
}

double average_over_period(double frequency, double duration,
                           const std::function<double(double)>& sample) {
    const std::size_t count = 200;
    double sum = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const double t = duration * (static_cast<double>(i) + 0.5) /
                         static_cast<double>(count);
        sum += sample(t);
    }
    (void)frequency;
    return sum / static_cast<double>(count);
}

}  // namespace

TEST(dc_source_ideal_nonideal_limit_and_enable) {
    DcSourceParameters parameters = dc_source(24.0, 0.1);
    DcSourceModel model(parameters);
    DcSourceResult result = model.evaluate(2.0, true);
    CHECK_NEAR(result.terminal_voltage, 23.8, 1e-12);
    CHECK_NEAR(result.output_power, 47.6, 1e-12);
    CHECK_NEAR(result.source_loss, 0.4, 1e-12);
    CHECK(!result.overloaded);

    result = model.evaluate(12.0, true);
    CHECK(result.overloaded);
    CHECK(result.current_limited);
    CHECK_NEAR(result.terminal_voltage, 24.0 - 1.2 - 1.0, 1e-12);
    CHECK(result.source_loss > 1.0);

    result = model.evaluate(2.0, false);
    CHECK_NEAR(result.terminal_voltage, 0.0, 1e-12);
    CHECK_NEAR(result.output_power, 0.0, 1e-12);
}

TEST(source_foldback_loss_matches_terminal_power_balance) {
    // Foldback drops sign(I) * R * excess; its dissipated power is
    // R * excess * |I|, not R * excess^2.
    DcSourceParameters parameters = dc_source(24.0, 0.1);
    DcSourceModel model(parameters);
    const DcSourceResult forward = model.evaluate(12.0, true);
    CHECK_NEAR(forward.terminal_voltage, 21.8, 1.0e-12);
    CHECK_NEAR(forward.output_power, 261.6, 1.0e-12);
    CHECK_NEAR(forward.source_loss, 26.4, 1.0e-12);
    CHECK_NEAR(parameters.open_circuit_voltage * 12.0 -
                   forward.output_power - forward.source_loss,
               0.0, 1.0e-12);

    const DcSourceResult reverse = model.evaluate(-12.0, true);
    CHECK_NEAR(reverse.source_loss, 26.4, 1.0e-12);
    CHECK_NEAR(parameters.open_circuit_voltage * -12.0 -
                   reverse.output_power - reverse.source_loss,
               0.0, 1.0e-12);

    AcSourceParameters ac;
    ac.phases = AcSourcePhases::ThreePhase;
    ac.peak_voltage = 100.0;
    ac.frequency_hz = 50.0;
    ac.series_resistance = 0.1;
    ac.current_limit = 10.0;
    ac.foldback_resistance = 0.5;
    AcSourceModel ac_model(ac);
    const double currents[3] = {12.0, -12.0, 0.0};
    const AcSourceResult ac_result =
        ac_model.evaluate(0.0, currents, 3, true);
    CHECK_NEAR(ac_result.phase_a_voltage, 97.8, 1.0e-12);
    CHECK_NEAR(ac_result.phase_b_voltage, -47.8, 1.0e-12);
    CHECK_NEAR(ac_result.source_loss, 52.8, 1.0e-12);
    CHECK_NEAR(ac_result.output_power, 1747.2, 1.0e-12);
    CHECK_NEAR(100.0 * 12.0 + (-50.0) * -12.0 -
                   ac_result.output_power - ac_result.source_loss,
               0.0, 1.0e-12);
}

TEST(dc_front_end_foldback_loss_matches_source_power) {
    DcSourceParameters source = dc_source(24.0, 0.1);
    DcLinkParameters link_parameters = dc_link(1.0e-3, 0.0, 20.0);
    DcLinkModel link(link_parameters);
    const auto load = [](double) { return 12.0; };
    const DcFrontEndSolution solution = solve_dc_front_end(
        source, link, 20.0, true, true, 24.0, load);
    CHECK(std::abs(solution.source_current) > 10.0);
    CHECK_NEAR(source.open_circuit_voltage * solution.source_current,
               solution.source_power + solution.source_loss, 1.0e-12);
}

TEST(ac_source_waveform_three_phase_and_sag) {
    AcSourceParameters single;
    single.phases = AcSourcePhases::SinglePhase;
    single.peak_voltage = 100.0;
    single.frequency_hz = 50.0;
    single.initial_phase_rad = 0.0;
    single.sags = {{0.01, 0.01, 0.5}};
    AcSourceModel single_model(single);
    const double current = 0.0;
    AcSourceResult result = single_model.evaluate(0.0, &current, 1, true);
    CHECK_NEAR(result.phase_a_voltage, 100.0, 1e-9);
    result = single_model.evaluate(0.005, &current, 1, true);
    CHECK_NEAR(result.phase_a_voltage, 0.0, 1e-6);
    result = single_model.evaluate(0.01, &current, 1, true);
    CHECK_NEAR(result.phase_a_voltage, -50.0, 1e-6);

    AcSourceParameters three;
    three.phases = AcSourcePhases::ThreePhase;
    three.peak_voltage = 100.0;
    three.frequency_hz = 50.0;
    AcSourceModel three_model(three);
    const double currents[3] = {0.0, 0.0, 0.0};
    result = three_model.evaluate(0.0, currents, 3, true);
    CHECK_NEAR(result.phase_a_voltage, 100.0, 1e-9);
    CHECK_NEAR(result.phase_b_voltage, -50.0, 1e-9);
    CHECK_NEAR(result.phase_c_voltage, -50.0, 1e-9);
}

TEST(series_inductance_and_precharge_resistance) {
    SeriesInductanceParameters inductance;
    inductance.inductance = 1.0e-3;
    inductance.series_resistance = 0.0;
    SeriesInductanceModel inductor(inductance);
    sim::State state = {0.0};
    sim::Inputs inputs = {12.0, 0.0};
    sim::State derivative = {0.0};
    inductor.derivative(0.0, state, inputs, derivative);
    CHECK_NEAR(derivative[0], 12'000.0, 1e-9);

    SeriesResistanceParameters resistance;
    resistance.resistance = 10.0;
    resistance.bypass_resistance = 0.01;
    SeriesResistanceModel resistor(resistance);
    sim::Outputs outputs(4, 0.0);
    resistor.outputs(0.0, {}, {24.0, 0.0}, outputs);
    CHECK_NEAR(outputs[0], 2.4, 1e-12);
    CHECK_NEAR(outputs[2], 57.6, 1e-9);
    resistor.outputs(0.0, {}, {24.0, 1.0}, outputs);
    CHECK_NEAR(outputs[0], 2400.0, 1e-9);
    CHECK_NEAR(outputs[2], 57'600.0, 1e-6);
}

TEST(dc_link_charge_discharge_esr_and_bank) {
    DcLinkParameters parameters;
    parameters.cell_capacitance = 1.0e-3;
    parameters.cell_esr = 0.0;
    parameters.bleed_resistance = kInfiniteCurrent;
    parameters.initial_voltage = 10.0;
    parameters.overvoltage_threshold = 100.0;
    parameters.undervoltage_threshold = 1.0;
    DcLinkModel link(parameters);
    DcLinkResult result = link.evaluate(10.0, 1.0, 0.0, false);
    CHECK_NEAR(result.terminal_voltage, 10.0, 1e-12);
    CHECK_NEAR(result.capacitor_current, 1.0, 1e-12);
    CHECK_NEAR(result.stored_energy, 0.05, 1e-12);
    CHECK_NEAR(result.input_power, 10.0, 1e-12);
    CHECK_NEAR(result.capacitor_current / parameters.capacitance(), 1000.0,
               1e-9);

    DcLinkParameters esr_parameters;
    esr_parameters.cell_capacitance = 0.01;
    esr_parameters.cell_esr = 0.1;
    esr_parameters.bleed_resistance = kInfiniteCurrent;
    esr_parameters.initial_voltage = 10.0;
    esr_parameters.overvoltage_threshold = 100.0;
    DcLinkModel esr_link(esr_parameters);
    result = esr_link.evaluate(10.0, 1.0, 0.0, false);
    CHECK_NEAR(result.terminal_voltage, 10.1, 1e-12);
    CHECK_NEAR(result.esr_loss, 0.1, 1e-12);
    CHECK_NEAR(result.input_power, 10.1, 1e-12);
    CHECK_NEAR(result.input_power - result.esr_loss, 10.0, 1e-12);

    DcLinkParameters bank;
    bank.cell_capacitance = 470.0e-6;
    bank.cell_esr = 0.01;
    bank.series_cells = 2;
    bank.parallel_cells = 3;
    bank.initial_voltage = 10.0;
    bank.overvoltage_threshold = 100.0;
    bank.undervoltage_threshold = 1.0;
    CHECK_NEAR(bank.capacitance(), 705.0e-6, 1e-15);
    CHECK_NEAR(bank.esr(), 0.006666666666666667, 1e-15);
}

TEST(precharge_resistor_limits_and_bleed_discharges) {
    SeriesResistanceParameters precharge;
    precharge.resistance = 10.0;
    precharge.bypass_resistance = 0.1;
    SeriesResistanceModel resistor(precharge);
    sim::Outputs outputs(4, 0.0);
    resistor.outputs(0.0, {}, {24.0, 0.0}, outputs);
    CHECK_NEAR(outputs[0], 2.4, 1e-12);
    resistor.outputs(0.0, {}, {24.0, 1.0}, outputs);
    CHECK_NEAR(outputs[0], 240.0, 1e-9);

    DcLinkParameters parameters;
    parameters.cell_capacitance = 1.0e-3;
    parameters.cell_esr = 0.0;
    parameters.bleed_resistance = 100.0;
    parameters.initial_voltage = 24.0;
    parameters.overvoltage_threshold = 100.0;
    parameters.undervoltage_threshold = 1.0;
    DcLinkModel link(parameters);
    const DcLinkResult result = link.evaluate(24.0, 0.0, 0.0, true);
    CHECK_NEAR(result.bleed_current, 0.24, 1e-12);
    CHECK_NEAR(result.capacitor_current, -0.24, 1e-12);
    CHECK(result.stored_energy > 0.0);
    CHECK_NEAR(result.bleed_loss, 5.76, 1e-9);
    CHECK_NEAR(result.capacitor_current / parameters.capacitance(), -240.0,
               1e-9);
}

TEST(rectifier_averaged_and_explicit_energy) {
    RectifierParameters parameters;
    parameters.topology = RectifierTopology::SinglePhaseFullWave;
    parameters.mode = RectifierMode::Averaged;
    parameters.diode = reference_diode();
    parameters.source_peak_voltage = 100.0;
    parameters.source_frequency_hz = 50.0;
    parameters.source_resistance = 0.5;
    parameters.bus_capacitance = 1.0e-3;
    RectifierModel model(parameters);
    const double voltage = 0.0;
    RectifierResult result = model.evaluate(0.0, &voltage, 1, 50.0);
    const double voc = 2.0 * 100.0 / kPi;
    const double r_eq = 0.5 + 0.02;
    const double expected = (voc - 1.4 - 50.0) / r_eq;
    CHECK_NEAR(result.dc_current, expected, 1e-9);
    CHECK_NEAR(result.input_power, voc * expected, 1e-9);
    CHECK_NEAR(result.output_power, 50.0 * expected, 1e-9);
    CHECK_NEAR(result.input_power - result.output_power,
               result.source_loss + result.conduction_loss, 1e-9);
    CHECK_NEAR(result.ripple_voltage_estimate,
               expected / (2.0 * 50.0 * 1.0e-3), 1e-9);

    parameters.mode = RectifierMode::Explicit;
    parameters.bus_capacitance = 0.0;
    RectifierModel explicit_model(parameters);
    const double source_voltage = 100.0;
    result = explicit_model.evaluate(0.0, &source_voltage, 1, 50.0);
    const double explicit_current = (100.0 - 1.4 - 50.0) / (0.5 + 0.02);
    CHECK_NEAR(result.dc_current, explicit_current, 1e-9);
    CHECK_NEAR(result.input_power - result.output_power,
               result.source_loss + result.conduction_loss, 1e-9);

    parameters.topology = RectifierTopology::ThreePhaseSixPulse;
    parameters.mode = RectifierMode::Averaged;
    parameters.bus_capacitance = 1.0e-3;
    RectifierModel three(parameters);
    const double phases[3] = {0.0, 0.0, 0.0};
    result = three.evaluate(0.0, phases, 3, 150.0);
    const double voc3 = 3.0 * std::sqrt(3.0) * 100.0 / kPi;
    const double r_eq3 = 1.0 + 0.02;
    const double expected3 = (voc3 - 1.4 - 150.0) / r_eq3;
    CHECK_NEAR(result.dc_current, expected3, 1e-9);
    CHECK_NEAR(result.input_power - result.output_power,
               result.source_loss + result.conduction_loss, 1e-9);
}

TEST(rectifier_controlled_and_validation) {
    RectifierParameters parameters;
    parameters.topology = RectifierTopology::ThreePhaseSixPulse;
    parameters.mode = RectifierMode::Averaged;
    parameters.diode = reference_diode();
    parameters.source_peak_voltage = 100.0;
    parameters.source_resistance = 0.5;
    parameters.controlled = true;
    parameters.firing_angle_rad = kPi / 3.0;
    RectifierModel model(parameters);
    const double phases[3] = {0.0, 0.0, 0.0};
    const RectifierResult result = model.evaluate(0.0, phases, 3, 50.0);
    const double voc = 3.0 * std::sqrt(3.0) * 100.0 / kPi * 0.5;
    CHECK_NEAR(result.input_power, voc * result.dc_current, 1e-9);

    parameters.mode = RectifierMode::Explicit;
    CHECK_THROWS_AS(RectifierModel(parameters), std::invalid_argument);
}

TEST(dc_dc_buck_boost_and_buck_boost_energy) {
    DcDcParameters parameters;
    parameters.topology = DcDcTopology::Buck;
    parameters.mode = DcDcMode::Averaged;
    parameters.inductance = 1.0e-3;
    parameters.inductor_resistance = 0.0;
    parameters.switch_device = reference_ideal_switch();
    parameters.freewheel_device = reference_ideal_switch();
    parameters.switching.frequency_hz = 20'000.0;
    parameters.synchronous = false;
    DcDcConverterModel buck(parameters);
    DcDcResult result = buck.evaluate(2.0, 24.0, 12.0, 0.5, true);
    CHECK_NEAR(buck.current_derivative(2.0, 24.0, 12.0, 0.5, true), 0.0,
               1e-12);
    CHECK_NEAR(result.output_current, 2.0, 1e-12);
    CHECK_NEAR(result.input_current, 1.0, 1e-12);
    CHECK_NEAR(result.input_power, 24.0, 1e-12);
    CHECK_NEAR(result.output_power, 24.0, 1e-12);

    result = buck.evaluate(0.0, 24.0, 12.0, 0.25, true);
    CHECK(!result.continuous_conduction);
    CHECK_NEAR(result.inductor_current, 0.0, 1e-12);
    result = buck.evaluate(-1.0, 24.0, 12.0, 0.5, true);
    CHECK_NEAR(result.inductor_current, 0.0, 1e-12);

    parameters.topology = DcDcTopology::Boost;
    DcDcConverterModel boost(parameters);
    result = boost.evaluate(2.0, 12.0, 24.0, 0.5, true);
    CHECK_NEAR(boost.current_derivative(2.0, 12.0, 24.0, 0.5, true), 0.0,
               1e-12);
    CHECK_NEAR(result.input_current, 2.0, 1e-12);
    CHECK_NEAR(result.output_current, 1.0, 1e-12);
    CHECK_NEAR(result.input_power - result.output_power, 0.0, 1e-12);

    parameters.topology = DcDcTopology::BuckBoost;
    DcDcConverterModel buck_boost(parameters);
    result = buck_boost.evaluate(2.0, 12.0, 12.0, 0.5, true);
    CHECK_NEAR(buck_boost.current_derivative(2.0, 12.0, 12.0, 0.5, true),
               0.0, 1e-12);
    CHECK_NEAR(result.input_current, 1.0, 1e-12);
    CHECK_NEAR(result.output_current, 1.0, 1e-12);
    CHECK_NEAR(result.input_power - result.output_power, 0.0, 1e-12);
}

TEST(dc_dc_losses_and_energy_balance) {
    DcDcParameters parameters;
    parameters.topology = DcDcTopology::Buck;
    parameters.mode = DcDcMode::Averaged;
    parameters.inductance = 1.0e-3;
    parameters.inductor_resistance = 0.1;
    parameters.switch_device = reference_mosfet();
    parameters.freewheel_device = reference_diode();
    parameters.switching.frequency_hz = 20'000.0;
    parameters.synchronous = false;
    DcDcConverterModel model(parameters);
    const double current = 2.0;
    const double derivative =
        model.current_derivative(current, 24.0, 12.0, 0.5, true);
    const DcDcResult result = model.evaluate(current, 24.0, 12.0, 0.5, true);
    const double inductor_rate = parameters.inductance * current * derivative;
    CHECK_NEAR(result.input_power - result.output_power,
               result.conduction_loss + result.switching_loss +
                   inductor_rate,
               1e-9);
    CHECK(result.conduction_loss > 0.0);
    CHECK(result.switching_loss > 0.0);
}

TEST(h_bridge_averaged_four_quadrants_and_dead_time) {
    BridgeParameters parameters =
        ideal_bridge(BridgeMode::Averaged, BridgeModulation::Unipolar);
    HBridgeModel bridge(parameters);
    BridgeResult result = bridge.evaluate(0.0, 24.0, 1.0, 0.75, true);
    CHECK_NEAR(result.output_voltage, 12.0, 1e-12);
    CHECK_NEAR(result.bus_current, 0.5, 1e-12);
    CHECK_NEAR(result.input_power, 12.0, 1e-12);
    CHECK_NEAR(result.output_power, 12.0, 1e-12);

    result = bridge.evaluate(0.0, 24.0, 1.0, 0.25, true);
    CHECK_NEAR(result.output_voltage, -12.0, 1e-12);
    CHECK_NEAR(result.bus_current, -0.5, 1e-12);
    CHECK_NEAR(result.input_power, -12.0, 1e-12);

    // Current inversion: positive voltage with negative current returns energy.
    result = bridge.evaluate(0.0, 24.0, -1.0, 0.75, true);
    CHECK_NEAR(result.output_voltage, 12.0, 1e-12);
    CHECK_NEAR(result.bus_current, -0.5, 1e-12);
    CHECK_NEAR(result.input_power, -12.0, 1e-12);

    result = bridge.evaluate(0.0, 24.0, 1.0, 0.75, false);
    CHECK(result.freewheeling);
    // All gates off: the ideal diode path returns the load current to the
    // bus, so the terminal voltage is -Vbus and the bus current is -I.
    CHECK_NEAR(result.output_voltage, -24.0, 1e-12);
    CHECK_NEAR(result.bus_current, -1.0, 1e-12);

    parameters.switching.dead_time_s = 1.0e-6;
    HBridgeModel dead_time_bridge(parameters);
    result = dead_time_bridge.evaluate(0.0, 24.0, 1.0, 0.75, true);
    CHECK_NEAR(result.output_voltage, 11.52, 1e-9);
}

TEST(h_bridge_losses_and_explicit_pwm) {
    BridgeParameters parameters =
        ideal_bridge(BridgeMode::Averaged, BridgeModulation::Unipolar);
    parameters.switch_device = reference_mosfet();
    parameters.diode_device = reference_diode();
    HBridgeModel bridge(parameters);
    BridgeResult result = bridge.evaluate(0.0, 24.0, 2.0, 0.75, true);
    CHECK(result.conduction_loss > 0.0);
    CHECK(result.switching_loss > 0.0);
    CHECK_NEAR(result.input_power - result.output_power,
               result.conduction_loss + result.switching_loss, 1e-9);

    parameters = ideal_bridge(BridgeMode::Explicit,
                              BridgeModulation::Unipolar);
    HBridgeModel explicit_bridge(parameters);
    const double average = average_over_period(
        20'000.0, 50.0e-6,
        [&](double t) {
            return explicit_bridge.evaluate(t, 24.0, 1.0, 0.75, true)
                .output_voltage;
        });
    CHECK_NEAR(average, 12.0, 0.6);

    parameters.switching.dead_time_s = 1.0e-6;
    HBridgeModel explicit_dead(parameters);
    const double dead_average = average_over_period(
        20'000.0, 50.0e-6,
        [&](double t) {
            return explicit_dead.evaluate(t, 24.0, 1.0, 0.75, true)
                .output_voltage;
        });
    CHECK(dead_average < average);
}

TEST(inverter_averaged_spwm_svpwm_and_dead_time) {
    InverterParameters parameters =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    ThreePhaseInverterModel inverter(parameters);
    const double currents[3] = {1.0, -0.5, -0.5};
    InverterResult result =
        inverter.evaluate(0.0, 24.0, currents, 0.8, 0.0, true);
    CHECK_NEAR(result.phase_voltage[0], 9.6, 1e-9);
    CHECK_NEAR(result.phase_voltage[1], -4.8, 1e-9);
    CHECK_NEAR(result.phase_voltage[2], -4.8, 1e-9);
    CHECK_NEAR(result.line_voltage_ab, 14.4, 1e-9);
    CHECK_NEAR(result.bus_current, 0.6, 1e-9);
    CHECK_NEAR(result.input_power, 14.4, 1e-9);
    CHECK_NEAR(result.output_power, 14.4, 1e-9);

    parameters.modulation = PwmModulation::SpaceVector;
    ThreePhaseInverterModel svpwm(parameters);
    result = svpwm.evaluate(0.0, 24.0, currents, 1.0, 0.0, true);
    CHECK_NEAR(result.phase_voltage[0], 12.0, 1e-9);
    CHECK_NEAR(result.phase_voltage[1], -6.0, 1e-9);
    CHECK_NEAR(result.line_voltage_ab, 18.0, 1e-9);
    CHECK_NEAR(result.input_power, 18.0, 1e-9);

    parameters = ideal_inverter(BridgeMode::Averaged,
                                PwmModulation::Sinusoidal);
    parameters.switching.dead_time_s = 1.0e-6;
    ThreePhaseInverterModel dead(parameters);
    result = dead.evaluate(0.0, 24.0, currents, 0.8, 0.0, true);
    CHECK_NEAR(result.phase_voltage[0], 8.96, 1e-9);
    CHECK_NEAR(result.phase_voltage[1], -4.48, 1e-9);
}

TEST(inverter_explicit_phase_sequence_and_energy) {
    InverterParameters parameters =
        ideal_inverter(BridgeMode::Explicit, PwmModulation::Sinusoidal);
    ThreePhaseInverterModel inverter(parameters);
    const double currents[3] = {1.0, -0.5, -0.5};
    const double average_a = average_over_period(
        20'000.0, 50.0e-6, [&](double t) {
            return inverter.evaluate(t, 24.0, currents, 0.8, 0.0, true)
                .phase_voltage[0];
        });
    const double average_b = average_over_period(
        20'000.0, 50.0e-6, [&](double t) {
            return inverter.evaluate(t, 24.0, currents, 0.8, 0.0, true)
                .phase_voltage[1];
        });
    CHECK_NEAR(average_a, 9.6, 0.6);
    CHECK_NEAR(average_b, -4.8, 0.6);

    const double rotated_a = average_over_period(
        20'000.0, 50.0e-6, [&](double t) {
            return inverter
                .evaluate(t, 24.0, currents, 0.8, -2.0 * kPi / 3.0, true)
                .phase_voltage[0];
        });
    const double rotated_c = average_over_period(
        20'000.0, 50.0e-6, [&](double t) {
            return inverter
                .evaluate(t, 24.0, currents, 0.8, -2.0 * kPi / 3.0, true)
                .phase_voltage[2];
        });
    CHECK(rotated_a < 0.0);
    CHECK(rotated_c > 0.0);
    InverterResult result =
        inverter.evaluate(0.0, 24.0, currents, 0.8, -2.0 * kPi / 3.0, true);
    CHECK_NEAR(result.input_power - result.output_power,
               result.conduction_loss + result.switching_loss, 1e-9);
}

TEST(explicit_pwm_converges_with_step) {
    BridgeParameters parameters =
        ideal_bridge(BridgeMode::Explicit, BridgeModulation::Unipolar);
    auto bridge = std::make_shared<HBridgeModel>(parameters);
    auto run = [&](sim::TimeNs step_ns, int steps) {
        sim::SimulationEngine engine({0, step_ns, 40}, bridge);
        engine.set_input(0, 24.0);
        engine.set_input(1, 1.0);
        engine.set_input(2, 0.75);
        engine.set_input(3, 1.0);
        engine.start();
        double sum = 0.0;
        for (int i = 0; i < steps; ++i) {
            engine.step();
            sum += engine.outputs()[0];
        }
        return sum / static_cast<double>(steps);
    };
    const double coarse = run(1'000, 50);  // 1 us, 50 us window
    const double fine = run(500, 100);     // 0.5 us
    CHECK_NEAR(fine, 12.0, 0.5);
    CHECK(std::abs(fine - coarse) < 0.5);
}

TEST(braking_modes_and_overvoltage) {
    BrakingParameters parameters;
    parameters.mode = BrakeMode::DynamicResistor;
    parameters.resistance = 10.0;
    parameters.max_bus_voltage = 25.0;
    BrakingModel brake(parameters);
    BrakingResult result = brake.evaluate(24.0, true);
    CHECK_NEAR(result.bus_current, 2.4, 1e-12);
    CHECK_NEAR(result.resistor_power, 57.6, 1e-9);
    CHECK_NEAR(result.dissipated_power, 57.6, 1e-9);
    CHECK(!result.overvoltage);
    result = brake.evaluate(26.0, true);
    CHECK(result.overvoltage);

    parameters.mode = BrakeMode::Chopper;
    parameters.chopper_on_voltage = 20.0;
    parameters.chopper_full_on_voltage = 24.0;
    BrakingModel chopper(parameters);
    result = chopper.evaluate(22.0, true);
    CHECK_NEAR(result.duty, 0.5, 1e-12);
    CHECK_NEAR(result.resistor_power, 24.2, 1e-9);
    CHECK_NEAR(result.bus_current, 1.1, 1e-9);

    parameters.mode = BrakeMode::Regenerative;
    BrakingModel regenerative(parameters);
    result = regenerative.evaluate(24.0, true);
    CHECK_NEAR(result.bus_current, 0.0, 1e-12);
    CHECK(result.regenerative_path);
}

TEST(fault_schedule_and_leg_states) {
    FaultSchedule schedule({
        {FaultType::OpenSwitch, 0, 0.01, 0.01, 0.0},
        {FaultType::ShortedSwitch, 1, 0.02, 0.0, 0.0},
        {FaultType::PowerLoss, 0, 0.03, 0.0, 0.0},
    });
    FaultState state = schedule.state_at(0.005);
    CHECK(state.open_switches == 0u);
    state = schedule.state_at(0.015);
    CHECK((state.open_switches & 1u) != 0u);
    CHECK(state.leg(0).open_high_switch);
    CHECK(!state.leg(0).open_low_switch);
    state = schedule.state_at(0.025);
    CHECK((state.shorted_switches & 2u) != 0u);
    CHECK(state.leg(0).shorted_low_switch);
    state = schedule.state_at(0.035);
    CHECK(state.power_loss);

    LegFaultState fault;
    fault.shorted_high_switch = true;
    fault.shorted_low_switch = true;
    LegGates gates;
    const LegResult leg = evaluate_leg(gates, 1.0, 24.0, fault);
    CHECK(leg.shoot_through);

    LegFaultState open_diode;
    open_diode.open_high_diode = true;
    LegGates off;
    const LegResult blocked = evaluate_leg(off, -1.0, 24.0, open_diode);
    CHECK(blocked.open_circuit);
}

TEST(explicit_gate_extremes_keep_the_active_device_on) {
    SwitchingParameters switching;
    switching.frequency_hz = 20'000.0;
    switching.dead_time_s = 0.0;

    const LegGates at_zero = leg_gates(0.0, 0.0, switching);
    CHECK(!at_zero.high);
    CHECK(at_zero.low);

    const LegGates at_one_peak = leg_gates(1.0, 1.0, switching);
    CHECK(at_one_peak.high);
    CHECK(!at_one_peak.low);

    // With zero dead time the carrier boundary belongs to the low device;
    // the high device is already off, so there is no shoot-through.
    const LegGates mid_boundary = leg_gates(0.5, 0.5, switching);
    CHECK(!mid_boundary.high);
    CHECK(mid_boundary.low);

    switching.dead_time_s = 1.0e-6;  // 2 % of a 20 kHz period
    const LegGates blanking = leg_gates(0.5, 0.5, switching);
    CHECK(!blanking.high);
    CHECK(!blanking.low);
}

TEST(switching_resolution_validation) {
    SwitchingParameters switching;
    switching.frequency_hz = 20'000.0;
    switching.minimum_samples_per_period = 20;
    switching.validate_step(1.0e-6);
    CHECK_THROWS_AS(switching.validate_step(100.0e-6), std::invalid_argument);

    switching.dead_time_s = 1.0e-6;
    switching.validate_step(0.5e-6);
    CHECK_THROWS_AS(switching.validate_step(2.0e-6), std::invalid_argument);
}

TEST(dc_drive_integration_with_b7_motor) {
    auto motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
    DcDriveConfig config;
    config.motor = motor;
    config.source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.bridge =
        ideal_bridge(BridgeMode::Averaged, BridgeModulation::Unipolar);
    config.bridge.switch_device = reference_mosfet();
    config.bridge.diode_device = reference_diode();
    config.overcurrent_threshold = 10.0;
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<DcMotorDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 21}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.5);
    engine.set_input(2, 1.0);
    engine.set_input(3, 1.0);
    engine.set_input(4, 0.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 1.0);
    engine.set_input(7, 0.0);
    engine.start();
    engine.advance(10'000'000);
    const auto schema = drive->schema();
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t current =
        find_output(schema, "motor_armature_current");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK_NEAR(engine.outputs()[bus], 24.0, 0.5);
    CHECK_NEAR(engine.outputs()[speed], 0.0, 5.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-6);

    engine.set_input(1, 0.8);
    engine.advance(100'000'000);
    CHECK(engine.outputs()[speed] > 50.0);
    CHECK(engine.outputs()[current] > 0.1);
    CHECK(engine.outputs()[bus] > 15.0);
    CHECK(engine.outputs()[bus] < 26.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-2);
}

TEST(three_phase_bldc_drive) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    auto motor = std::make_shared<BldcMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::DcDirect;
    config.dc_source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_mosfet();
    config.inverter.diode_device = reference_diode();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 20.0;
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 22}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.3);
    engine.set_input(2, 0.0);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 0.0);
    engine.set_input(7, 1.0);
    const auto schema = drive->schema();
    const std::size_t angle_index = find_state(schema, "rotor_angle");
    const int pole_pairs = p.pole_pairs;
    engine.set_state(angle_index, 0.2);
    engine.add_periodic_task(
        "commutation", 2'000, 0, 0,
        [angle_index, pole_pairs](sim::SimulationEngine& e) {
            e.set_input(2, static_cast<double>(pole_pairs) *
                                e.state()[angle_index]);
        });
    engine.start();
    engine.advance(50'000'000);
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t phase_a = find_output(schema, "motor_phase_a_current");
    const std::size_t torque =
        find_output(schema, "motor_electromagnetic_torque");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(engine.outputs()[bus] > 15.0);
    CHECK(engine.outputs()[bus] < 26.0);
    CHECK(std::abs(engine.outputs()[phase_a]) > 0.1);
    CHECK(std::abs(engine.outputs()[torque]) > 1.0e-3);
    CHECK(std::abs(engine.outputs()[speed]) > 1.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-2);
}

TEST(three_phase_pmsm_drive) {
    PmsmParameters p;
    p.variant = PmsmVariant::SurfaceMounted;
    p.stator_resistance = 0.5;
    p.d_inductance = 0.002;
    p.q_inductance = 0.002;
    p.permanent_magnet_flux = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = three_node_thermal();
    auto motor = std::make_shared<PmsmMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::DcDirect;
    config.dc_source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_mosfet();
    config.inverter.diode_device = reference_diode();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 20.0;
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 23}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.3);
    engine.set_input(2, -kPi / 2.0);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 0.0);
    engine.set_input(7, 1.0);
    engine.start();
    engine.advance(20'000'000);
    const auto schema = drive->schema();
    const std::size_t q_current = find_output(schema, "motor_q_current");
    const std::size_t torque =
        find_output(schema, "motor_electromagnetic_torque");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(std::abs(engine.outputs()[q_current]) > 0.1);
    CHECK(engine.outputs()[torque] > 1.0e-3);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-2);
}

TEST(induction_drive_with_ac_rectifier) {
    InductionParameters p;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.08;
    p.magnetizing_inductance = 0.075;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    auto motor = std::make_shared<InductionMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::AcRectifier;
    config.ac_source.phases = AcSourcePhases::ThreePhase;
    config.ac_source.peak_voltage = 60.0;
    config.ac_source.frequency_hz = 50.0;
    config.ac_source.series_resistance = 0.5;
    config.rectifier.topology = RectifierTopology::ThreePhaseSixPulse;
    config.rectifier.mode = RectifierMode::Averaged;
    config.rectifier.diode = reference_diode();
    config.rectifier.source_peak_voltage = 60.0;
    config.rectifier.source_frequency_hz = 50.0;
    config.rectifier.source_resistance = 0.5;
    config.rectifier.bus_capacitance = 1.0e-3;
    config.link = dc_link(1.0e-3, 0.01, 60.0);
    config.link.overvoltage_threshold = 200.0;
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_mosfet();
    config.inverter.diode_device = reference_diode();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 50.0;
    config.simulation_step_s = 10.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 10'000, 24}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.8);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 0.0);
    engine.set_input(7, 1.0);
    engine.set_input(8, 0.0);
    engine.set_input(9, kTwoPi * 50.0);
    engine.set_input(10, 0.0);
    engine.add_periodic_task(
        "angle", 10'000, 0, 0, [](sim::SimulationEngine& e) {
            e.set_input(2, kTwoPi * 50.0 * e.time_s());
        });
    engine.start();
    engine.advance(100'000'000);
    const auto schema = drive->schema();
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t rectifier_current =
        find_output(schema, "rectifier_current");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(engine.outputs()[bus] > 20.0);
    CHECK(engine.outputs()[rectifier_current] > 0.0);
    CHECK(std::abs(engine.outputs()[speed]) > 1.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-1);
}

TEST(synchronous_drive_with_ac_rectifier) {
    SynchronousParameters p;
    p.stator_resistance = 0.5;
    p.d_inductance = 0.02;
    p.q_inductance = 0.02;
    p.field_inductance = 0.04;
    p.magnetizing_inductance = 0.018;
    p.field_resistance = 2.0;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    auto motor = std::make_shared<SynchronousMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::AcRectifier;
    config.ac_source.phases = AcSourcePhases::ThreePhase;
    config.ac_source.peak_voltage = 60.0;
    config.ac_source.frequency_hz = 50.0;
    config.ac_source.series_resistance = 0.5;
    config.rectifier.topology = RectifierTopology::ThreePhaseSixPulse;
    config.rectifier.mode = RectifierMode::Averaged;
    config.rectifier.diode = reference_diode();
    config.rectifier.source_peak_voltage = 60.0;
    config.rectifier.source_frequency_hz = 50.0;
    config.rectifier.source_resistance = 0.5;
    config.rectifier.bus_capacitance = 1.0e-3;
    config.link = dc_link(1.0e-3, 0.01, 60.0);
    config.link.overvoltage_threshold = 200.0;
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_mosfet();
    config.inverter.diode_device = reference_diode();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 50.0;
    config.simulation_step_s = 10.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 10'000, 25}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.5);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 0.0);
    engine.set_input(7, 1.0);
    engine.set_input(8, 10.0);
    engine.set_input(10, kTwoPi * 50.0);
    // The synchronous model is expressed in the rotor reference frame; the
    // applied voltage must follow the rotor electrical angle, not an
    // independent stator angle, or the machine is not synchronised.
    engine.add_periodic_task(
        "angle", 10'000, 0, 0, [pole_pairs = p.pole_pairs](
                                   sim::SimulationEngine& e) {
            const double rotor_speed = e.state()[4];
            const double rotor_angle = e.state()[5];
            e.set_input(10, pole_pairs * rotor_speed);
            e.set_input(2, pole_pairs * rotor_angle + 0.4);
        });
    engine.start();
    engine.advance(100'000'000);
    const auto schema = drive->schema();
    const std::size_t field = find_output(schema, "motor_field_current");
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(engine.outputs()[field] > 1.0);
    CHECK(engine.outputs()[bus] > 20.0);
    CHECK(std::abs(engine.outputs()[speed]) > 1.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-1);
}

TEST(stepper_drive_with_multiphase_bridge) {
    StepperParameters p;
    p.variant = StepperVariant::Hybrid;
    p.phase_count = 2;
    p.rotor_teeth = 50;
    p.phase_resistance = 1.0;
    p.inductance_base = 0.01;
    p.inductance_amplitude = 0.005;
    p.magnet_flux = 0.001;
    p.detent_torque = 0.01;
    p.mechanical = mechanical(1.0e-5, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    auto motor = std::make_shared<StepperMotorModel>(p);

    MultiPhaseDriveConfig config;
    config.motor = motor;
    config.source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.bridge.phase_count = 2;
    config.bridge.full_bridge = true;
    config.bridge.mode = BridgeMode::Averaged;
    config.bridge.modulation = BridgeModulation::Unipolar;
    config.bridge.switch_device = reference_ideal_switch();
    config.bridge.diode_device = reference_ideal_switch();
    config.overcurrent_threshold = 20.0;
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<MultiPhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 26}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 1.0);
    engine.set_input(2, 1.0);
    engine.set_input(3, 0.0);
    engine.set_input(4, 0.0);
    engine.set_input(5, 1.0);
    engine.set_input(6, 0.75);
    engine.set_input(7, 0.25);
    engine.start();
    engine.advance(20'000'000);
    const auto schema = drive->schema();
    const std::size_t phase_1 =
        find_output(schema, "motor_phase_1_current");
    const std::size_t torque =
        find_output(schema, "motor_electromagnetic_torque");
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(std::abs(engine.outputs()[phase_1]) > 0.01);
    CHECK(std::abs(engine.outputs()[torque]) > 1.0e-6);
    CHECK(engine.outputs()[bus] > 15.0);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-2);
}

TEST(srm_drive_with_multiphase_bridge) {
    SrmParameters p;
    p.phase_count = 3;
    p.rotor_teeth = 6;
    p.phase_resistance = 0.5;
    p.flux_map = std::make_shared<AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    auto motor = std::make_shared<SrmMotorModel>(p);

    MultiPhaseDriveConfig config;
    config.motor = motor;
    config.source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.bridge.phase_count = 3;
    config.bridge.full_bridge = false;
    config.bridge.mode = BridgeMode::Averaged;
    config.bridge.switch_device = reference_ideal_switch();
    config.bridge.diode_device = reference_ideal_switch();
    config.overcurrent_threshold = 20.0;
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<MultiPhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 27}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 1.0);
    engine.set_input(2, 1.0);
    engine.set_input(3, 0.0);
    engine.set_input(4, 0.0);
    engine.set_input(5, 1.0);
    engine.set_input(6, 0.5);
    engine.set_input(7, 0.5);
    engine.set_input(8, 0.5);
    engine.start();
    engine.advance(20'000'000);
    const auto schema = drive->schema();
    const std::size_t phase_1 =
        find_output(schema, "motor_phase_1_current");
    const std::size_t torque =
        find_output(schema, "motor_electromagnetic_torque");
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(std::abs(engine.outputs()[phase_1]) > 0.01);
    CHECK(std::isfinite(engine.outputs()[torque]));
    CHECK(engine.outputs()[bus] > 15.0);
    CHECK(std::abs(engine.outputs()[residual]) < 5.0e-2);
}

TEST(faults_in_dc_drive_and_power_loss) {
    auto motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
    DcDriveConfig config;
    config.motor = motor;
    config.source = dc_source(24.0, 0.05);
    config.link = dc_link(1.0e-3, 0.01, 24.0);
    config.bridge =
        ideal_bridge(BridgeMode::Averaged, BridgeModulation::Unipolar);
    config.bridge.switch_device = reference_mosfet();
    config.bridge.diode_device = reference_diode();
    config.overcurrent_threshold = 10.0;
    config.faults = FaultSchedule({
        {FaultType::ShortedSwitch, 0, 0.02, 0.01, 0.0},
        {FaultType::ShortedSwitch, 1, 0.02, 0.01, 0.0},
    });
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<DcMotorDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 28}, drive);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.8);
    engine.set_input(2, 1.0);
    engine.set_input(3, 1.0);
    engine.set_input(6, 1.0);
    engine.start();
    engine.advance(25'000'000);
    const auto schema = drive->schema();
    const std::size_t shoot = find_output(schema, "shoot_through");
    CHECK(engine.outputs()[shoot] > 0.5);

    DcDriveConfig power_loss = config;
    power_loss.faults = FaultSchedule({
        {FaultType::PowerLoss, 0, 0.01, 0.0, 0.0},
    });
    auto loss_drive = std::make_shared<DcMotorDriveModel>(power_loss);
    sim::SimulationEngine loss_engine({0, 2'000, 29}, loss_drive);
    loss_engine.set_input(0, 0.0);
    loss_engine.set_input(1, 0.8);
    loss_engine.set_input(2, 1.0);
    loss_engine.set_input(3, 1.0);
    loss_engine.set_input(6, 1.0);
    loss_engine.start();
    loss_engine.advance(50'000'000);
    const std::size_t source_power =
        find_output(loss_drive->schema(), "source_power");
    const std::size_t bus = find_output(loss_drive->schema(), "bus_voltage");
    CHECK(std::abs(loss_engine.outputs()[source_power]) < 1.0e-6);
    CHECK(loss_engine.outputs()[bus] < 24.0);
}

TEST(three_phase_phase_loss_and_branch_short) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    auto motor = std::make_shared<BldcMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::DcDirect;
    config.dc_source = dc_source(24.0, 0.05);
    config.link = dc_link(470.0e-6, 0.01, 24.0);
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_mosfet();
    config.inverter.diode_device = reference_diode();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 20.0;
    config.faults = FaultSchedule({
        {FaultType::PhaseLoss, 0, 0.01, 0.0, 0.0},
        {FaultType::BranchShort, 1, 0.02, 0.0, 0.1},
    });
    config.simulation_step_s = 2.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 2'000, 30}, drive);
    engine.set_input(1, 0.3);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(7, 1.0);
    engine.start();
    engine.advance(30'000'000);
    const auto schema = drive->schema();
    const std::size_t open = find_output(schema, "phase_open_circuit");
    const std::size_t branch = find_output(schema, "branch_short");
    CHECK(engine.outputs()[open] > 0.5);
    CHECK(engine.outputs()[branch] > 0.5);
}

TEST(regenerative_link_chopper_absorbs_energy) {
    DcLinkParameters link_parameters;
    link_parameters.cell_capacitance = 1.0e-3;
    link_parameters.cell_esr = 0.01;
    link_parameters.bleed_resistance = kInfiniteCurrent;
    link_parameters.initial_voltage = 24.0;
    link_parameters.overvoltage_threshold = 40.0;
    link_parameters.undervoltage_threshold = 1.0;
    DcLinkModel link(link_parameters);

    BrakingParameters braking;
    braking.mode = BrakeMode::Chopper;
    braking.resistance = 10.0;
    braking.chopper_on_voltage = 26.0;
    braking.chopper_full_on_voltage = 30.0;
    braking.max_bus_voltage = 35.0;
    braking.switching.frequency_hz = 20'000.0;
    braking.switch_device = reference_ideal_switch();
    BrakingModel brake(braking);

    double voltage = 24.0;
    double dissipated = 0.0;
    const double step = 100.0e-6;
    for (int i = 0; i < 2000; ++i) {
        const BrakingResult brake_result = brake.evaluate(voltage, true);
        const double load_current = -2.0 + brake_result.bus_current;
        const DcLinkResult link_result =
            link.evaluate(voltage, 0.0, load_current, false);
        voltage += step * link_result.capacitor_current /
                   link_parameters.capacitance();
        dissipated += step * brake_result.dissipated_power;
    }
    CHECK(voltage > 26.0);
    CHECK(voltage < 40.0);
    CHECK(dissipated > 0.0);
    const BrakingResult final = brake.evaluate(voltage, true);
    CHECK(final.active);
    CHECK(final.dissipated_power > 0.0);
}

TEST(three_phase_bldc_with_dcdc_front_end) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    auto motor = std::make_shared<BldcMotorModel>(p);

    ThreePhaseDriveConfig config;
    config.motor = motor;
    config.front_end = DriveFrontEnd::DcDc;
    config.dc_source = dc_source(24.0, 0.05);
    config.link = dc_link(1.0e-3, 0.01, 12.0);
    config.link.overvoltage_threshold = 40.0;
    config.dc_dc.topology = DcDcTopology::Buck;
    config.dc_dc.mode = DcDcMode::Averaged;
    config.dc_dc.inductance = 1.0e-3;
    config.dc_dc.inductor_resistance = 0.1;
    config.dc_dc.switch_device = reference_ideal_switch();
    config.dc_dc.freewheel_device = reference_ideal_switch();
    config.dc_dc.switching.frequency_hz = 20'000.0;
    config.dc_dc.synchronous = false;
    config.inverter =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    config.inverter.switch_device = reference_ideal_switch();
    config.inverter.diode_device = reference_ideal_switch();
    config.motor_pole_pairs = p.pole_pairs;
    config.overcurrent_threshold = 20.0;
    config.simulation_step_s = 5.0e-6;
    auto drive = std::make_shared<ThreePhaseDriveModel>(config);
    sim::SimulationEngine engine({0, 5'000, 33}, drive);
    const auto schema = drive->schema();
    const std::size_t angle_index = find_state(schema, "rotor_angle");
    const int pole_pairs = p.pole_pairs;
    engine.set_state(angle_index, 0.2);
    engine.add_periodic_task(
        "commutation", 5'000, 0, 0,
        [angle_index, pole_pairs](sim::SimulationEngine& e) {
            e.set_input(2, static_cast<double>(pole_pairs) *
                                e.state()[angle_index]);
        });
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.3);
    engine.set_input(3, 1.0);
    engine.set_input(4, 1.0);
    engine.set_input(5, 0.0);
    engine.set_input(6, 0.0);
    engine.set_input(7, 1.0);
    engine.set_input(13, 0.5);
    engine.start();
    engine.advance(50'000'000);
    const std::size_t bus = find_output(schema, "bus_voltage");
    const std::size_t speed = find_output(schema, "motor_rotor_speed");
    const std::size_t residual =
        find_output(schema, "energy_residual_rate");
    CHECK(engine.outputs()[bus] > 8.0);
    CHECK(engine.outputs()[bus] < 14.0);
    CHECK(std::abs(engine.outputs()[speed]) > 0.1);
    CHECK(std::abs(engine.outputs()[residual]) < 1.0e-1);
}

TEST(drive_determinism_is_bit_exact) {
    auto make_drive = [] {
        auto motor = std::make_shared<DcMotorModel>(dc_pm_parameters());
        DcDriveConfig config;
        config.motor = motor;
        config.source = dc_source(24.0, 0.05);
        config.link = dc_link(470.0e-6, 0.01, 24.0);
        config.bridge =
            ideal_bridge(BridgeMode::Averaged, BridgeModulation::Unipolar);
        config.bridge.switch_device = reference_mosfet();
        config.bridge.diode_device = reference_diode();
        config.overcurrent_threshold = 10.0;
        config.simulation_step_s = 2.0e-6;
        return std::make_shared<DcMotorDriveModel>(config);
    };
    auto drive_a = make_drive();
    auto drive_b = make_drive();
    sim::SimulationEngine engine_a({0, 2'000, 31}, drive_a);
    sim::SimulationEngine engine_b({0, 2'000, 31}, drive_b);
    for (sim::SimulationEngine* engine : {&engine_a, &engine_b}) {
        engine->set_input(1, 0.8);
        engine->set_input(2, 1.0);
        engine->set_input(3, 1.0);
        engine->set_input(6, 1.0);
        engine->start();
    }
    engine_a.advance(20'000'000);
    engine_b.advance(20'000'000);
    CHECK(engine_a.capture().sha256 == engine_b.capture().sha256);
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

TEST(dc_dc_buck_freewheel_blocks_input_voltage) {
    DcDcParameters parameters;
    parameters.topology = DcDcTopology::Buck;
    parameters.mode = DcDcMode::Averaged;
    parameters.inductance = 1.0e-3;
    parameters.switch_device = reference_mosfet();
    parameters.freewheel_device = reference_diode();
    parameters.freewheel_device.reverse_recovery_charge = 100.0e-9;
    parameters.switching.frequency_hz = 100'000.0;
    parameters.synchronous = false;
    DcDcConverterModel model(parameters);
    const DcDcResult result = model.evaluate(2.0, 48.0, 12.0, 0.25, true);
    // MOSFET overlap 0.24 W + diode Qrr at Vin (48 V) 0.48 W = 0.72 W.
    CHECK_NEAR(result.switching_loss, 0.72, 1e-9);
}

TEST(h_bridge_bipolar_dead_time_uses_differential_leg_current) {
    BridgeParameters parameters =
        ideal_bridge(BridgeMode::Explicit, BridgeModulation::Bipolar);
    parameters.switching.dead_time_s = 2.0e-6;
    parameters.diode_device = reference_diode();
    HBridgeModel bridge(parameters);
    const double average = average_over_period(
        20'000.0, 50.0e-6,
        [&](double t) {
            return bridge.evaluate(t, 24.0, 2.0, 0.5, true).output_voltage;
        });
    // Leg B carries -I_load; with ideal switches and 0.7 V diodes the
    // blanking intervals return -Vbus-2Vd instead of zero.
    CHECK_NEAR(average, -2.0352, 1e-3);
}

TEST(inverter_disabled_freewheel_balances_neutral_and_bus) {
    InverterParameters parameters =
        ideal_inverter(BridgeMode::Averaged, PwmModulation::Sinusoidal);
    parameters.diode_device = reference_diode();
    ThreePhaseInverterModel inverter(parameters);
    const double currents[3] = {1.0, -0.5, -0.5};
    const InverterResult result =
        inverter.evaluate(0.0, 24.0, currents, 0.0, 0.0, false);
    CHECK_NEAR(result.phase_voltage[0] + result.phase_voltage[1] +
                   result.phase_voltage[2],
               0.0, 1e-12);
    CHECK_NEAR(result.bus_current, -1.0, 1e-12);
    CHECK_NEAR(result.input_power - result.output_power,
               result.conduction_loss, 1e-12);
}
