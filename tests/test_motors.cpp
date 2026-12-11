#include "controlcore/motors/common/transforms.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/motors/pmsm/pmsm_motor.hpp"
#include "controlcore/motors/induction/induction_motor.hpp"
#include "controlcore/motors/synchronous/synchronous_motor.hpp"
#include "controlcore/motors/stepper/stepper_motor.hpp"
#include "controlcore/motors/srm/srm_motor.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace controlcore::motors;
namespace sim = controlcore::sim;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase { std::string name; std::function<void()> fn; };
std::vector<TestCase>& registry() { static std::vector<TestCase> tests; return tests; }
struct Registrar { Registrar(const char* n, std::function<void()> f) { registry().push_back({n, std::move(f)}); } };

#define TEST(name) void name(); static Registrar registrar_##name(#name, name); void name()
#define CHECK(cond) do { ++g_checks; if (!(cond)) { std::cerr << "CHECK failed: " #cond " at line " << __LINE__ << "\n"; ++g_failures; } } while (false)
#define CHECK_NEAR(a, e, t) do { ++g_checks; const double av_ = (a); const double ev_ = (e); if (std::abs(av_ - ev_) > (t)) { std::cerr << "CHECK_NEAR failed: " #a " = " << av_ << " expected " << ev_ << " +/- " << (t) << " at line " << __LINE__ << "\n"; ++g_failures; } } while (false)
#define CHECK_THROWS_AS(expr, ex) do { ++g_checks; bool ok_ = false; try { (void)(expr); } catch (const ex&) { ok_ = true; } catch (...) {} if (!ok_) { std::cerr << "expected " #ex " from " #expr " at line " << __LINE__ << "\n"; ++g_failures; } } while (false)

MechanicalParameters mechanical(double inertia, double viscous, double dry,
                                double constant_load) {
    MechanicalParameters m;
    m.rotor_inertia = inertia;
    m.viscous_friction = viscous;
    m.dry_friction = dry;
    m.constant_load_torque = constant_load;
    m.stiction_epsilon = 1.0e-3;
    return m;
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

template <typename Model>
std::vector<double> outputs_of(const Model& model, const sim::State& state,
                               const sim::Inputs& inputs) {
    std::vector<double> outputs(model.schema().outputs.size(), 0.0);
    model.outputs(0.0, state, inputs, outputs);
    return outputs;
}

template <typename Model>
sim::State initial_state(const Model& model, const sim::Inputs& inputs = {}) {
    sim::State state;
    sim::Inputs in = inputs;
    model.initialize(state, in);
    return state;
}

}  // namespace

TEST(transforms_are_consistent) {
    const Dq dq = abc_to_dq(1.0, -0.5, -0.5, 0.0);
    CHECK_NEAR(dq.d, 1.0, 1e-12);
    CHECK_NEAR(dq.q, 0.0, 1e-12);
    double a = 0.0, b = 0.0, c = 0.0;
    dq_to_abc(1.0, 0.0, 0.0, a, b, c);
    CHECK_NEAR(a, 1.0, 1e-12);
    CHECK_NEAR(b, -0.5, 1e-12);
    CHECK_NEAR(c, -0.5, 1e-12);
    for (int k = 0; k < 64; ++k) {
        const double theta = kTwoPi * k / 64.0;
        double fa, fb, fc;
        bldc_waveforms(theta, fa, fb, fc);
        CHECK_NEAR(fa + fb + fc, 0.0, 1e-12);
    }
    // D-03: 120-degree flats with continuous 60-degree transitions.
    CHECK_NEAR(trapezoid_wave(0.0), 0.0, 1e-12);
    CHECK_NEAR(trapezoid_wave(kPi / 3.0), 1.0, 1e-12);
    CHECK_NEAR(trapezoid_wave(kPi), 0.0, 1e-9);
    CHECK_NEAR(trapezoid_wave(4.0 * kPi / 3.0), -1.0, 1e-12);
}

TEST(mechanical_and_thermal_common_models) {
    MechanicalParameters m = mechanical(1.0, 0.1, 0.2, 2.0);
    m.load_inertia = 3.0;
    m.gear_ratio = 2.0;
    CHECK_NEAR(m.equivalent_inertia(), 1.0 + 3.0 / 4.0, 1e-12);
    CHECK(m.resisting_torque(10.0, 0.0) > 0.0);
    double dw = 0.0, dt = 0.0;
    m.derivative(0.0, 1.0, 0.0, dw, dt);
    CHECK(dw < 0.0);
    CHECK_NEAR(dt, 1.0, 1e-12);

    ThermalParameters t = two_node_thermal();
    t.validate();
    const double temperatures[2] = {293.15, 293.15};
    const double losses[2] = {10.0, 0.0};
    double dT[2] = {0.0, 0.0};
    t.derivative(temperatures, losses, dT);
    CHECK(dT[0] > 0.0);
    CHECK(dT[1] >= 0.0);
}

TEST(mechanical_load_side_reference_and_energy_conservation) {
    MechanicalParameters m = mechanical(1.0, 0.0, 0.0, 0.0);
    m.gear_ratio = 2.0;
    m.constant_load_torque = 0.4;      // load shaft
    m.position_load_amplitude = 0.2;   // load shaft
    m.position_load_frequency = 1.0;
    m.linear_load_coefficient = 0.2;   // load speed
    m.external_torque = 0.1;           // motor shaft

    const double omega_motor = 10.0;
    const double theta_load = kPi / 2.0;
    const double load_part =
        0.4 + 0.2 * 5.0 + 0.2 * std::sin(theta_load);  // 1.6 N m at load
    const double expected = load_part / 2.0 + 0.1;
    CHECK_NEAR(m.resisting_torque(omega_motor, theta_load * 2.0), expected,
               1.0e-12);
    // Reflected load conserves power; the external torque acts on the motor.
    const double reflected = load_part / 2.0;
    CHECK_NEAR(reflected * omega_motor, load_part * (omega_motor / 2.0),
               1.0e-12);

    // Negative rotor speed reverses the resisting terms; the signed motor-side
    // external torque is not reflected.
    const double reverse = m.resisting_torque(-omega_motor, -theta_load * 2.0);
    CHECK_NEAR(reverse, -reflected + 0.1, 1.0e-12);

    m.external_torque = -0.5;
    CHECK_NEAR(m.resisting_torque(omega_motor, theta_load * 2.0),
               reflected - 0.5, 1.0e-12);
}

TEST(dc_reference_steady_state_and_energy_balance) {
    auto model = std::make_shared<DcMotorModel>(dc_pm_parameters());
    sim::SimulationEngine engine({0, sim::kDefaultStepNs, 11}, model);
    engine.state()[0] = 2.10;
    engine.state()[1] = 314.159;
    engine.inputs()[0] = 19.8;
    engine.start();
    engine.advance(100'000'000);
    CHECK_NEAR(engine.state()[1], 314.159, 0.5);
    CHECK_NEAR(engine.state()[0], 2.10, 0.05);
    const auto out = outputs_of(*model, engine.state(), engine.inputs());
    const double copper = 1.2 * engine.state()[0] * engine.state()[0];
    CHECK_NEAR(out[5] - out[6] - copper, 0.0, 0.15);
}

TEST(dc_blocked_rotor_and_reverse) {
    auto model = std::make_shared<DcMotorModel>(dc_pm_parameters());
    sim::SimulationEngine engine({0, sim::kDefaultStepNs, 12}, model);
    engine.inputs()[0] = 1.0;
    engine.start();
    engine.advance(5'000'000);
    CHECK(engine.state()[0] > 0.3);
    const auto out = outputs_of(*model, engine.state(), engine.inputs());
    CHECK(out[4] > 0.0);
    engine.inputs()[0] = -1.0;
    engine.advance(2'000'000);
    CHECK(engine.state()[0] < 0.5);
}

TEST(dc_excited_variants) {
    DcMotorParameters sep = dc_pm_parameters();
    sep.variant = DcVariant::SeparatelyExcited;
    sep.field_resistance = 24.0;
    sep.field_inductance = 0.2;
    sep.flux_reference_current = 0.5;
    sep.flux_saturation_current = 2.0;
    auto sep_model = std::make_shared<DcMotorModel>(sep);
    sim::SimulationEngine sep_engine({0, sim::kDefaultStepNs, 13}, sep_model);
    sep_engine.inputs()[1] = 12.0;
    sep_engine.start();
    sep_engine.advance(100'000'000);
    auto sep_out = outputs_of(*sep_model, sep_engine.state(), sep_engine.inputs());
    CHECK(sep_out[1] > 0.4);
    sep_engine.state()[0] = 0.5;  // armature current
    sep_engine.state()[2] = 0.0;  // rotor speed
    sep_engine.inputs()[0] = 1.0;
    sep_out = outputs_of(*sep_model, sep_engine.state(), sep_engine.inputs());
    CHECK(sep_out[4] > 0.0);

    DcMotorParameters shunt = dc_pm_parameters();
    shunt.variant = DcVariant::Shunt;
    shunt.field_resistance = 24.0;
    shunt.field_inductance = 0.2;
    shunt.flux_reference_current = 0.5;
    shunt.flux_saturation_current = 2.0;
    auto shunt_model = std::make_shared<DcMotorModel>(shunt);
    sim::SimulationEngine shunt_engine({0, sim::kDefaultStepNs, 14}, shunt_model);
    shunt_engine.inputs()[0] = 12.0;
    shunt_engine.start();
    shunt_engine.advance(100'000'000);
    const auto shunt_out = outputs_of(*shunt_model, shunt_engine.state(),
                                      shunt_engine.inputs());
    CHECK(shunt_out[1] > 0.4);

    DcMotorParameters series = dc_pm_parameters();
    series.variant = DcVariant::Series;
    series.armature_resistance = 0.5;
    series.armature_inductance = 0.002;
    series.series_resistance = 0.5;
    series.series_inductance = 0.002;
    series.flux_reference_current = 5.0;
    series.flux_saturation_current = 20.0;
    DcMotorModel series_model(series);
    sim::State state = initial_state(series_model);
    sim::Inputs inputs = {1.0, 0.0, 0.0};
    state[0] = 2.0;
    const auto series_out = outputs_of(series_model, state, inputs);
    CHECK(series_out[4] > 0.0);
}

TEST(bldc_waveforms_and_torque) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(20.0, 5.0, 1.5, 0.5);
    BldcMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs = {0.0, 0.0, 0.0, 0.0};
    state[0] = 1.0;
    state[1] = -1.0;
    state[3] = 0.0;
    const auto out = outputs_of(model, state, inputs);
    CHECK(out[5] > 0.0);
    CHECK_NEAR(out[0] + out[1] + out[2], 0.0, 1e-12);
}

TEST(bldc_floating_phase_sets_neutral_and_terminal_voltage) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    BldcMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs = {6.0, -6.0, 0.0, 0.0, 2.0};
    state[0] = 1.0;
    state[1] = -1.0;
    state[2] = 10.0;
    state[3] = 0.1;  // electrical angle 0.2 rad
    double fa, fb, fc;
    bldc_waveforms(0.2, fa, fb, fc);
    const double ea = p.back_emf_constant * fa * 10.0;
    const double eb = p.back_emf_constant * fb * 10.0;
    const double ec = p.back_emf_constant * fc * 10.0;
    const double neutral = (6.0 - 6.0 - (ea + eb)) / 2.0;
    const auto out = outputs_of(model, state, inputs);
    CHECK_NEAR(out[10], neutral, 1e-12);
    CHECK_NEAR(out[11], 6.0, 1e-12);
    CHECK_NEAR(out[12], -6.0, 1e-12);
    CHECK_NEAR(out[13], neutral + ec, 1e-12);

    sim::State derivative(state.size(), 0.0);
    model.derivative(0.0, state, inputs, derivative);
    // The floating phase carries no current, so i_c = -i_a - i_b stays zero.
    CHECK_NEAR(derivative[0] + derivative[1], 0.0, 1e-12);

    // The legacy four-input interface keeps the fully driven neutral.
    sim::Inputs driven = {6.0, -6.0, 0.0, 0.0};
    const auto driven_out = outputs_of(model, state, driven);
    const double driven_neutral = (0.0 - (ea + eb + ec)) / 3.0;
    CHECK_NEAR(driven_out[10], driven_neutral, 1e-12);
}

TEST(pmsm_saliency_and_reluctance_torque) {
    PmsmParameters spm;
    spm.variant = PmsmVariant::SurfaceMounted;
    spm.stator_resistance = 0.5;
    spm.d_inductance = 0.002;
    spm.q_inductance = 0.002;
    spm.permanent_magnet_flux = 0.05;
    spm.pole_pairs = 2;
    spm.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    spm.thermal = three_node_thermal();
    PmsmMotorModel spm_model(spm);
    sim::State state = initial_state(spm_model);
    sim::Inputs inputs = {0.0, 0.0, 0.0, 0.0};
    state[0] = -1.0;
    state[1] = 1.0;
    const auto spm_out = outputs_of(spm_model, state, inputs);

    PmsmParameters ipm = spm;
    ipm.variant = PmsmVariant::Interior;
    ipm.d_inductance = 0.001;
    ipm.q_inductance = 0.003;
    PmsmMotorModel ipm_model(ipm);
    const auto ipm_out = outputs_of(ipm_model, state, inputs);
    CHECK(ipm_out[4] > spm_out[4]);
    CHECK_NEAR(spm_out[4], 0.15, 1e-12);
}

TEST(induction_positive_sequence_produces_positive_rotation_and_power) {
    InductionParameters p;
    p.rotor = InductionRotor::SquirrelCage;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.08;
    p.magnetizing_inductance = 0.075;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    auto model = std::make_shared<InductionMotorModel>(p);
    sim::SimulationEngine engine({0, sim::kDefaultStepNs, 21}, model);
    engine.inputs()[5] = kTwoPi * 10.0;
    engine.add_periodic_task("stator_voltage", sim::kDefaultStepNs, 0, 0,
        [](sim::SimulationEngine& e) {
            const double theta = e.state()[6];
            e.inputs()[0] = 10.0 * std::cos(theta);
            e.inputs()[1] = 10.0 * std::cos(theta - kTwoPi / 3.0);
            e.inputs()[2] = 10.0 * std::cos(theta + kTwoPi / 3.0);
        });
    engine.start();
    engine.advance(200'000'000);
    const auto out = outputs_of(*model, engine.state(), engine.inputs());
    CHECK(engine.state()[4] > 0.0);  // positive sequence -> positive rotation
    CHECK(out[6] > 0.0);             // electromagnetic torque
    CHECK(out[9] > 0.0);             // mechanical power
    CHECK(out[8] > 0.0);             // electrical power
}

TEST(stepper_two_phase_quadrature_current_produces_torque) {
    StepperParameters p;
    p.variant = StepperVariant::Hybrid;
    p.phase_count = 2;
    p.rotor_teeth = 50;
    p.phase_resistance = 1.0;
    p.inductance_base = 0.01;
    p.inductance_amplitude = 0.002;
    p.magnet_flux = 0.004;
    p.detent_torque = 0.005;
    p.mechanical = mechanical(2.0e-5, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    StepperMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs(p.phase_count + 1, 0.0);
    const double mechanical_angle = 0.3;
    const double electrical = p.rotor_teeth * mechanical_angle;
    const double command = electrical + kPi / 2.0;
    const double amplitude = 0.5;
    state[p.phase_count + 1] = mechanical_angle;
    state[0] = amplitude * std::cos(command);
    state[1] = amplitude * std::cos(command - kPi / 2.0);
    const auto out = outputs_of(model, state, inputs);
    CHECK(out[p.phase_count + 2] > 0.0);
}

TEST(induction_cage_and_dynamic_response) {
    InductionParameters p;
    p.rotor = InductionRotor::SquirrelCage;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.08;
    p.magnetizing_inductance = 0.075;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    auto model = std::make_shared<InductionMotorModel>(p);
    sim::SimulationEngine engine({0, sim::kDefaultStepNs, 15}, model);
    engine.inputs()[5] = kTwoPi * 50.0;
    engine.add_periodic_task("stator_voltage", sim::kDefaultStepNs, 0, 0,
        [](sim::SimulationEngine& e) {
            const double theta = e.state()[6];
            e.inputs()[0] = 10.0 * std::cos(theta);
            e.inputs()[1] = 10.0 * std::cos(theta - kTwoPi / 3.0);
            e.inputs()[2] = 10.0 * std::cos(theta + kTwoPi / 3.0);
        });
    engine.start();
    engine.advance(20'000'000);
    const auto out = outputs_of(*model, engine.state(), engine.inputs());
    CHECK(std::isfinite(out[6]));
    CHECK(std::abs(out[6]) > 1e-6);
    CHECK(engine.state()[0] != 0.0 || engine.state()[1] != 0.0);

    InductionParameters cage = p;
    cage.rotor = InductionRotor::SquirrelCage;
    InductionMotorModel cage_model(cage);
    sim::State state = initial_state(cage_model);
    sim::Inputs inputs = {0.0, 10.0, -10.0, 5.0, 5.0, 314.159, 0.0};
    sim::State d1(10, 0.0);
    sim::State d2(10, 0.0);
    cage_model.derivative(0.0, state, inputs, d1);
    inputs[3] = inputs[4] = 0.0;
    cage_model.derivative(0.0, state, inputs, d2);
    CHECK(d1 == d2);
}

TEST(synchronous_field_and_stator_dynamics) {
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
    auto model = std::make_shared<SynchronousMotorModel>(p);
    sim::SimulationEngine engine({0, sim::kDefaultStepNs, 16}, model);
    engine.inputs()[3] = 10.0;
    engine.inputs()[4] = kTwoPi * 50.0;
    // A real three-phase supply is a rotating field: the phase voltages must
    // vary sinusoidally in time. The corrected rotor-frame model transforms
    // them with theta_r = p*theta, so synchronous operation corresponds to
    // omega_m = omega_s / p. The stator is energized only once the rotor has
    // been placed at synchronous speed.
    engine.add_periodic_task("stator_voltage", sim::kDefaultStepNs, 0, 0,
        [](sim::SimulationEngine& e) {
            if (std::abs(e.state()[3]) < 1.0) {
                e.inputs()[0] = e.inputs()[1] = e.inputs()[2] = 0.0;
                return;
            }
            const double theta = 2.0 * e.state()[4];
            e.inputs()[0] = 10.0 * std::cos(theta);
            e.inputs()[1] = 10.0 * std::cos(theta - kTwoPi / 3.0);
            e.inputs()[2] = 10.0 * std::cos(theta + kTwoPi / 3.0);
        });
    engine.start();
    engine.advance(100'000'000);
    auto out = outputs_of(*model, engine.state(), engine.inputs());
    CHECK(out[2] > 1.0);
    engine.state()[3] = engine.inputs()[4] / 2.0;
    engine.advance(20'000'000);
    out = outputs_of(*model, engine.state(), engine.inputs());
    CHECK(std::isfinite(out[5]));
    CHECK(std::abs(out[5]) > 1e-9);
}

TEST(stepper_variants_and_detent) {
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
    StepperMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs(p.phase_count + 1, 0.0);
    state[0] = 1.0;
    state[3] = kPi / (2.0 * p.rotor_teeth);
    const auto out = outputs_of(model, state, inputs);
    CHECK(std::abs(out[p.phase_count + 2]) > 1e-3);

    StepperParameters pm = p;
    pm.variant = StepperVariant::PermanentMagnet;
    StepperMotorModel pm_model(pm);
    const auto pm_out = outputs_of(pm_model, state, inputs);
    CHECK(std::abs(pm_out[p.phase_count + 2]) > 1e-3);

    StepperParameters vr = p;
    vr.variant = StepperVariant::VariableReluctance;
    vr.magnet_flux = 0.0;
    vr.detent_torque = 0.0;
    StepperMotorModel vr_model(vr);
    const auto vr_out = outputs_of(vr_model, state, inputs);
    CHECK(std::abs(vr_out[p.phase_count + 2]) > 1e-3);

    StepperParameters detent = p;
    detent.magnet_flux = 0.0;
    StepperMotorModel detent_model(detent);
    sim::State zero_state = initial_state(detent_model);
    zero_state[3] = kPi / (2.0 * p.rotor_teeth);
    const auto detent_out = outputs_of(detent_model, zero_state, inputs);
    CHECK_NEAR(detent_out[p.phase_count + 2], -p.detent_torque, 1e-12);
}

TEST(srm_map_energy_consistency_and_model) {
    AnalyticSrmFluxMap map(0.001, 0.01, 5.0, 6);
    const double current = 3.0;
    const double theta = 0.3;
    const double eps = 1e-6;
    const double numeric =
        (map.coenergy(current, theta + eps) -
         map.coenergy(current, theta - eps)) / (2.0 * eps);
    CHECK_NEAR(map.torque(current, theta), numeric, 1e-4);
    CHECK(map.dflux_dcurrent(current, theta) > 0.0);

    SrmParameters p;
    p.phase_count = 3;
    p.rotor_teeth = 6;
    p.phase_resistance = 0.5;
    p.flux_map = std::make_shared<AnalyticSrmFluxMap>(map);
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    SrmMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs(p.phase_count + 1, 0.0);
    state[0] = 2.0;
    state[4] = 0.3;
    const auto out = outputs_of(model, state, inputs);
    CHECK(std::isfinite(out[p.phase_count + 2]));

    std::vector<double> currents = {0.0, 1.0, 2.0, 3.0, 4.0};
    std::vector<double> angles(8);
    for (std::size_t i = 0; i < angles.size(); ++i) angles[i] = kTwoPi * i / 8.0;
    std::vector<std::vector<double>> flux(currents.size(),
                                          std::vector<double>(angles.size()));
    for (std::size_t i = 0; i < currents.size(); ++i)
        for (std::size_t j = 0; j < angles.size(); ++j)
            flux[i][j] = map.flux(currents[i], angles[j]);
    TabulatedFluxMap table(currents, angles, flux);
    CHECK_NEAR(table.flux(2.5, 0.7), map.flux(2.5, 0.7), 0.02);
    CHECK(table.dflux_dcurrent(2.5, 0.7) > 0.0);
}

TEST(parameter_validation_rejects_inconsistent_models) {
    DcMotorParameters dc = dc_pm_parameters();
    dc.armature_inductance = 0.0;
    CHECK_THROWS_AS(DcMotorModel(dc), std::invalid_argument);

    PmsmParameters spm;
    spm.variant = PmsmVariant::SurfaceMounted;
    spm.stator_resistance = 0.5;
    spm.d_inductance = 0.002;
    spm.q_inductance = 0.003;
    spm.permanent_magnet_flux = 0.05;
    spm.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    spm.thermal = three_node_thermal();
    CHECK_THROWS_AS(PmsmMotorModel(spm), std::invalid_argument);

    InductionParameters induction;
    induction.stator_resistance = 0.5;
    induction.rotor_resistance = 0.4;
    induction.stator_inductance = 0.08;
    induction.rotor_inductance = 0.08;
    induction.magnetizing_inductance = 0.08;
    induction.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    induction.thermal = three_node_thermal();
    CHECK_THROWS_AS(InductionMotorModel(induction), std::invalid_argument);

    StepperParameters stepper;
    stepper.variant = StepperVariant::VariableReluctance;
    stepper.phase_count = 2;
    stepper.phase_resistance = 1.0;
    stepper.inductance_base = 0.01;
    stepper.inductance_amplitude = 0.005;
    stepper.magnet_flux = 0.001;
    stepper.mechanical = mechanical(1.0e-5, 1.0e-4, 0.0, 0.0);
    stepper.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    CHECK_THROWS_AS(StepperMotorModel(stepper), std::invalid_argument);

    SrmParameters srm;
    srm.phase_count = 3;
    srm.phase_resistance = 0.5;
    srm.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    srm.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    CHECK_THROWS_AS(SrmMotorModel(srm), std::invalid_argument);
}

TEST(bldc_is_deterministic) {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(20.0, 5.0, 1.5, 0.5);
    auto run = [&p]() {
        auto model = std::make_shared<BldcMotorModel>(p);
        sim::SimulationEngine engine({0, sim::kDefaultStepNs, 21}, model);
        engine.inputs()[0] = 5.0;
        engine.start();
        engine.advance(10'000'000);
        return engine.capture().sha256;
    };
    CHECK(run() == run());
}

TEST(induction_wound_rotor_and_slip) {
    InductionParameters p;
    p.rotor = InductionRotor::WoundRotor;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.08;
    p.magnetizing_inductance = 0.075;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    InductionMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs = {0.0, 10.0, -10.0, 0.0, 0.0, 314.159, 0.0};
    sim::State d1(10, 0.0), d2(10, 0.0);
    model.derivative(0.0, state, inputs, d1);
    inputs[3] = 5.0;
    model.derivative(0.0, state, inputs, d2);
    CHECK(d1 != d2);
    auto out = outputs_of(model, state, inputs);
    CHECK_NEAR(out[7], 1.0, 1e-12);
    state[4] = 314.159 / p.pole_pairs;
    inputs[3] = inputs[4] = 0.0;
    out = outputs_of(model, state, inputs);
    CHECK_NEAR(out[7], 0.0, 1e-12);
}

TEST(srm_saturation_and_tabulated_torque) {
    AnalyticSrmFluxMap map(0.001, 0.01, 5.0, 6);
    CHECK(map.dflux_dcurrent(0.1, 0.3) > map.dflux_dcurrent(5.0, 0.3));
    std::vector<double> currents = {0.0, 1.0, 2.0, 3.0, 4.0};
    std::vector<double> angles(128);
    for (std::size_t i = 0; i < angles.size(); ++i) angles[i] = kTwoPi * i / 128.0;
    std::vector<std::vector<double>> flux(currents.size(),
                                          std::vector<double>(angles.size()));
    for (std::size_t i = 0; i < currents.size(); ++i)
        for (std::size_t j = 0; j < angles.size(); ++j)
            flux[i][j] = map.flux(currents[i], angles[j]);
    TabulatedFluxMap table(currents, angles, flux);
    CHECK_NEAR(table.torque(2.5, 0.7), map.torque(2.5, 0.7), 0.01);
}

TEST(dc_thermal_loss_is_coupled_to_winding) {
    DcMotorModel model(dc_pm_parameters());
    sim::State state = initial_state(model);
    sim::Inputs inputs = {1.0, 0.0, 0.0};
    state[0] = 4.0;
    sim::State derivative(5, 0.0);
    model.derivative(0.0, state, inputs, derivative);
    CHECK(derivative[3] > 0.0);
}

TEST(loss_torques_are_drawn_from_the_shaft_and_balance_heat) {
    // The loss torque must dissipate exactly T * w: it is zero at standstill
    // and equals P / |w| with the sign of rotation otherwise.
    for (const double omega : {0.0, 1.0e-6, -1.0e-6, 0.5, 10.0, -10.0}) {
        const double windage = mechanical_loss_torque(0.002, omega);
        CHECK_NEAR(windage, 0.002 * omega, 1.0e-15);
        const double iron = iron_loss_torque(0.01, 0.001, 2.0 * omega, omega,
                                             1.0e-3);
        CHECK(iron * omega >= 0.0);
        if (std::abs(omega) > 0.1) {
            CHECK_NEAR(iron,
                       std::copysign(iron_loss(0.01, 0.001, 2.0 * omega) /
                                         std::abs(omega),
                                     omega),
                       1.0e-12);
        }
    }

    // M13: with iron and windage coefficients the shaft must slow down and
    // the frame heat must equal the shaft work (the winding node receives
    // copper loss only).
    DcMotorParameters with_losses = dc_pm_parameters();
    with_losses.iron_loss_hysteresis = 0.01;
    with_losses.iron_loss_eddy = 0.001;
    with_losses.mechanical_loss_coefficient = 0.002;
    // Friction heat has its own test; isolate iron and windage here.
    with_losses.mechanical.viscous_friction = 0.0;
    with_losses.mechanical.dry_friction = 0.0;
    DcMotorModel model(with_losses);
    DcMotorModel bare(dc_pm_parameters());
    sim::State state = initial_state(model);
    sim::Inputs inputs = {20.0, 0.0, 0.0};
    state[0] = 2.0;
    state[1] = 100.0;
    sim::State loaded(5, 0.0);
    sim::State ideal(5, 0.0);
    model.derivative(0.0, state, inputs, loaded);
    bare.derivative(0.0, state, inputs, ideal);
    CHECK(loaded[1] < ideal[1]);
    const double iron_torque =
        iron_loss_torque(0.01, 0.001, 100.0, 100.0, 1.0e-3);
    const double windage_torque = mechanical_loss_torque(0.002, 100.0);
    CHECK_NEAR(loaded[4], (iron_torque + windage_torque) * 100.0 / 5.0,
               1.0e-12);
    CHECK_NEAR(loaded[3], 1.2 * 2.0 * 2.0 / 80.0, 1.0e-12);
}

TEST(mechanical_friction_heat_is_injected_once) {
    MechanicalParameters m = mechanical(1.0, 2.0, 0.5, 0.0);
    CHECK_NEAR(m.friction_torque(3.0), 6.5, 1.0e-12);
    CHECK_NEAR(m.friction_torque(-3.0), -6.5, 1.0e-12);
    CHECK_NEAR(m.friction_power(3.0), 19.5, 1.0e-12);
    CHECK_NEAR(m.friction_power(-3.0), 19.5, 1.0e-12);
    CHECK_NEAR(m.friction_power(0.0), 0.0, 1.0e-15);

    // The same friction torque that brakes the shaft is the heat source of
    // the frame node: no second calculation and no double counting.
    DcMotorParameters p = dc_pm_parameters();
    p.mechanical = mechanical(0.0005, 2.0, 0.5, 0.0);
    DcMotorModel model(p);
    sim::State state = initial_state(model);
    sim::Inputs inputs = {0.0, 0.0, 0.0};
    state[0] = 0.0;
    state[1] = 3.0;
    sim::State loaded(5, 0.0);
    model.derivative(0.0, state, inputs, loaded);
    CHECK_NEAR(loaded[4], 19.5 / 5.0, 1.0e-12);
    CHECK_NEAR(loaded[3], 0.0, 1.0e-12);
    CHECK_NEAR(loaded[1], -6.5 / 0.0005, 1.0e-9);
}

TEST(iron_loss_torque_is_odd_continuous_and_dissipative) {
    const double epsilon = 1.0e-3;
    CHECK_NEAR(iron_loss_torque(0.01, 0.001, 100.0, 0.0, epsilon), 0.0,
               1.0e-15);
    for (const double omega :
         {1.0e-12, 1.0e-9, 1.0e-6, 1.0e-3, 1.0, -1.0, -1.0e-3, -1.0e-9,
          -1.0e-12}) {
        const double torque =
            iron_loss_torque(0.01, 0.001, 100.0, omega, epsilon);
        CHECK(torque * omega >= 0.0);
        CHECK_NEAR(iron_loss_torque(0.01, 0.001, 100.0, -omega, epsilon),
                   -torque, 1.0e-15);
    }
    CHECK(std::abs(iron_loss_torque(0.01, 0.001, 100.0, 1.0e-12, epsilon)) <
          1.0e-4);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: " << error.what() << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ") << test.name << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

TEST(induction_copper_loss_matches_abc_reference) {
    InductionParameters p;
    p.rotor = InductionRotor::SquirrelCage;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.09;
    p.magnetizing_inductance = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    ThermalParameters isolated;
    isolated.capacity = {1.0, 1.0, 1.0};
    isolated.initial_temperature = {293.15, 293.15, 293.15};
    isolated.ambient_temperature = 293.15;
    isolated.ambient_conductance = {0.0, 0.0, 0.0};
    isolated.conductance = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
    p.thermal = isolated;
    InductionMotorModel model(p);

    const double determinant = p.stator_inductance * p.rotor_inductance -
                               p.magnetizing_inductance * p.magnetizing_inductance;
    sim::State state(10, 0.0);
    state[7] = state[8] = state[9] = 293.15;
    sim::Inputs inputs(7, 0.0);
    sim::State derivative(10, 0.0);

    const double ids = 1.2;
    const double iqs = -0.4;
    state[0] = determinant / p.rotor_inductance * ids;
    state[1] = determinant / p.rotor_inductance * iqs;
    model.derivative(0.0, state, inputs, derivative);
    // Independent abc oracle: balanced peak currents yield
    // Rs(ia^2 + ib^2 + ic^2) = (3/2) Rs (ids^2 + iqs^2).
    CHECK_NEAR(derivative[7], 1.5 * p.stator_resistance * (ids * ids + iqs * iqs), 1e-12);

    const double idr = 0.8;
    const double iqr = -0.3;
    state[0] = state[1] = 0.0;
    state[2] = determinant / p.stator_inductance * idr;
    state[3] = determinant / p.stator_inductance * iqr;
    model.derivative(0.0, state, inputs, derivative);
    // Rotor quantities use the same stator-referred normalization; the
    // power balance of the dq model requires the same 3/2 factor.
    CHECK_NEAR(derivative[8], 1.5 * p.rotor_resistance * (idr * idr + iqr * iqr), 1e-12);
}

TEST(synchronous_rotor_frame_and_copper_power_balance) {
    SynchronousParameters p;
    p.stator_resistance = 0.5;
    p.d_inductance = 0.08;
    p.q_inductance = 0.06;
    p.field_inductance = 0.09;
    p.magnetizing_inductance = 0.05;
    p.field_resistance = 0.4;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    ThermalParameters isolated;
    isolated.capacity = {1.0, 1.0, 1.0};
    isolated.initial_temperature = {293.15, 293.15, 293.15};
    isolated.ambient_temperature = 293.15;
    isolated.ambient_conductance = {0.0, 0.0, 0.0};
    isolated.conductance = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
    p.thermal = isolated;
    SynchronousMotorModel model(p);

    sim::State state(9, 0.0);
    state[0] = 0.05;
    state[1] = 0.03;
    state[2] = 0.6;
    state[3] = 37.0;
    state[4] = 1.2;
    state[6] = state[7] = state[8] = 293.15;
    sim::Inputs inputs = {10.0, -5.0, -5.0, 5.0, 100.0, 0.0};
    sim::State derivative(9, 0.0);
    model.derivative(0.0, state, inputs, derivative);

    const double determinant = p.d_inductance * p.field_inductance -
                               1.5 * p.magnetizing_inductance * p.magnetizing_inductance;
    const double id = (p.field_inductance * state[0] -
                       p.magnetizing_inductance * state[2]) / determinant;
    const double ifield = (p.d_inductance * state[2] -
                           1.5 * p.magnetizing_inductance * state[0]) / determinant;
    const double iq = state[1] / p.q_inductance;
    const double theta_r = p.pole_pairs * state[4];
    const Dq voltage = abc_to_dq(inputs[0], inputs[1], inputs[2], theta_r);

    // Independent power balance with W = 0.75(psid id + psiq iq) + 0.5 psif if:
    // P_elec - P_copper - P_mech = dW/dt = 1.5(psid_dot id + psiq_dot iq) + psif_dot if.
    const double electrical = 1.5 * (voltage.d * id + voltage.q * iq) + inputs[3] * ifield;
    const double copper = 1.5 * p.stator_resistance * (id * id + iq * iq) +
                          p.field_resistance * ifield * ifield;
    const double torque = 1.5 * p.pole_pairs * (state[0] * iq - state[1] * id);
    const double mechanical_power = torque * state[3];
    const double magnetic_rate = 1.5 * (derivative[0] * id + derivative[1] * iq) +
                                 derivative[2] * ifield;
    CHECK_NEAR(electrical - copper - mechanical_power, magnetic_rate, 1e-9);

    // The balance only closes with omega_e = p*omega, not with the supply
    // frequency input; that difference is the F04 defect.
    const double residual_if_supply_frequency_used =
        1.5 * (inputs[4] - p.pole_pairs * state[3]) * (state[0] * iq - state[1] * id);
    CHECK(std::abs(residual_if_supply_frequency_used) > 1e-3);
    CHECK_NEAR(derivative[6], 1.5 * p.stator_resistance * (id * id + iq * iq), 1e-12);
    CHECK_NEAR(derivative[7], p.field_resistance * ifield * ifield, 1e-12);
}

TEST(srm_logcosh_stability_and_flux_map_boundaries) {
    AnalyticSrmFluxMap analytic(0.001, 0.01, 5.0, 6);
    const double large_current = 1.0e6;
    CHECK(std::isfinite(analytic.coenergy(large_current, 0.3)));
    CHECK(std::isfinite(analytic.torque(large_current, 0.3)));
    CHECK(analytic.dflux_dcurrent(large_current, 0.3) >= 0.0);
    const double x = large_current / 5.0;
    CHECK_NEAR(log_cosh(x), x - std::log(2.0), 1e-12);
    CHECK_NEAR(analytic.flux(2.0, 0.3), analytic.flux(2.0, 0.3 + kTwoPi), 1e-12);

    std::vector<double> currents = {0.0, 1.0, 2.0, 3.0, 4.0};
    std::vector<double> angles(128);
    for (std::size_t i = 0; i < angles.size(); ++i) angles[i] = kTwoPi * i / 128.0;
    std::vector<std::vector<double>> flux(currents.size(),
                                          std::vector<double>(angles.size()));
    for (std::size_t i = 0; i < currents.size(); ++i)
        for (std::size_t j = 0; j < angles.size(); ++j)
            flux[i][j] = analytic.flux(currents[i], angles[j]);
    TabulatedFluxMap table(currents, angles, flux);
    CHECK(table.dflux_dcurrent(0.0, 0.3) > 0.0);
    CHECK(table.dflux_dcurrent(4.0, 0.3) > 0.0);
    CHECK_NEAR(table.flux(2.0, 0.3), table.flux(2.0, 0.3 + kTwoPi), 1e-12);
    CHECK_THROWS_AS(table.flux(-0.01, 0.3), std::out_of_range);
    CHECK_THROWS_AS(table.flux(4.01, 0.3), std::out_of_range);

    auto flat = flux;
    flat[2][0] = flat[1][0];
    CHECK_THROWS_AS(TabulatedFluxMap(currents, angles, flat), std::invalid_argument);
    std::vector<double> shifted = {0.1, 1.0, 2.0, 3.0, 4.0};
    CHECK_THROWS_AS(TabulatedFluxMap(shifted, angles, flux), std::invalid_argument);

    std::vector<double> signed_currents = {-2.0, -1.0, 0.0, 1.0, 2.0};
    std::vector<std::vector<double>> signed_flux(signed_currents.size(),
                                                 std::vector<double>(angles.size()));
    for (std::size_t i = 0; i < signed_currents.size(); ++i)
        for (std::size_t j = 0; j < angles.size(); ++j)
            signed_flux[i][j] = analytic.flux(signed_currents[i], angles[j]);
    TabulatedFluxMap signed_table(signed_currents, angles, signed_flux);
    CHECK(signed_table.dflux_dcurrent(-2.0, 0.3) > 0.0);
    CHECK_NEAR(signed_table.coenergy(-1.0, 0.3), signed_table.coenergy(1.0, 0.3), 1e-12);
}
