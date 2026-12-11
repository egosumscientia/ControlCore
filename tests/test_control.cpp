#include "controlcore/control/controller.hpp"
#include "controlcore/control/modulation.hpp"
#include "controlcore/control/observers.hpp"
#include "controlcore/control/srm_pulse_sequencer.hpp"
#include "controlcore/control/bldc_sensorless.hpp"
#include "controlcore/control/position_profile.hpp"
#include "controlcore/integration/family_bench.hpp"
#include "controlcore/integration/multi_axis.hpp"
#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/motors/induction/induction_motor.hpp"
#include "controlcore/motors/pmsm/pmsm_motor.hpp"
#include "controlcore/motors/srm/srm_motor.hpp"
#include "controlcore/motors/stepper/stepper_motor.hpp"
#include "controlcore/motors/synchronous/synchronous_motor.hpp"
#include "controlcore/protection/family_guard.hpp"

#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

using namespace controlcore;
using controlcore::control::ControlMode;
using controlcore::control::ControllerConfig;
using controlcore::control::DriveOutput;
using controlcore::control::FamilyFeedback;
using controlcore::control::MotorController;
using controlcore::control::MotorFamily;
using controlcore::control::Variant;
using controlcore::integration::FamilyBench;
using controlcore::integration::FamilyBenchConfig;
using controlcore::motors::BldcMotorModel;
using controlcore::motors::BldcParameters;
using controlcore::motors::DcMotorModel;
using controlcore::motors::DcMotorParameters;
using controlcore::motors::DcVariant;
using controlcore::motors::InductionMotorModel;
using controlcore::motors::InductionParameters;
using controlcore::motors::InductionRotor;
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

std::shared_ptr<DcMotorModel> dc_motor(double constant_load = 0.1) {
    DcMotorParameters p;
    p.variant = DcVariant::PermanentMagnet;
    p.armature_resistance = 1.2;
    p.armature_inductance = 0.004;
    p.back_emf_constant = 0.055;
    p.torque_constant = 0.055;
    p.mechanical = mechanical(0.0005, 5.0e-5, 0.0, constant_load);
    p.thermal = two_node_thermal();
    return std::make_shared<DcMotorModel>(p);
}

std::shared_ptr<BldcMotorModel> bldc_motor() {
    BldcParameters p;
    p.phase_resistance = 0.5;
    p.phase_inductance = 0.005;
    p.mutual_inductance = 0.001;
    p.back_emf_constant = 0.05;
    p.torque_constant = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = two_node_thermal();
    return std::make_shared<BldcMotorModel>(p);
}

std::shared_ptr<PmsmMotorModel> pmsm_motor(PmsmVariant variant) {
    PmsmParameters p;
    p.variant = variant;
    p.stator_resistance = 0.5;
    p.d_inductance = variant == PmsmVariant::Interior ? 0.0015 : 0.002;
    p.q_inductance = variant == PmsmVariant::Interior ? 0.0030 : 0.002;
    p.permanent_magnet_flux = 0.05;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.0002, 1.0e-5, 0.0, 0.0);
    p.thermal = three_node_thermal();
    return std::make_shared<PmsmMotorModel>(p);
}

std::shared_ptr<InductionMotorModel> induction_motor(InductionRotor rotor) {
    InductionParameters p;
    p.rotor = rotor;
    p.stator_resistance = 0.5;
    p.rotor_resistance = 0.4;
    p.stator_inductance = 0.08;
    p.rotor_inductance = 0.08;
    p.magnetizing_inductance = 0.075;
    p.pole_pairs = 2;
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = three_node_thermal();
    return std::make_shared<InductionMotorModel>(p);
}

std::shared_ptr<SynchronousMotorModel> synchronous_motor() {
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
    return std::make_shared<SynchronousMotorModel>(p);
}

std::shared_ptr<StepperMotorModel> stepper_motor(StepperVariant variant,
                                                 int phases = 2) {
    StepperParameters p;
    p.variant = variant;
    p.phase_count = phases;
    p.rotor_teeth = 50;
    p.phase_resistance = 1.0;
    p.inductance_base = 0.01;
    p.inductance_amplitude = 0.005;
    p.magnet_flux = variant == StepperVariant::VariableReluctance ? 0.0 : 0.001;
    p.detent_torque =
        variant == StepperVariant::VariableReluctance ? 0.0 : 0.01;
    p.mechanical = mechanical(1.0e-5, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    return std::make_shared<StepperMotorModel>(p);
}

std::shared_ptr<SrmMotorModel> srm_motor(
    std::shared_ptr<const motors::FluxMap> flux_map = nullptr) {
    SrmParameters p;
    p.phase_count = 3;
    p.rotor_teeth = 6;
    p.phase_resistance = 0.5;
    p.flux_map = flux_map ? flux_map
                          : std::make_shared<motors::AnalyticSrmFluxMap>(
                                0.001, 0.01, 5.0, 6);
    p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
    p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
    return std::make_shared<SrmMotorModel>(p);
}


ControllerConfig base_config(MotorFamily family, Variant variant) {
    ControllerConfig config;
    config.family = family;
    config.variant = variant;
    config.mode = ControlMode::Speed;
    config.maximum_current_a = 5.0;
    config.maximum_speed_rpm = 3000.0;
    config.speed = motion::PiConfig{0.02, 0.4, 0.005, -1.0, 1.0};
    config.position_profile.maximum_speed_rad_s = 200.0;
    config.position_profile.acceleration_rad_s2 = 500.0;
    config.position_profile.deceleration_rad_s2 = 500.0;
    return config;
}

FamilyBenchConfig bench_config(std::shared_ptr<sim::PhysicalModel> motor,
                               ControllerConfig controller) {
    FamilyBenchConfig config;
    config.motor = std::move(motor);
    config.controller = std::move(controller);
    config.thresholds.overvoltage_v = 30.0;
    config.thresholds.undervoltage_v = 10.0;
    config.thresholds.oc_timed_a = 12.0;
    config.thresholds.oc_instantaneous_a = 18.0;
    config.thresholds.oc_preventive_a = 10.0;
    config.thresholds.motor_stop_c = 130.0;
    config.thresholds.motor_warning_c = 110.0;
    config.thresholds.power_stop_c = 110.0;
    config.thresholds.power_warning_c = 100.0;
    config.thresholds.power_loss_voltage_v = 8.0;
    config.overcurrent_threshold_a = 20.0;
    return config;
}

FamilyFeedback basic_feedback(MotorFamily family) {
    FamilyFeedback feedback;
    feedback.bus_voltage_v = 24.0;
    feedback.bus_valid = true;
    feedback.speed_valid = true;
    feedback.mechanical_angle_valid = true;
    feedback.electrical_angle_valid = true;
    feedback.phase_count = family == MotorFamily::Dc ? 1 : 3;
    return feedback;
}

void run_speed_bench(FamilyBench& bench, double rpm, int milliseconds) {
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(rpm);
    bench.advance_ms(milliseconds);
}

double mean_speed(FamilyBench& bench, int milliseconds) {
    double sum = 0.0;
    for (int i = 0; i < milliseconds; ++i) {
        bench.advance_ms(1);
        sum += bench.snapshot().speed_rpm;
    }
    return sum / static_cast<double>(milliseconds);
}

std::shared_ptr<StepperMotorModel> two_phase_hybrid_motor() {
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
    return std::make_shared<StepperMotorModel>(p);
}


FamilyBenchConfig srm_startup_bench_config(
    std::shared_ptr<const motors::FluxMap> flux_map) {
    ControllerConfig controller =
        base_config(MotorFamily::Srm, Variant::SrmAnalyticMap);
    controller.phase_count = 3;
    controller.rotor_teeth = 6;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 0.7;
    controller.srm_turn_on_rad = motors::kPi;
    controller.srm_turn_off_rad = 1.95 * motors::kPi;
    controller.srm_current_hysteresis_a = 0.03;
    controller.speed_filter_time_s = 0.003;
    controller.position_profile.acceleration_rad_s2 = 500.0;
    FamilyBenchConfig config = bench_config(srm_motor(flux_map), controller);
    config.control_period_ns = 100'000;
    config.sensorless_observer = true;
    config.srm_flux_map = flux_map;
    config.srm_pulse_estimation = true;
    config.srm_low_speed_start = true;
    config.srm_startup_target_current_a = 0.8;
    config.srm_startup_drive_time_s = 0.02;
    config.srm_pulse_target_current_a = 0.25;
    config.srm_pulse_maximum_current_a = 0.8;
    // The hybrid pulsed-estimation / current-control mode covers the low
    // speed range; hand-over to the flux speed is left for speeds where that
    // observer is reliable.
    config.srm_startup_handover_speed_rad_s = 50.0;
    return config;
}

void wait_for_srm_standstill_estimate(FamilyBench& bench) {
    bench.enable();
    bench.advance_ms(10);
    bool valid = false;
    for (int n = 0; n < 800 && !valid; ++n) {
        bench.advance_ms(1);
        valid = bench.srm_injection_estimate().position_valid;
    }
    CHECK(valid);
    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
}

ControllerConfig two_phase_stepper_controller() {
    ControllerConfig c;
    c.family = MotorFamily::Stepper;
    c.variant = Variant::StepperHybrid;
    c.phase_count = 2;
    c.rotor_teeth = 50;
    c.maximum_speed_rpm = 600.0;
    c.maximum_current_a = 1.0;
    c.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    c.stepper_current = motion::PiConfig{1.0, 400.0, 0.0002, -1.0, 1.0};
    c.speed_filter_time_s = 0.005;
    c.stepper_amplitude = 0.8;
    return c;
}

FamilyBenchConfig two_phase_bench_config() {
    FamilyBenchConfig config =
        bench_config(two_phase_hybrid_motor(), two_phase_stepper_controller());
    config.control_period_ns = 100'000;
    config.guard.check_following_error = true;
    config.guard.maximum_following_error_rad = 0.5;
    return config;
}

}  // namespace

TEST(position_profile_reaches_target_without_overshoot) {
    control::PositionProfileConfig config;
    config.maximum_speed_rad_s = 10.0;
    config.acceleration_rad_s2 = 20.0;
    config.deceleration_rad_s2 = 20.0;
    config.tolerance_rad = 0.001;
    control::PositionProfile profile(config);
    profile.set_target(5.0);
    double maximum = 0.0;
    for (int i = 0; i < 1000; ++i) {
        const auto state = profile.update(0.001);
        maximum = std::max(maximum, state.position_rad);
    }
    CHECK(profile.state().at_target);
    CHECK_NEAR(profile.state().position_rad, 5.0, 0.001);
    CHECK(maximum <= 5.0 + 1.0e-9);
}

TEST(scurve_profile_complete_reduced_and_short_moves) {
    const auto run = [](double distance, double jerk, double& duration,
                        double& peak_velocity, double& peak_acceleration) {
        control::PositionProfileConfig config;
        config.maximum_speed_rad_s = 10.0;
        config.acceleration_rad_s2 = 20.0;
        config.deceleration_rad_s2 = 20.0;
        config.tolerance_rad = 1.0e-6;
        config.jerk_rad_s3 = jerk;
        control::PositionProfile profile(config);
        profile.set_target(distance);
        duration = 0.0;
        peak_velocity = 0.0;
        peak_acceleration = 0.0;
        double previous_velocity = 0.0;
        double previous_acceleration = 0.0;
        for (int i = 0; i < 200000 && !profile.state().at_target; ++i) {
            const auto state = profile.update(0.001);
            duration += 0.001;
            peak_velocity = std::max(peak_velocity, std::abs(state.velocity_rad_s));
            peak_acceleration =
                std::max(peak_acceleration, std::abs(state.acceleration_rad_s2));
            CHECK(std::abs(state.jerk_rad_s3) <= jerk * (1.0 + 1.0e-9));
            CHECK(std::abs(state.acceleration_rad_s2 - previous_acceleration) <=
                  jerk * 0.001 + 1.0e-9);
            CHECK(std::abs(state.velocity_rad_s - previous_velocity) <=
                  20.0 * 0.001 + 1.0e-9);
            previous_velocity = state.velocity_rad_s;
            previous_acceleration = state.acceleration_rad_s2;
        }
        CHECK(profile.state().at_target);
        CHECK_NEAR(profile.state().position_rad, distance, 1.0e-6);
        CHECK_NEAR(profile.state().velocity_rad_s, 0.0, 1.0e-12);
        CHECK_NEAR(profile.state().acceleration_rad_s2, 0.0, 1.0e-12);
    };

    double duration = 0.0;
    double peak_velocity = 0.0;
    double peak_acceleration = 0.0;
    // Complete profile: reaches 10 rad/s and cruises.
    run(50.0, 100.0, duration, peak_velocity, peak_acceleration);
    const double tj = 20.0 / 100.0;
    const double ta = 10.0 / 20.0 - tj;
    const double acceleration_distance =
        10.0 * 10.0 / (2.0 * 20.0) + 10.0 * 20.0 / (2.0 * 100.0);
    const double expected_complete =
        2.0 * (2.0 * tj + ta) + (50.0 - 2.0 * acceleration_distance) / 10.0;
    CHECK_NEAR(duration, expected_complete, 0.003);
    CHECK_NEAR(peak_velocity, 10.0, 1.0e-9);
    CHECK(peak_acceleration <= 20.0 + 1.0e-9);

    // Reduced profile: peak below the speed limit, no cruise.
    run(6.0, 100.0, duration, peak_velocity, peak_acceleration);
    const double ratio = 20.0 / 100.0;
    const double expected_peak =
        0.5 * 20.0 * (-ratio + std::sqrt(ratio * ratio + 4.0 * 6.0 / 20.0));
    CHECK_NEAR(peak_velocity, expected_peak, 1.0e-5);
    CHECK_NEAR(duration, 2.0 * (20.0 / 100.0 + expected_peak / 20.0), 0.003);

    // Short move: triangular acceleration, peak acceleration below 20.
    run(1.0, 100.0, duration, peak_velocity, peak_acceleration);
    const double expected_triangular =
        std::pow(0.5 * 1.0 * std::sqrt(100.0), 2.0 / 3.0);
    CHECK_NEAR(peak_velocity, expected_triangular, 1.0e-5);
    CHECK_NEAR(duration, 4.0 * std::sqrt(expected_triangular / 100.0), 0.003);
    CHECK(peak_acceleration < 20.0);

    // Degenerate moves snap to the target without motion.
    control::PositionProfileConfig config;
    config.jerk_rad_s3 = 100.0;
    control::PositionProfile stationary(config, 1.5);
    stationary.set_target(1.5);
    const auto state = stationary.update(0.001);
    CHECK(state.at_target);
    CHECK_NEAR(state.position_rad, 1.5, 1.0e-15);
    CHECK_NEAR(state.velocity_rad_s, 0.0, 1.0e-15);
}

TEST(scurve_profile_interruption_reversal_and_continuity) {
    control::PositionProfileConfig config;
    config.maximum_speed_rad_s = 10.0;
    config.acceleration_rad_s2 = 20.0;
    config.deceleration_rad_s2 = 20.0;
    config.tolerance_rad = 1.0e-6;
    config.jerk_rad_s3 = 100.0;
    control::PositionProfile profile(config);
    profile.set_target(10.0);
    double previous_position = 0.0;
    double previous_velocity = 0.0;
    double previous_acceleration = 0.0;
    double minimum_velocity = 0.0;
    for (int i = 0; i < 300; ++i) {
        const auto state = profile.update(0.001);
        CHECK(std::abs(state.velocity_rad_s - previous_velocity) <=
              20.0 * 0.001 + 1.0e-9);
        CHECK(std::abs(state.acceleration_rad_s2 - previous_acceleration) <=
              100.0 * 0.001 + 1.0e-9);
        CHECK(std::abs(state.position_rad - previous_position) <=
              10.0 * 0.001 + 1.0e-9);
        previous_position = state.position_rad;
        previous_velocity = state.velocity_rad_s;
        previous_acceleration = state.acceleration_rad_s2;
    }
    CHECK(profile.state().velocity_rad_s > 0.0);

    // A new target in the opposite direction first brings the axis to rest.
    profile.set_target(-5.0);
    // Repeating the same target must not restart or stop the move.
    profile.set_target(-5.0);
    int steps = 0;
    while (!profile.state().at_target && steps < 200000) {
        const auto state = profile.update(0.001);
        ++steps;
        minimum_velocity = std::min(minimum_velocity, state.velocity_rad_s);
        CHECK(std::abs(state.acceleration_rad_s2 - previous_acceleration) <=
              100.0 * 0.001 + 1.0e-9);
        CHECK(std::abs(state.jerk_rad_s3) <= 100.0 * (1.0 + 1.0e-9));
        previous_acceleration = state.acceleration_rad_s2;
    }
    CHECK(profile.state().at_target);
    CHECK_NEAR(profile.state().position_rad, -5.0, 1.0e-6);
    CHECK(minimum_velocity < 0.0);
    CHECK(profile.state().velocity_rad_s == 0.0);

    // Initial conditions: a non-zero state is stopped before the new move.
    control::PositionProfile moving(config);
    moving.reset(0.0, 1.0, 0.5);
    moving.set_target(2.0);
    steps = 0;
    while (!moving.state().at_target && steps < 200000) {
        const auto state = moving.update(0.001);
        ++steps;
        CHECK(std::abs(state.jerk_rad_s3) <= 100.0 * (1.0 + 1.0e-9));
        CHECK(std::abs(state.acceleration_rad_s2) <= 20.0 + 1.0e-9);
    }
    CHECK(moving.state().at_target);
    CHECK_NEAR(moving.state().position_rad, 2.0, 1.0e-6);
}

TEST(pmsm_back_emf_observer_converges_and_detects_observability) {
    const double resistance = 0.5;
    const double inductance = 0.002;
    const double flux = 0.05;
    const double current = 2.0;
    control::BackEmfObserverConfig config;
    config.resistance_ohm = resistance;
    config.inductance_h = inductance;
    config.flux_linkage_wb = flux;
    config.bandwidth_rad_s = 150.0;
    config.pll_bandwidth_rad_s = 80.0;
    config.minimum_emf_v = 0.05;
    config.maximum_speed_rad_s = 400.0;
    config.confidence_time_s = 0.002;

    const auto run = [&](double speed, double& angle_error,
                         double& speed_error, bool& valid,
                         double& convergence_s, double noise) {
        control::BackEmfObserver observer(config);
        double theta = 0.3;
        double valid_since = -1.0;
        std::uint32_t noise_state = 12345;
        const auto uniform = [&]() {
            noise_state = noise_state * 1664525u + 1013904223u;
            return (static_cast<double>(noise_state >> 8) / 16777216.0) -
                   0.5;
        };
        for (int n = 0; n < 500; ++n) {
            const double omega = speed;
            const double ia = current * std::cos(theta);
            const double ib = current * std::sin(theta);
            const double ea = -omega * flux * std::sin(theta);
            const double eb = omega * flux * std::cos(theta);
            const double va = resistance * ia -
                              inductance * current * omega * std::sin(theta) +
                              ea;
            const double vb = resistance * ib +
                              inductance * current * omega * std::cos(theta) +
                              eb;
            const double dt = 0.001;
            const double estimated = observer.update(
                va + noise * uniform(), vb + noise * uniform(),
                ia + noise * 0.1 * uniform(), ib + noise * 0.1 * uniform(),
                dt, true).position_rad;
            (void)estimated;
            const auto estimate = observer.estimate();
            if (estimate.position_valid && valid_since < 0.0) {
                valid_since = n * dt;
            }
            theta = motors::wrap_angle(theta + omega * dt);
            if (n == 499) {
                const double actual = motors::wrap_angle(theta);
                const double difference = std::remainder(
                    estimate.position_rad - actual, motors::kTwoPi);
                angle_error = std::abs(difference);
                speed_error = std::abs(estimate.speed_rad_s - omega) /
                              std::max(1.0, std::abs(omega));
                valid = estimate.position_valid;
                convergence_s = valid_since;
            }
        }
    };

    double angle_error = 1.0;
    double speed_error = 1.0;
    bool valid = false;
    double convergence = -1.0;
    run(100.0, angle_error, speed_error, valid, convergence, 0.0);
    CHECK(valid);
    CHECK(angle_error < 0.02);
    CHECK(speed_error < 0.01);
    CHECK(convergence >= 0.0 && convergence < 0.2);

    run(-100.0, angle_error, speed_error, valid, convergence, 0.0);
    CHECK(valid);
    CHECK(angle_error < 0.02);
    CHECK(speed_error < 0.01);

    // Standstill: the EMF vanishes and no angle is declared valid.
    control::BackEmfObserver standing(config);
    for (int n = 0; n < 100; ++n) {
        const double ia = current;
        const double ib = 0.0;
        (void)standing.update(resistance * ia, resistance * ib, ia, ib,
                              0.001, true);
    }
    CHECK(!standing.estimate().position_valid);
    CHECK(!standing.estimate().speed_valid);
    CHECK(!standing.estimate().observable);
    CHECK(standing.estimate().confidence == 0.0);

    // Measurement noise and a 20 % parameter mismatch stay bounded.
    run(100.0, angle_error, speed_error, valid, convergence, 0.02);
    CHECK(angle_error < 0.15);
    CHECK(valid);
    control::BackEmfObserverConfig mismatched = config;
    mismatched.resistance_ohm = 0.6;
    mismatched.inductance_h = 0.0024;
    mismatched.flux_linkage_wb = 0.06;
    control::BackEmfObserver observer(mismatched);
    double theta = 0.0;
    for (int n = 0; n < 500; ++n) {
        const double omega = 100.0;
        const double ia = current * std::cos(theta);
        const double ib = current * std::sin(theta);
        const double va = resistance * ia -
                          inductance * current * omega * std::sin(theta) -
                          omega * flux * std::sin(theta);
        const double vb = resistance * ib +
                          inductance * current * omega * std::cos(theta) +
                          omega * flux * std::cos(theta);
        (void)observer.update(va, vb, ia, ib, 0.001, true);
        theta = motors::wrap_angle(theta + omega * 0.001);
    }
    const double difference = std::remainder(
        observer.estimate().position_rad - theta, motors::kTwoPi);
    CHECK(std::abs(difference) < 0.20);
    CHECK(std::abs(observer.estimate().speed_rad_s - 100.0) < 5.0);
}

TEST(dc_back_emf_observer_estimates_speed_and_invalidates_at_standstill) {
    control::DcBackEmfObserverConfig config;
    config.resistance_ohm = 1.2;
    config.inductance_h = 0.004;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.bandwidth_rad_s = 200.0;
    config.minimum_emf_v = 0.02;
    control::DcBackEmfObserver observer(config);
    const double current = 1.0;
    for (int n = 0; n < 300; ++n) {
        const double voltage = 1.2 * current + 0.055 * 100.0;
        (void)observer.update(voltage, current, 0.001, true);
    }
    CHECK(observer.estimate().speed_valid);
    CHECK_NEAR(observer.estimate().speed_rad_s, 100.0, 1.0);

    control::DcBackEmfObserver standing(config);
    for (int n = 0; n < 100; ++n) {
        (void)standing.update(1.2 * current, current, 0.001, true);
    }
    CHECK(!standing.estimate().speed_valid);
    CHECK(standing.estimate().confidence == 0.0);
}

TEST(bench_dc_sensorless_holds_speed_after_encoder_loss) {
    FamilyBenchConfig config = bench_config(
        dc_motor(0.1), base_config(MotorFamily::Dc, Variant::DcPermanentMagnet));
    config.controller.speed = motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    config.controller.maximum_current_a = 10.0;
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(800.0);
    bench.advance_ms(600);
    CHECK(bench.dc_observer_estimate().speed_valid);
    CHECK_NEAR(bench.dc_observer_estimate().speed_rad_s,
               control::rpm_to_rad_s(800.0), 20.0);

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(1000);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 800.0, 40.0);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
}

TEST(bench_pmsm_sensorless_takes_over_after_encoder_loss) {
    ControllerConfig controller =
        base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 3000.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 4.0;
    controller.torque_constant_nm_per_a = 0.15;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.002;
    controller.current_loop.q_inductance_h = 0.002;
    controller.current_loop.flux_linkage_wb = 0.05;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    FamilyBenchConfig config = bench_config(
        pmsm_motor(PmsmVariant::SurfaceMounted), controller);
    config.sensorless_observer = true;
    config.control_period_ns = 1'000'000;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(800.0);
    bench.advance_ms(800);
    CHECK(bench.observer_estimate().position_valid);
    CHECK(bench.observer_estimate().confidence > 0.5);
    CHECK(bench.feedback().speed_valid);
    CHECK(!bench.authorize_sensorless());  // encoder still available

    bench.inject_encoder_loss(true);
    CHECK(!bench.sensorless_active());
    CHECK(bench.authorize_sensorless());
    CHECK(bench.sensorless_active());
    bench.advance_ms(1000);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 800.0, 60.0);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(bench.snapshot().state == state::State::Running);

    // At standstill the back-EMF is unobservable. The authorization is
    // withdrawn, the encoder loss is visible again, and the drive stops.
    bench.set_speed_reference(0.0);
    bench.advance_ms(3000);
    CHECK(!bench.sensorless_active());
    CHECK(bench.snapshot().state != state::State::Running);
    CHECK(!bench.feedback().speed_valid);
    CHECK(!bench.authorize_sensorless());  // no valid estimate at standstill

    bench.inject_encoder_loss(false);
    bench.advance_ms(5);
    CHECK(!bench.sensorless_active());
    CHECK(bench.feedback().speed_valid);
}

TEST(induction_mras_observer_tracks_speed_and_detects_unobservability) {
    const double rs = 0.5;
    const double rr = 0.4;
    const double ls = 0.08;
    const double lr = 0.08;
    const double lm = 0.075;
    const double sigma = 1.0 - lm * lm / (ls * lr);
    const double rotor_time = lr / rr;
    const double amplitude = 5.0;
    control::InductionMrsConfig config;
    config.stator_resistance_ohm = rs;
    config.rotor_resistance_ohm = rr;
    config.stator_inductance_h = ls;
    config.rotor_inductance_h = lr;
    config.magnetizing_inductance_h = lm;
    config.pole_pairs = 2;
    control::InductionMrsObserver observer(config);

    const auto run = [&](double stator_speed, double& error) {
        control::InductionMrsObserver local(config);
        const double rotor_speed = 0.95 * stator_speed;
        const double slip = stator_speed - rotor_speed;
        const std::complex<double> flux_zero =
            lm * amplitude / std::complex<double>(1.0, slip * rotor_time);
        const std::complex<double> current_zero =
            std::complex<double>(1.0, slip * rotor_time) * flux_zero / lm;
        const auto rotate = [](std::complex<double> value, double angle) {
            return value * std::exp(std::complex<double>(0.0, angle));
        };
        control::InductionMrsEstimate estimate;
        for (int n = 0; n < 10000; ++n) {
            const double t = static_cast<double>(n) * 0.001;
            const auto rotor_flux = rotate(flux_zero, slip * t);
            const auto rotor_current = rotate(current_zero, slip * t);
            const auto flux = rotate(rotor_flux, rotor_speed * t);
            const auto current = rotate(rotor_current, rotor_speed * t);
            const auto dflux =
                std::complex<double>(0.0, stator_speed) * flux;
            const auto dcurrent =
                std::complex<double>(0.0, stator_speed) * current;
            const auto voltage = rs * current + sigma * ls * dcurrent +
                                 (lm / lr) * dflux;
            estimate = local.update(
                voltage.real(), voltage.imag(), current.real(),
                current.imag(), stator_speed, 0.001, true);
        }
        error = std::abs(estimate.electrical_speed_rad_s - rotor_speed) /
                std::abs(rotor_speed);
        CHECK(estimate.speed_valid);
        CHECK(error < 0.02);
    };
    double error = 1.0;
    run(100.0, error);
    run(-100.0, error);

    // Zero stator frequency: the speed is not observable.
    control::InductionMrsObserver standing(config);
    control::InductionMrsEstimate estimate;
    for (int n = 0; n < 200; ++n) {
        estimate = standing.update(rs * amplitude, 0.0, amplitude, 0.0, 0.0,
                                   0.001, true);
    }
    CHECK(!estimate.speed_valid);
    CHECK(!estimate.observable);
}

TEST(wound_field_smo_observer_tracks_position_and_speed) {
    control::WoundFieldSmoConfig config;
    control::WoundFieldSmoObserver observer(config);
    const double resistance = 0.5;
    const double inductance = 0.02;
    const double current = 2.0;
    const double emf = 5.0;
    const auto run = [&](double speed, double& angle_error,
                         double& speed_error) {
        control::WoundFieldSmoObserver local(config);
        double theta = 0.3;
        control::ObserverEstimate estimate;
        for (int n = 0; n < 1000; ++n) {
            const double ia = current * std::cos(theta + 0.5);
            const double ib = current * std::sin(theta + 0.5);
            const double ea = -emf * std::sin(theta);
            const double eb = emf * std::cos(theta);
            const double dia = -current * std::sin(theta + 0.5) * speed;
            const double dib = current * std::cos(theta + 0.5) * speed;
            const double va = resistance * ia + inductance * dia + ea;
            const double vb = resistance * ib + inductance * dib + eb;
            estimate = local.update(va, vb, ia, ib, 1.0, 0.001, true);
            theta = motors::wrap_angle(theta + speed * 0.001);
        }
        angle_error = std::abs(std::remainder(
            estimate.position_rad - theta, motors::kTwoPi));
        speed_error = std::abs(estimate.speed_rad_s - speed) /
                      std::max(1.0, std::abs(speed));
        CHECK(estimate.position_valid);
    };
    double angle_error = 1.0;
    double speed_error = 1.0;
    run(100.0, angle_error, speed_error);
    CHECK(angle_error < 0.1);
    CHECK(speed_error < 0.01);
    run(-100.0, angle_error, speed_error);
    CHECK(angle_error < 0.1);
    CHECK(speed_error < 0.01);

    control::WoundFieldSmoObserver standing(config);
    control::ObserverEstimate estimate;
    for (int n = 0; n < 100; ++n) {
        estimate = standing.update(1.0, 0.0, 2.0, 0.0, 1.0, 0.001, true);
    }
    CHECK(!estimate.position_valid);
    CHECK(!estimate.observable);
}

TEST(bench_wfsm_sensorless_holds_speed_after_encoder_loss) {
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous, Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    controller.speed_filter_time_s = 0.001;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.02;
    controller.current_loop.q_inductance_h = 0.02;
    controller.current_loop.flux_linkage_wb = 0.018;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    FamilyBenchConfig config = bench_config(synchronous_motor(), controller);
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(500.0);
    bench.advance_ms(1500);
    CHECK(bench.wfsm_observer_estimate().position_valid);
    CHECK(std::abs(bench.wfsm_observer_estimate().speed_rad_s -
                   control::rpm_to_rad_s(500.0) * 2.0) < 30.0);

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(1000);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 500.0, 50.0);
    CHECK(bench.snapshot().state == state::State::Running);

    bench.stop();
    bench.advance_ms(3000);
    CHECK(!bench.sensorless_active());
    CHECK(bench.snapshot().state != state::State::Running);
}

TEST(bench_wfsm_field_injection_estimates_at_standstill) {
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous, Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    controller.field_magnetizing_inductance_h = 0.018;
    controller.field_inductance_h = 0.04;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.02;
    controller.current_loop.q_inductance_h = 0.02;
    controller.current_loop.flux_linkage_wb = 0.018;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.field_injection_amplitude_a = 0.3;
    controller.field_injection_frequency_rad_s =
        motors::kTwoPi * 10.0;
    FamilyBenchConfig config = bench_config(synchronous_motor(), controller);
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(2000);
    CHECK(bench.wfsm_injection_estimate().position_valid);
    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(100);
    CHECK(bench.sensorless_active());
}

TEST(bench_wfsm_injection_holds_low_speed_and_hands_over) {
    // Injection covers standstill and extends above 2 rad/s; the back-EMF
    // observer takes over when it becomes observable. Both are validated
    // after the encoder is lost, and the loop must keep tracking.
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous, Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.05, 0.3, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    controller.field_magnetizing_inductance_h = 0.018;
    controller.field_inductance_h = 0.04;
    controller.speed_filter_time_s = 0.001;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.02;
    controller.current_loop.q_inductance_h = 0.02;
    controller.current_loop.flux_linkage_wb = 0.018;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.field_injection_amplitude_a = 0.3;
    controller.field_injection_frequency_rad_s = motors::kTwoPi * 20.0;
    // Once the machine runs the back-EMF observer takes over and the
    // injection is withdrawn so its ripple does not disturb that observer.
    controller.field_injection_maximum_speed_rad_s = 20.0;
    FamilyBenchConfig config = bench_config(synchronous_motor(), controller);
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(2000);
    CHECK(bench.wfsm_injection_estimate().position_valid);
    CHECK(bench.wfsm_injection_estimate().observable);

    // 300 rpm mechanical is ~63 rad/s electrical. The reported speed must be
    // the mean electrical speed with the 5th-harmonic ripple filtered out,
    // and the hand-over to the back-EMF observer must hold it.
    bench.start_speed(300.0);
    bench.advance_ms(2000);
    CHECK(std::abs(bench.plant_speed_rad_s()) > 2.0);
    CHECK(bench.wfsm_observer_estimate().position_valid);
    double estimated_sum = 0.0;
    double plant_sum = 0.0;
    double estimated_min = 1.0e9;
    double estimated_max = -1.0e9;
    for (int n = 0; n < 200; ++n) {
        bench.advance_ms(1);
        const double estimated =
            bench.wfsm_observer_estimate().speed_rad_s;
        estimated_sum += estimated;
        plant_sum += bench.plant_speed_rad_s() * 2.0;
        estimated_min = std::min(estimated_min, estimated);
        estimated_max = std::max(estimated_max, estimated);
    }
    const double estimated_mean = estimated_sum / 200.0;
    const double plant_mean = plant_sum / 200.0;
    CHECK_NEAR(estimated_mean, plant_mean, 0.02 * plant_mean);
    CHECK(0.5 * (estimated_max - estimated_min) < 0.05 * plant_mean);

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(800);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 300.0, 20.0);
}

TEST(bench_wfsm_refuses_sensorless_without_field_signature) {
    // Without injection at standstill neither estimator can observe the
    // rotor; authorization must fail instead of running on a stale estimate.
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous, Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.02;
    controller.current_loop.q_inductance_h = 0.02;
    controller.current_loop.flux_linkage_wb = 0.018;
    controller.current_loop.maximum_voltage_v = 20.0;
    FamilyBenchConfig config = bench_config(synchronous_motor(), controller);
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(500);
    bench.inject_encoder_loss(true);
    CHECK(!bench.authorize_sensorless());
    CHECK(!bench.wfsm_injection_estimate().position_valid);
}

TEST(bldc_sensorless_estimates_speed_and_zero_crossings) {
    control::BldcSensorlessConfig config;
    config.pole_pairs = 2;
    config.minimum_speed_rad_s = 10.0;
    config.maximum_speed_rad_s = 200.0;
    config.zero_crossing_hysteresis_v = 0.05;
    const auto run = [&](double speed, double& angle_error,
                         double& speed_error, bool& valid) {
        control::BldcSensorlessObserver observer(config);
        hal::PhaseVoltageSample sample;
        sample.valid = true;
        double theta = 0.0;
        control::BldcSensorlessEstimate estimate;
        for (int n = 0; n < 20000; ++n) {
            double fa = 0.0;
            double fb = 0.0;
            double fc = 0.0;
            motors::bldc_waveforms(theta, fa, fb, fc);
            sample.voltage[0] = 12.0 + 5.0 * fa;
            sample.voltage[1] = 12.0 + 5.0 * fb;
            sample.voltage[2] = 12.0 + 5.0 * fc;
            // The six-step sectors are centred half a sector after the EMF
            // zero crossings (bldc_commutation_offset_rad).
            const int sector = static_cast<int>(
                motors::wrap_angle(theta - motors::kPi / 6.0) /
                (motors::kPi / 3.0)) % 6;
            estimate = observer.update(sample, 0.0001, sector);
            theta = motors::wrap_angle(theta + speed * 0.0001);
        }
        angle_error = std::abs(std::remainder(
            estimate.electrical_angle_rad - theta, motors::kTwoPi));
        speed_error = std::abs(estimate.electrical_speed_rad_s - speed) /
                      std::abs(speed);
        valid = estimate.valid;
    };
    double angle_error = 1.0;
    double speed_error = 1.0;
    bool valid = false;
    run(100.0, angle_error, speed_error, valid);
    CHECK(valid);
    CHECK(angle_error < 0.1);
    CHECK(speed_error < 0.05);
    run(-100.0, angle_error, speed_error, valid);
    CHECK(valid);
    CHECK(angle_error < 0.1);
    CHECK(speed_error < 0.05);

    control::BldcSensorlessObserver standing(config);
    hal::PhaseVoltageSample sample;
    sample.valid = true;
    sample.voltage[0] = 12.0;
    sample.voltage[1] = 12.0;
    sample.voltage[2] = 12.0;
    auto estimate = standing.update(sample, 0.001, 0);
    for (int n = 0; n < 100; ++n) {
        estimate = standing.update(sample, 0.001, 0);
    }
    CHECK(!estimate.valid);
}

TEST(wound_field_injection_estimates_angle_at_standstill_and_low_speed) {
    control::WoundFieldInjectionConfig config;
    config.stator_inductance_h = 0.02;
    config.field_inductance_h = 0.04;
    config.field_resistance_ohm = 2.0;
    config.field_mutual_inductance_h = 0.018;
    config.pole_pairs = 2;
    config.angle_filter_time_s = 0.02;
    config.speed_filter_time_s = 0.05;
    const auto run = [&](double speed, double& angle_error,
                         double& speed_error) {
        control::WoundFieldInjectionObserver observer(config);
        const double injection = motors::kTwoPi * 20.0;
        double theta = 0.5;
        control::WoundFieldInjectionEstimate estimate;
        for (int n = 0; n < 30000; ++n) {
            const double t = static_cast<double>(n) * 0.0001;
            const double current =
                1.0 + 0.2 * std::sin(injection * t);
            const double rate = 0.2 * injection * std::cos(injection * t);
            const double alpha = -(0.018 / 0.02) * 0.2 *
                                 std::sin(injection * t) * std::cos(theta);
            const double beta = -(0.018 / 0.02) * 0.2 *
                                std::sin(injection * t) * std::sin(theta);
            const double field_voltage =
                2.0 * current + 0.04 * rate;
            estimate = observer.update(alpha, beta, current, field_voltage,
                                       0.0001, true);
            theta = motors::wrap_angle(theta + speed * 0.0001);
        }
        angle_error = std::abs(std::remainder(
            estimate.position_rad - theta, motors::kTwoPi));
        speed_error = std::abs(estimate.speed_rad_s - speed);
        CHECK(estimate.position_valid);
    };
    double angle_error = 1.0;
    double speed_error = 1.0;
    // The observer must remain observable over the whole low-speed domain,
    // well above the 2 rad/s point that was the previous limit.
    for (const double speed : {0.0, 2.0, 10.0, 30.0}) {
        run(speed, angle_error, speed_error);
        CHECK(angle_error < 0.2);
        CHECK(speed_error < 3.0);
    }
    run(0.0, angle_error, speed_error);
    CHECK(angle_error < 0.05);
    CHECK(speed_error < 1.0);
    run(2.0, angle_error, speed_error);
    CHECK(angle_error < 0.1);
    CHECK(speed_error < 0.3);

    // Without field excitation there is no signature.
    control::WoundFieldInjectionObserver idle(config);
    control::WoundFieldInjectionEstimate estimate;
    for (int n = 0; n < 200; ++n) {
        estimate = idle.update(0.0, 0.0, 1.0, 2.0, 0.001, true);
    }
    CHECK(!estimate.position_valid);
    CHECK(!estimate.observable);
}

TEST(srm_pulse_injection_resolves_position_with_two_phases) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    control::SrmInjectionConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.target_current_a = 0.5;
    config.maximum_residual_h = 5.0e-4;
    control::SrmInjectionObserver observer(config, flux_map);
    const double pitch = motors::kTwoPi / 6.0;
    const double theta = 0.4;
    std::array<double, 8> inductances{};
    std::array<bool, 8> measured{};
    for (int k = 0; k < 3; ++k) {
        const double offset =
            motors::kTwoPi * static_cast<double>(k) / (3.0 * 6.0);
        inductances[static_cast<std::size_t>(k)] =
            flux_map->dflux_dcurrent(0.5, theta - offset);
    }
    measured[0] = true;
    measured[1] = true;
    control::SrmInjectionEstimate estimate;
    for (int n = 0; n < 10; ++n) {
        estimate = observer.update(inductances, measured, 0.01, true);
    }
    CHECK(estimate.position_valid);
    CHECK(estimate.used_phases == 2);
    CHECK(std::abs(std::remainder(estimate.position_rad - theta, pitch)) <
          0.03);

    // A single phase has a symmetric inductance profile: the angle is
    // observable as a candidate set but not uniquely valid.
    control::SrmInjectionObserver single(config, flux_map);
    std::array<bool, 8> one{};
    one[0] = true;
    auto one_estimate = single.update(inductances, one, 0.01, true);
    CHECK(one_estimate.observable);
    CHECK(!one_estimate.position_valid);
}

TEST(srm_pulse_sequencer_times_phases_without_overlap) {
    control::SrmPulseConfig config;
    config.phase_count = 3;
    config.phase_resistance_ohm = 0.5;
    config.voltage_fraction = 0.2;
    config.target_current_a = 0.3;
    config.maximum_current_a = 1.0;
    config.maximum_pulse_time_s = 0.002;
    config.settle_time_s = 0.001;
    control::SrmPulseSequencer sequencer(config);
    std::array<double, 8> current{};
    const double inductance_h = 0.005;
    const double bus_v = 24.0;
    const double dt = 0.0001;
    int cycles = 0;
    int last_phase = -1;
    bool overlap = false;
    bool out_of_order = false;
    std::array<double, 8> last_measured{};
    int last_measured_count = 0;
    for (int n = 0; n < 3000; ++n) {
        const control::SrmPulseCycle cycle =
            sequencer.update(current, bus_v, dt, true);
        int active = -1;
        int active_count = 0;
        for (int k = 0; k < 3; ++k) {
            if (cycle.duty[static_cast<std::size_t>(k)] > 0.0) {
                active = k;
                ++active_count;
            }
        }
        if (active_count > 1) overlap = true;
        if (active >= 0 && last_phase >= 0 && active != last_phase &&
            active != (last_phase + 1) % 3) {
            out_of_order = true;
        }
        if (active >= 0) last_phase = active;
        for (int k = 0; k < 3; ++k) {
            const double voltage =
                cycle.duty[static_cast<std::size_t>(k)] * bus_v;
            const double& i =
                current[static_cast<std::size_t>(k)];
            const double di =
                (voltage - config.phase_resistance_ohm * i) / inductance_h *
                dt;
            current[static_cast<std::size_t>(k)] = std::max(0.0, i + di);
        }
        if (cycle.cycle_complete) {
            ++cycles;
            last_measured = cycle.inductance_h;
            last_measured_count = cycle.completed_phases;
        }
    }
    CHECK(!overlap);
    CHECK(!out_of_order);
    CHECK(cycles >= 10);
    CHECK(last_measured_count == 3);
    for (int k = 0; k < 3; ++k) {
        CHECK_NEAR(last_measured[static_cast<std::size_t>(k)],
                   inductance_h, 0.0015);
    }
}

TEST(bench_srm_pulse_injection_measures_position_through_converter) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    ControllerConfig controller =
        base_config(MotorFamily::Srm, Variant::SrmAnalyticMap);
    controller.phase_count = 3;
    controller.rotor_teeth = 6;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 0.7;
    controller.srm_turn_on_rad = motors::kPi;
    controller.srm_turn_off_rad = 1.95 * motors::kPi;
    controller.srm_current_hysteresis_a = 0.03;
    controller.speed_filter_time_s = 0.003;
    controller.position_profile.acceleration_rad_s2 = 50.0;
    FamilyBenchConfig config = bench_config(srm_motor(flux_map), controller);
    config.control_period_ns = 100'000;
    config.sensorless_observer = true;
    config.srm_flux_map = flux_map;
    config.srm_pulse_estimation = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bool valid = false;
    for (int n = 0; n < 600 && !valid; ++n) {
        bench.advance_ms(1);
        valid = bench.srm_injection_estimate().position_valid;
    }
    CHECK(valid);
    CHECK(bench.srm_injection_estimate().used_phases == 3);
    CHECK(bench.srm_injection_estimate().residual_h < 5.0e-4);
    const double pitch = motors::kTwoPi / 6.0;
    const double error = std::remainder(
        bench.srm_injection_estimate().position_rad -
            bench.snapshot().position_rad,
        pitch);
    CHECK(std::abs(error) < 0.03);

    // Commanding torque withdraws the pulses and hands the machine to the
    // normal commutation; the stale standstill estimate must be invalidated.
    bench.start_speed(90.0);
    bench.advance_ms(1000);
    CHECK(!bench.srm_injection_estimate().position_valid);
    CHECK(bench.plant_speed_rad_s() > 0.5);
    CHECK(bench.snapshot().state == state::State::Running);
}

TEST(observers_meet_the_control_period_budget) {
    // Measured cost of every estimator added for sensorless operation. The
    // control period is 1 ms, so each update must stay well inside 100 us
    // (10 %) on the host; the grid searches carry the expected O(N*P) cost.
    using Clock = std::chrono::steady_clock;
    constexpr int kIterations = 10000;
    double sink = 0.0;
    const auto measure = [&](const char* name, auto&& update) {
        const auto start = Clock::now();
        for (int n = 0; n < kIterations; ++n) {
            sink += update(n);
        }
        const double elapsed_us =
            std::chrono::duration<double, std::micro>(Clock::now() - start)
                .count();
        const double per_update = elapsed_us / kIterations;
        std::printf("%-22s %6.2f us/update\n", name, per_update);
        CHECK(per_update < 100.0);
    };

    control::BldcSensorlessConfig bldc_config;
    bldc_config.pole_pairs = 2;
    bldc_config.minimum_speed_rad_s = 10.0;
    bldc_config.maximum_speed_rad_s = 300.0;
    control::BldcSensorlessObserver bldc(bldc_config);
    hal::PhaseVoltageSample sample;
    sample.valid = true;
    sample.voltage[0] = 5.0;
    sample.voltage[1] = -2.0;
    sample.voltage[2] = -3.0;
    measure("bldc_sensorless", [&](int n) {
        return bldc.update(sample, 0.001, n % 6)
            .electrical_angle_rad;
    });

    control::WoundFieldInjectionConfig injection;
    injection.stator_inductance_h = 0.02;
    injection.field_inductance_h = 0.04;
    injection.field_resistance_ohm = 2.0;
    injection.field_mutual_inductance_h = 0.018;
    control::WoundFieldInjectionObserver wfsm(injection);
    measure("wfsm_injection", [&](int n) {
        const double t = static_cast<double>(n) * 0.0001;
        const double current = 1.0 + 0.2 * std::sin(125.66 * t);
        const double theta = 0.001 * t;
        return wfsm.update(-0.9 * std::sin(125.66 * t) * std::cos(theta),
                           -0.9 * std::sin(125.66 * t) * std::sin(theta),
                           current, 2.4, 0.0001, true)
            .position_rad;
    });

    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    control::SrmInjectionConfig injection_config;
    injection_config.phase_count = 3;
    injection_config.rotor_teeth = 6;
    control::SrmInjectionObserver srm_injection(injection_config, flux_map);
    std::array<double, 8> inductances{};
    std::array<bool, 8> measured{};
    for (int k = 0; k < 3; ++k) {
        const double offset = motors::kTwoPi * k / 18.0;
        inductances[static_cast<std::size_t>(k)] =
            flux_map->dflux_dcurrent(0.5, 0.4 - offset);
        measured[static_cast<std::size_t>(k)] = true;
    }
    measure("srm_injection", [&](int) {
        return srm_injection.update(inductances, measured, 0.01, true)
            .position_rad;
    });

    control::SrmFluxObserverConfig flux_config;
    flux_config.phase_count = 3;
    flux_config.rotor_teeth = 6;
    control::SrmFluxObserver srm_flux(flux_config, flux_map);
    std::array<double, 8> currents{0.5, 0.0, 0.3};
    std::array<double, 8> voltages{24.0, 0.0, 24.0};
    std::array<bool, 8> active{true, false, true};
    measure("srm_flux", [&](int) {
        return srm_flux.update(currents, voltages, active, 0.0001, true)
            .position_rad;
    });

    control::InductionMrsConfig induction_config;
    induction_config.maximum_speed_rad_s = 400.0;
    control::InductionMrsObserver mras(induction_config);
    measure("induction_mras", [&](int n) {
        const double t = static_cast<double>(n) * 0.0001;
        return mras.update(10.0 * std::cos(100.0 * t),
                           10.0 * std::sin(100.0 * t),
                           2.0 * std::cos(100.0 * t),
                           2.0 * std::sin(100.0 * t), 100.0, 0.0001, true)
            .speed_rad_s;
    });

    control::SrmPulseConfig pulse_config;
    pulse_config.phase_count = 3;
    control::SrmPulseSequencer sequencer(pulse_config);
    std::array<double, 8> pulse_current{};
    measure("srm_pulse_sequencer", [&](int) {
        return sequencer.update(pulse_current, 24.0, 0.0001, true)
            .active_phase;
    });

    control::SrmStartupConfig startup_config;
    startup_config.phase_count = 3;
    startup_config.rotor_teeth = 6;
    startup_config.measure_timeout_s = 0.5;
    startup_config.maximum_position_age_s = 0.6;
    control::SrmLowSpeedStartup startup(startup_config);
    std::array<double, 8> startup_current{};
    startup_current[0] = 0.4;
    measure("srm_startup", [&](int n) {
        return startup
            .update(startup_current, 0.4, true, 1.0, (n % 50) == 0, 0.5,
                    0.0001)
            .speed_rad_s;
    });

    std::printf("sizes: bldc=%zu wfsm=%zu srm_inj=%zu srm_flux=%zu "
                "mras=%zu sequencer=%zu startup=%zu bytes (sink=%.1f)\n",
                sizeof(bldc), sizeof(wfsm), sizeof(srm_injection),
                sizeof(srm_flux), sizeof(mras), sizeof(sequencer),
                sizeof(startup), sink);
    CHECK(sizeof(bldc) < 4096);
    CHECK(sizeof(srm_injection) < 4096);
    CHECK(sizeof(startup) < 4096);
}

TEST(bench_srm_sensorless_starts_from_standstill) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    FamilyBench bench(srm_startup_bench_config(flux_map));
    wait_for_srm_standstill_estimate(bench);
    bench.start_speed(90.0);
    bench.advance_ms(9000);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(bench.plant_speed_rad_s() > 8.0);
    const auto estimate = bench.srm_injection_estimate();
    CHECK(estimate.position_valid);
    const double pitch = motors::kTwoPi / 6.0;
    // Tolerance: a quarter of a tooth pitch is the largest position error the
    // zero-order prediction can leave at the configured acceleration, and it
    // is below half the 0,497 rad mechanical conduction window.
    const double error = std::remainder(
        bench.srm_startup_position_rad() - bench.plant_position_rad(), pitch);
    CHECK(std::abs(error) < 0.1);
}

TEST(bench_srm_sensorless_starts_in_reverse_from_offset_position) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    FamilyBench bench(srm_startup_bench_config(flux_map));
    bench.inject_rotor_angle(0.3);
    wait_for_srm_standstill_estimate(bench);
    bench.start_speed(-90.0);
    bench.advance_ms(8000);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(bench.plant_speed_rad_s() < -8.0);
    const auto estimate = bench.srm_injection_estimate();
    CHECK(estimate.position_valid);
    const double pitch = motors::kTwoPi / 6.0;
    const double error = std::remainder(
        bench.srm_startup_position_rad() - bench.plant_position_rad(), pitch);
    CHECK(std::abs(error) < 0.1);
}

TEST(bench_srm_sensorless_start_rejects_load) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    FamilyBench bench(srm_startup_bench_config(flux_map));
    bench.inject_rotor_angle(0.9);
    wait_for_srm_standstill_estimate(bench);
    bench.start_speed(90.0);
    bench.advance_ms(8000);
    const double speed_before = bench.plant_speed_rad_s();
    bench.set_load_torque(0.002);
    bench.advance_ms(2000);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(speed_before > 6.0);
    CHECK(bench.plant_speed_rad_s() > 6.0);
}

TEST(bench_srm_sensorless_start_stops_on_mechanical_jam) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    FamilyBench bench(srm_startup_bench_config(flux_map));
    bench.inject_rotor_angle(0.3);
    wait_for_srm_standstill_estimate(bench);
    bench.inject_rotor_lock(true);
    bench.start_speed(90.0);
    bench.advance_ms(3000);
    // The blocked start must end in a latched protection, not in repeated
    // torque bursts or a runaway estimate.
    CHECK(bench.snapshot().state == state::State::Fault);
    CHECK(bench.snapshot().protection_latched);
    const protection::ProtectionId id = bench.protection().latched_id;
    CHECK(id == protection::ProtectionId::Stall ||
          id == protection::ProtectionId::StartupFault);
    CHECK(std::abs(bench.plant_speed_rad_s()) < 1.0e-6);
    const auto startup = bench.srm_startup_state();
    CHECK(!startup.driving);
    CHECK(startup.duty[0] == 0.0 && startup.duty[1] == 0.0 &&
          startup.duty[2] == 0.0);
    // Release the jam, restore the encoder and rearm explicitly; the fault
    // must not clear by itself.
    bench.inject_rotor_lock(false);
    bench.inject_encoder_loss(false);
    bench.advance_ms(10);
    CHECK(bench.snapshot().protection_latched);
    bench.reset();
    bench.advance_ms(20);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(bench.snapshot().state == state::State::Ready ||
          bench.snapshot().state == state::State::Disabled);
}

TEST(bench_srm_sensorless_start_keeps_probing_when_flux_is_incoherent) {
    // The flux observer is not coherent with the validated probing estimate
    // for a sustained window at 6 rad/s (its angle does not stay within
    // 0,1 rad and its speed sign is not stable), so the start must not hand
    // over to it. It remains in the validated hybrid mode without oscillating
    // between observers and without spurious protections.
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    for (const double command : {90.0, -90.0}) {
        FamilyBenchConfig config = srm_startup_bench_config(flux_map);
        config.srm_startup_handover_speed_rad_s = 6.0;
        FamilyBench bench(config);
        bench.inject_rotor_angle(0.3);
        wait_for_srm_standstill_estimate(bench);
        bench.start_speed(command);
        bool handed_over = false;
        int transitions = 0;
        bool last = false;
        for (int n = 0; n < 8000; ++n) {
            bench.advance_ms(1);
            const bool done = bench.srm_startup_finished();
            if (done != last) ++transitions;
            last = done;
            handed_over = handed_over || done;
        }
        CHECK(!handed_over);
        CHECK(transitions == 0);
        CHECK(bench.snapshot().state == state::State::Running);
        CHECK(!bench.snapshot().protection_latched);
        CHECK(bench.plant_speed_rad_s() * command > 0.0);
        CHECK(std::abs(bench.plant_speed_rad_s()) > 8.5);
    }
}

TEST(srm_startup_stops_without_a_fresh_valid_estimate) {
    control::SrmStartupConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.target_current_a = 0.5;
    config.drive_time_s = 0.005;
    config.settle_time_s = 0.0;
    config.measure_time_s = 0.001;
    config.measure_timeout_s = 0.01;
    config.maximum_position_age_s = 0.05;
    control::SrmLowSpeedStartup startup(config);
    std::array<double, 8> current{};
    current[0] = 0.4;
    bool drove = false;
    control::SrmStartupOutput output;
    for (int n = 0; n < 20; ++n) {
        output = startup.update(current, 0.0, true, 1.0, false, 0.5, 0.001);
        drove = drove || output.driving;
        for (const double duty : output.duty) {
            CHECK(duty == 0.0);
        }
    }
    CHECK(!drove);
    CHECK(output.fault == control::SrmStartupFault::EstimateLost);
    CHECK(!output.position_valid);
    CHECK(!output.speed_valid);
}

TEST(srm_startup_rejects_rejected_and_expired_estimates) {
    control::SrmStartupConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.target_current_a = 0.5;
    config.drive_time_s = 0.002;
    config.settle_time_s = 0.0;
    config.measure_time_s = 0.0;
    config.measure_timeout_s = 0.02;
    config.maximum_position_age_s = 0.05;
    std::array<double, 8> current{};
    current[0] = 0.4;
    {
        // A position jump that no plausible speed can explain is rejected,
        // invalidates the estimate and safely stops the bursts.
        control::SrmLowSpeedStartup startup(config);
        (void)startup.update(current, 0.2, true, 1.0, true, 0.5, 0.001);
        const control::SrmStartupOutput jump = startup.update(
            current, 0.7, true, 1.0, true, 0.5, 0.001);
        CHECK(jump.fault == control::SrmStartupFault::Incoherent);
        CHECK(!jump.speed_valid);
        CHECK(!jump.driving);
        for (const double duty : jump.duty) CHECK(duty == 0.0);
    }
    {
        // A coherent slow movement is accepted and the direction-aware speed
        // is coherent with it.
        control::SrmLowSpeedStartup startup(config);
        (void)startup.update(current, 0.2, true, 1.0, true, 0.5, 0.001);
        const control::SrmStartupOutput second = startup.update(
            current, 0.205, true, 1.0, true, 0.5, 0.005);
        CHECK(second.fault == control::SrmStartupFault::None);
        CHECK(second.speed_valid);
        CHECK_NEAR(second.speed_rad_s, 1.0, 0.01);
    }
    {
        // The accepted position expires: an old value can never keep
        // enabling motion.
        control::SrmLowSpeedStartup startup(config);
        (void)startup.update(current, 0.2, true, 1.0, true, 0.5, 0.001);
        (void)startup.update(current, 0.205, true, 1.0, true, 0.5, 0.005);
        control::SrmStartupOutput output;
        for (int n = 0; n < 20; ++n) {
            output =
                startup.update(current, 0.205, true, 1.0, false, 0.5, 0.005);
        }
        CHECK(output.fault == control::SrmStartupFault::EstimateLost);
        CHECK(!output.speed_valid);
        CHECK(!output.position_valid);
        for (const double duty : output.duty) CHECK(duty == 0.0);
    }
}

TEST(srm_startup_sequencer_alternates_bursts_and_measurement) {
    control::SrmStartupConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.target_current_a = 0.5;
    config.hysteresis_a = 0.05;
    config.drive_time_s = 0.01;
    config.settle_time_s = 0.02;
    config.measure_time_s = 0.001;
    control::SrmLowSpeedStartup startup(config);
    std::array<double, 8> current{};
    const double dt = 0.0001;
    bool saw_measure = false;
    bool saw_settle = false;
    bool saw_drive = false;
    int drives = 0;
    for (int n = 0; n < 1000; ++n) {
        const bool fresh = (n % 80) == 40;
        const auto output =
            startup.update(current, 0.7, true, 1.0, fresh, 0.5, dt);
        if (output.request_measurement) saw_measure = true;
        if (output.driving) {
            saw_drive = true;
            if (output.active_phase >= 0) ++drives;
        } else if (!output.request_measurement) {
            saw_settle = true;
        }
        for (int k = 0; k < 3; ++k) {
            const double v = output.duty[static_cast<std::size_t>(k)] * 24.0;
            current[static_cast<std::size_t>(k)] +=
                (v - 0.5 * current[static_cast<std::size_t>(k)]) / 0.005 * dt;
        }
    }
    CHECK(saw_measure);
    CHECK(saw_drive);
    CHECK(saw_settle);
    CHECK(drives > 3);
}

TEST(srm_flux_observer_synchronize_reseats_state_and_revalidates) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    control::SrmFluxObserverConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.phase_resistance_ohm = 0.5;
    config.flux_leak_rad_s = 0.001;
    control::SrmFluxObserver observer(config, flux_map);
    const double pitch = motors::kTwoPi / 6.0;
    const double speed = 10.0;
    double theta = 0.2;
    std::array<double, 8> currents{};
    std::array<double, 8> voltages{};
    std::array<bool, 8> active{};
    const auto step = [&](int n) {
        const double t = static_cast<double>(n) * 0.0001;
        const double current = 1.0 - std::exp(-t / 0.002);
        const double current_rate = 500.0 * std::exp(-t / 0.002);
        for (int k = 0; k < 3; ++k) {
            const double offset = motors::kTwoPi * k / 18.0;
            const double angle = theta - offset;
            currents[static_cast<std::size_t>(k)] = current;
            active[static_cast<std::size_t>(k)] = true;
            voltages[static_cast<std::size_t>(k)] =
                0.5 * current +
                flux_map->dflux_dcurrent(current, angle) * current_rate +
                flux_map->dflux_dtheta(current, angle) * speed;
        }
        theta = motors::wrap_angle(theta + speed * 0.0001);
        return observer.update(currents, voltages, active, 0.0001, true);
    };
    for (int n = 0; n < 10000; ++n) (void)step(n);
    // Re-seat on a trusted external estimate: the state is continuous, but
    // validity is re-earned with fresh measurements.
    observer.synchronize(0.0, 0.0);
    CHECK(!observer.estimate().position_valid);
    CHECK_NEAR(observer.estimate().position_rad, 0.0, 1.0e-9);
    CHECK_NEAR(observer.estimate().speed_rad_s, 0.0, 1.0e-9);
    control::SrmFluxEstimate estimate;
    for (int n = 10000; n < 40000; ++n) estimate = step(n);
    CHECK(estimate.position_valid);
    CHECK(std::abs(std::remainder(estimate.position_rad - theta, pitch)) <
          0.05);
    CHECK(std::abs(estimate.speed_rad_s - speed) < 0.5);
}

TEST(srm_flux_observer_tracks_position_modulo_pitch_and_speed) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    control::SrmFluxObserverConfig config;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.phase_resistance_ohm = 0.5;
    config.flux_leak_rad_s = 0.001;
    control::SrmFluxObserver observer(config, flux_map);
    std::array<double, 8> currents{};
    std::array<double, 8> voltages{};
    std::array<bool, 8> active{};
    const double pitch = motors::kTwoPi / 6.0;
    double theta = 0.2;
    const double speed = 10.0;
    control::SrmFluxEstimate estimate;
    for (int n = 0; n < 30000; ++n) {
        const double t = static_cast<double>(n) * 0.0001;
        const double current = 1.0 - std::exp(-t / 0.002);
        const double current_rate = 500.0 * std::exp(-t / 0.002);
        for (int k = 0; k < 3; ++k) {
            const double offset =
                motors::kTwoPi * static_cast<double>(k) / (3.0 * 6.0);
            const double angle = theta - offset;
            currents[static_cast<std::size_t>(k)] = current;
            active[static_cast<std::size_t>(k)] = true;
            voltages[static_cast<std::size_t>(k)] =
                0.5 * current +
                flux_map->dflux_dcurrent(current, angle) * current_rate +
                flux_map->dflux_dtheta(current, angle) * speed;
        }
        estimate = observer.update(currents, voltages, active, 0.0001, true);
        theta = motors::wrap_angle(theta + speed * 0.0001);
    }
    CHECK(estimate.position_valid);
    CHECK(std::abs(std::remainder(estimate.position_rad - theta, pitch)) <
          0.05);
    CHECK(std::abs(estimate.speed_rad_s - speed) < 0.05 * speed);

    // No excited phase: position is unavailable.
    control::SrmFluxObserver idle(config, flux_map);
    std::array<double, 8> zero{};
    std::array<bool, 8> off{};
    auto idle_estimate = idle.update(zero, zero, off, 0.0001, true);
    for (int n = 0; n < 100; ++n) {
        idle_estimate = idle.update(zero, zero, off, 0.0001, true);
    }
    CHECK(!idle_estimate.position_valid);
    CHECK(!idle_estimate.observable);
}

TEST(bench_srm_sensorless_holds_speed_after_encoder_loss) {
    auto flux_map =
        std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
    ControllerConfig controller =
        base_config(MotorFamily::Srm, Variant::SrmAnalyticMap);
    controller.phase_count = 3;
    controller.rotor_teeth = 6;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 0.7;
    controller.srm_turn_on_rad = motors::kPi;
    controller.srm_turn_off_rad = 1.95 * motors::kPi;
    controller.srm_current_hysteresis_a = 0.03;
    controller.speed_filter_time_s = 0.003;
    FamilyBenchConfig config = bench_config(srm_motor(flux_map), controller);
    config.control_period_ns = 100'000;
    config.sensorless_observer = true;
    config.srm_flux_map = flux_map;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(90.0);
    bench.advance_ms(1500);
    CHECK(bench.srm_observer_estimate().position_valid);
    CHECK(std::abs(bench.srm_observer_estimate().speed_rad_s -
                   control::rpm_to_rad_s(90.0)) <
          20.0);

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(1000);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 90.0, 20.0);
    CHECK(bench.snapshot().state == state::State::Running);
}

TEST(bench_scurve_position_profile_reaches_target) {
    ControllerConfig controller =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    controller.mode = ControlMode::Position;
    controller.position_profile.maximum_speed_rad_s = 4.0;
    controller.position_profile.acceleration_rad_s2 = 10.0;
    controller.position_profile.deceleration_rad_s2 = 10.0;
    controller.position_profile.jerk_rad_s3 = 40.0;
    controller.position_profile.tolerance_rad = 1.0e-3;
    controller.position_gain_rad_s_per_rad = 8.0;
    FamilyBench bench(bench_config(dc_motor(0.0), controller));
    bench.enable();
    bench.advance_ms(10);
    bench.set_position_target(1.0);
    bench.advance_ms(3000);
    CHECK(bench.snapshot().state != state::State::Fault);
    CHECK(bench.snapshot().enabled);
    CHECK(!bench.snapshot().protection_latched);
    CHECK_NEAR(bench.snapshot().position_rad, 1.0, 0.01);
    CHECK_NEAR(bench.snapshot().position_reference_rad, 1.0, 1.0e-3);
}

TEST(six_step_commutation_sequence_is_120_degrees) {
    const auto sector0 = control::six_step_duties(0.0, 1.0);
    CHECK_NEAR(sector0[0], 1.0, 1.0e-12);
    CHECK_NEAR(sector0[1], 0.0, 1.0e-12);
    CHECK_NEAR(sector0[2], 0.5, 1.0e-12);
    const auto sector1 = control::six_step_duties(motors::kPi / 3.0 + 0.01, 1.0);
    CHECK_NEAR(sector1[0], 1.0, 1.0e-12);
    CHECK_NEAR(sector1[2], 0.0, 1.0e-12);
    CHECK_NEAR(sector1[1], 0.5, 1.0e-12);
    const auto reversed = control::six_step_duties(0.0, -1.0);
    bool complement = true;
    for (std::size_t k = 0; k < 3; ++k) {
        if (std::abs(reversed[k] - (1.0 - sector0[k])) > 1.0e-12) {
            complement = false;
        }
    }
    CHECK(complement);
}

TEST(stepper_microstep_vector_is_sinusoidal) {
    const auto duties = control::stepper_phase_duties(0.0, 2, 1.0, false);
    CHECK_NEAR(duties[0], 1.0, 1.0e-12);
    CHECK_NEAR(duties[1], 0.5, 1.0e-12);
    const auto quadrature =
        control::stepper_phase_duties(motors::kPi / 2.0, 2, 1.0, false);
    CHECK_NEAR(quadrature[0], 0.5, 1.0e-12);
    CHECK_NEAR(quadrature[1], 1.0, 1.0e-12);
    const auto unipolar =
        control::stepper_phase_duties(-motors::kPi / 2.0, 2, 1.0, true);
    CHECK_NEAR(unipolar[0], 0.0, 1.0e-9);
    CHECK_NEAR(unipolar[1], 1.0, 1.0e-9);
}

TEST(srm_phase_window_selects_expected_phase) {
    CHECK(control::srm_phase_active(0.0, 0, 3, 6, 0.0, motors::kPi / 3.0));
    CHECK(!control::srm_phase_active(motors::kPi / 6.0, 0, 3, 6, 0.0,
                                     motors::kPi / 3.0));
    CHECK(control::srm_phase_active(0.0, 1, 3, 6, -motors::kTwoPi / 3.0,
                                    -motors::kPi / 3.0 + 0.01));
}

TEST(mtpa_produces_negative_d_current_for_ipm) {
    ControllerConfig config = base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
    config.current_loop.d_inductance_h = 0.0015;
    config.current_loop.q_inductance_h = 0.0030;
    config.current_loop.flux_linkage_wb = 0.05;
    MotorController controller(config);
    controller.set_enabled(true);
    controller.set_speed_reference_rpm(1000.0);
    FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
    feedback.dq_valid = true;
    const DriveOutput output = controller.update(feedback, 0.001);
    CHECK(output.valid);
    CHECK(controller.snapshot().d_current_reference_a < 0.0);
}

TEST(mtpa_current_allocation_respects_vector_limit_and_optimality) {
    constexpr double flux = 0.05;
    constexpr double imax = 4.0;
    constexpr int pole_pairs = 2;

    auto run_case = [&](double ld, double lq, Variant variant,
                        double torque_reference) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, variant);
        config.pole_pairs = pole_pairs;
        config.phase_count = 3;
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 1.5 * pole_pairs * flux;
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        const auto& snapshot = controller.snapshot();
        const double d = snapshot.d_current_reference_a;
        const double q = snapshot.q_current_reference_a;
        CHECK(std::isfinite(d));
        CHECK(std::isfinite(q));
        CHECK(std::hypot(d, q) <= imax + 1.0e-9);
        const double expected_torque =
            1.5 * pole_pairs *
            (flux * q + (ld - lq) * d * q);
        CHECK_NEAR(snapshot.torque_estimate_nm, expected_torque, 1.0e-9);
        return std::tuple<double, double, double>(
            d, q, snapshot.torque_estimate_nm);
    };

    auto maximum_torque_on_circle = [&](double ld, double lq) {
        double best = -1.0e300;
        constexpr int kSamples = 36000;
        for (int k = 0; k < kSamples; ++k) {
            const double angle =
                2.0 * 3.14159265358979323846 * k / kSamples;
            const double d = imax * std::cos(angle);
            const double q = imax * std::sin(angle);
            const double torque =
                1.5 * pole_pairs *
                (flux * q + (ld - lq) * d * q);
            best = std::max(best, torque);
        }
        return best;
    };

    // SPM: no saliency, MTPA is id=0, iq=Imax.
    const auto spm = run_case(0.002, 0.002, Variant::PmsmSurfaceMounted,
                              1.0e9);
    CHECK_NEAR(std::get<0>(spm), 0.0, 1.0e-12);
    CHECK_NEAR(std::get<1>(spm), imax, 1.0e-9);
    CHECK_NEAR(std::get<2>(spm), maximum_torque_on_circle(0.002, 0.002),
               1.0e-4);

    // IPM with positive saliency (Lq > Ld): id < 0 at the current limit.
    const auto ipm = run_case(0.0015, 0.0030, Variant::PmsmInterior, 1.0e9);
    CHECK(std::get<0>(ipm) < 0.0);
    CHECK(std::get<1>(ipm) > 0.0);
    CHECK(std::get<1>(ipm) < imax);
    CHECK_NEAR(std::hypot(std::get<0>(ipm), std::get<1>(ipm)), imax,
               1.0e-9);
    CHECK_NEAR(std::get<2>(ipm), maximum_torque_on_circle(0.0015, 0.0030),
               1.0e-4);

    // Negative saliency (Ld > Lq): the d-axis current changes sign and the
    // allocation remains on the MTPA locus and inside the current circle.
    const auto inverse =
        run_case(0.0030, 0.0015, Variant::PmsmInterior, 1.0e9);
    CHECK(std::get<0>(inverse) > 0.0);
    CHECK(std::get<1>(inverse) > 0.0);
    CHECK_NEAR(std::hypot(std::get<0>(inverse), std::get<1>(inverse)), imax,
               1.0e-9);
    CHECK_NEAR(std::get<2>(inverse),
               maximum_torque_on_circle(0.0030, 0.0015), 1.0e-4);

    // Reachable demand: the MTPA vector is below the circle and the
    // electromagnetic torque estimate matches the requested torque.
    const double reachable_torque = 0.5 * 1.5 * pole_pairs * flux * imax;
    const auto reachable = run_case(0.0015, 0.0030, Variant::PmsmInterior,
                                    reachable_torque);
    CHECK(std::hypot(std::get<0>(reachable), std::get<1>(reachable)) < imax);
    CHECK_NEAR(std::get<2>(reachable), reachable_torque, 1.0e-9);

    // Negative torque uses the symmetric MTPA allocation.
    const auto negative = run_case(0.0015, 0.0030, Variant::PmsmInterior,
                                   -1.0e9);
    CHECK(std::get<1>(negative) < 0.0);
    CHECK_NEAR(std::get<2>(negative), -std::get<2>(ipm), 1.0e-9);

    // Zero torque has no residual current.
    const auto zero = run_case(0.0015, 0.0030, Variant::PmsmInterior, 0.0);
    CHECK_NEAR(std::get<0>(zero), 0.0, 1.0e-12);
    CHECK_NEAR(std::get<1>(zero), 0.0, 1.0e-12);
    CHECK_NEAR(std::get<2>(zero), 0.0, 1.0e-12);
}

TEST(mtpa_numerical_stability_near_degenerate_parameters) {
    auto run_case = [&](double flux, double ld, double lq, double imax,
                        double q_desired, double kt) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = kt;
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(q_desired * kt);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        return std::tuple<double, double>(
            controller.snapshot().d_current_reference_a,
            controller.snapshot().q_current_reference_a);
    };

    auto stable_reference = [](double flux, double ld, double lq, double q) {
        const long double s =
            static_cast<long double>(lq) - static_cast<long double>(ld);
        const long double ql = static_cast<long double>(q);
        const long double fl = static_cast<long double>(flux);
        const long double denominator =
            fl + std::hypot(fl, 2.0L * std::abs(s) * std::abs(ql));
        return static_cast<double>(-2.0L * s * ql * ql / denominator);
    };

    // Near-zero positive saliency with large flux: the old difference
    // lambda/(2s)-sqrt(...) cancels to zero in double precision.
    {
        const double flux = 10.0;
        const double ld = 0.001;
        const double lq = 0.001 + 1.0e-9;
        const double q = 0.01;
        const auto result = run_case(flux, ld, lq, 1.0, q, 30.0);
        const double d = std::get<0>(result);
        const double reference =
            stable_reference(flux, ld, lq, std::get<1>(result));
        CHECK(d < 0.0);
        CHECK(std::isfinite(d));
        CHECK_NEAR(d, reference, 1.0e-18);
    }

    // Near-zero negative saliency: the stable form must remain positive.
    {
        const double flux = 10.0;
        const double ld = 0.001 + 1.0e-9;
        const double lq = 0.001;
        const double q = 0.01;
        const auto result = run_case(flux, ld, lq, 1.0, q, 30.0);
        const double d = std::get<0>(result);
        const double reference =
            stable_reference(flux, ld, lq, std::get<1>(result));
        CHECK(d > 0.0);
        CHECK_NEAR(d, reference, 1.0e-18);
    }

    // Zero saliency: id must be exactly zero and finite.
    {
        const auto result = run_case(0.05, 0.002, 0.002, 4.0, 0.01, 0.15);
        CHECK_NEAR(std::get<0>(result), 0.0, 1.0e-15);
        CHECK(std::isfinite(std::get<1>(result)));
    }

    // Boundary intersection with negligible saliency: the old r^2-lambda^2
    // form collapses to zero; the stable form stays on the current circle.
    {
        const double flux = 10.0;
        const double ld = 0.001;
        const double lq = 0.001 + 1.0e-9;
        const double imax = 1.0;
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 30.0;
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(1.0e9);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        const double d = controller.snapshot().d_current_reference_a;
        const double q = controller.snapshot().q_current_reference_a;
        CHECK(std::hypot(d, q) > 0.999999);
        CHECK(std::hypot(d, q) <= imax + 1.0e-12);
        const long double s = static_cast<long double>(lq - ld);
        const long double fl = static_cast<long double>(flux);
        const long double il = static_cast<long double>(imax);
        const long double r =
            0.5L * (fl + std::hypot(fl, std::sqrt(8.0L) *
                                         std::abs(s) * il));
        const double d_ref = static_cast<double>(-s * il * il / r);
        const double q_ref = static_cast<double>(
            il * std::sqrt((r + fl) / (2.0L * r)));
        CHECK_NEAR(d, d_ref, 1.0e-15);
        CHECK_NEAR(q, q_ref, 1.0e-15);
        CHECK(d < 0.0);
        CHECK(q > 0.999);
    }

    // Flux near zero: the reluctance limit is finite and avoids 0/0.
    {
        const double flux = 1.0e-9;
        const double ld = 0.001;
        const double lq = 0.002;
        const double q = 0.01;
        const auto result = run_case(flux, ld, lq, 1.0, q, 3.0e-9);
        CHECK(std::isfinite(std::get<0>(result)));
        CHECK(std::isfinite(std::get<1>(result)));
        CHECK(std::get<0>(result) < 0.0);
    }

    // Invalid flux and non-finite parameters are rejected, not replaced by
    // fictitious references.
    for (double bad_flux : {0.0, -0.1}) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
        config.current_loop.flux_linkage_wb = bad_flux;
        bool threw = false;
        try {
            MotorController controller(config);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
    }

    {
        control::CurrentLoopConfig config;
        config.d_inductance_h = std::numeric_limits<double>::infinity();
        bool threw = false;
        try {
            control::CurrentLoop loop(config);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
    }
}

TEST(torque_demand_mtpa_optimality_and_saturation) {
    constexpr double flux = 0.05;
    constexpr double pole_pairs = 2;
    constexpr double imax = 4.0;

    struct TorqueResult {
        double d = 0.0;
        double q = 0.0;
        double requested = 0.0;
        double estimate = 0.0;
    };

    auto run = [&](double ld, double lq, Variant variant,
                   double torque_reference) {
        ControllerConfig config = base_config(MotorFamily::Pmsm, variant);
        config.pole_pairs = pole_pairs;
        config.phase_count = 3;
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 1.5 * pole_pairs * flux;
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        TorqueResult result;
        result.d = controller.snapshot().d_current_reference_a;
        result.q = controller.snapshot().q_current_reference_a;
        result.requested = controller.snapshot().torque_reference_nm;
        result.estimate = controller.snapshot().torque_estimate_nm;
        return result;
    };

    auto kkt_relative_residual = [&](double ld, double lq,
                                     const TorqueResult& result) {
        const double a = 1.5 * pole_pairs;
        const double dtdd = a * (ld - lq) * result.q;
        const double dtdq = a * (flux + (ld - lq) * result.d);
        const double residual =
            result.d * dtdq - result.q * dtdd;
        const double scale = std::abs(result.d * dtdq) +
                             std::abs(result.q * dtdd) + 1.0e-12;
        return std::abs(residual) / scale;
    };

    auto check_family = [&](double ld, double lq, Variant variant) {
        const TorqueResult saturated = run(ld, lq, variant, 1.0e9);
        const double tmax = saturated.requested;
        CHECK(tmax > 0.0);
        CHECK_NEAR(std::hypot(saturated.d, saturated.q), imax, 1.0e-9);
        CHECK_NEAR(saturated.estimate, tmax, 1.0e-9);
        CHECK(kkt_relative_residual(ld, lq, saturated) < 1.0e-9);

        const double fractions[] = {0.0, 0.1, 0.5, 0.9, 1.0, 1.2};
        for (double fraction : fractions) {
            const TorqueResult positive =
                run(ld, lq, variant, fraction * tmax);
            const double expected = std::min(fraction, 1.0) * tmax;
            CHECK_NEAR(positive.requested, expected, 1.0e-12 * tmax);
            CHECK_NEAR(positive.estimate, expected, 1.0e-9 * tmax);
            CHECK(std::hypot(positive.d, positive.q) <= imax + 1.0e-9);
            CHECK(kkt_relative_residual(ld, lq, positive) < 1.0e-8);
            if (fraction < 1.0) {
                CHECK(std::hypot(positive.d, positive.q) < imax);
            } else {
                CHECK_NEAR(std::hypot(positive.d, positive.q), imax,
                           1.0e-9);
            }

            const TorqueResult negative =
                run(ld, lq, variant, -fraction * tmax);
            CHECK_NEAR(negative.requested, -expected, 1.0e-12 * tmax);
            CHECK_NEAR(negative.estimate, -expected, 1.0e-9 * tmax);
            CHECK(kkt_relative_residual(ld, lq, negative) < 1.0e-8);
        }
        CHECK_NEAR(run(ld, lq, variant, 0.0).estimate, 0.0, 1.0e-12);
    };

    check_family(0.002, 0.002, Variant::PmsmSurfaceMounted);
    check_family(0.0015, 0.0030, Variant::PmsmInterior);
    check_family(0.0030, 0.0015, Variant::PmsmInterior);

    // Independent Newton solution of the two optimality equations:
    // Te(id,iq)=Treq and d*Te_q - q*Te_d = 0. It checks the allocation
    // without using a finite angular grid.
    {
        const double ld = 0.0015;
        const double lq = 0.0030;
        const TorqueResult saturated =
            run(ld, lq, Variant::PmsmInterior, 1.0e9);
        const double target = 0.6 * saturated.requested;
        const TorqueResult allocated =
            run(ld, lq, Variant::PmsmInterior, target);
        CHECK_NEAR(allocated.estimate, target, 1.0e-9);

        const double a = 1.5 * pole_pairs;
        const double delta_l = ld - lq;
        auto torque = [&](double d, double q) {
            return a * (flux * q + delta_l * d * q);
        };
        auto dtdd = [&](double q) { return a * delta_l * q; };
        auto dtdq = [&](double d) { return a * (flux + delta_l * d); };
        auto f2 = [&](double d, double q) {
            return d * dtdq(d) - q * dtdd(q);
        };
        auto df2dd = [&](double d, double) {
            return dtdq(d) + d * a * delta_l;
        };
        auto df2dq = [&](double, double q) {
            return -dtdd(q) - q * a * delta_l;
        };

        double d = 0.8 * allocated.d;
        double q = 0.8 * allocated.q;
        bool converged = false;
        for (int iteration = 0; iteration < 40; ++iteration) {
            const double f1 = torque(d, q) - target;
            const double f2v = f2(d, q);
            const double j11 = dtdd(q);
            const double j12 = dtdq(d);
            const double j21 = df2dd(d, q);
            const double j22 = df2dq(d, q);
            const double det = j11 * j22 - j12 * j21;
            if (std::abs(det) < 1.0e-18) break;
            const double dd = (-f1 * j22 + j12 * f2v) / det;
            const double dq = (-j11 * f2v + j21 * f1) / det;
            d += dd;
            q += dq;
            if (std::abs(dd) + std::abs(dq) < 1.0e-13) {
                converged = true;
                break;
            }
        }
        CHECK(converged);
        CHECK_NEAR(d, allocated.d, 1.0e-8);
        CHECK_NEAR(q, allocated.q, 1.0e-8);
    }
}

TEST(pmsm_field_weakening_and_voltage_envelope) {
    struct Point {
        double d = 0.0;
        double q = 0.0;
        double torque = 0.0;
        double current = 0.0;
        double voltage = 0.0;
        bool valid = false;
        bool saturated = false;
    };
    constexpr double flux = 0.05;
    constexpr double pole_pairs = 2;
    constexpr double resistance = 0.5;

    auto run = [&](double ld, double lq, double imax, double bus,
                   double speed_rpm, double torque_reference,
                   double minimum_d = -1.0e9) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
        config.pole_pairs = pole_pairs;
        config.phase_count = 3;
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 1.5 * pole_pairs * flux;
        config.minimum_d_current_a = minimum_d;
        config.current_loop.stator_resistance_ohm = resistance;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_rpm = speed_rpm;
        feedback.bus_voltage_v = bus;
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        const auto& snapshot = controller.snapshot();
        Point point;
        point.d = snapshot.d_current_reference_a;
        point.q = snapshot.q_current_reference_a;
        point.torque = snapshot.torque_estimate_nm;
        point.current = std::hypot(point.d, point.q);
        const double we =
            pole_pairs * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double vd = resistance * point.d - we * lq * point.q;
        const double vq =
            resistance * point.q + we * (ld * point.d + flux);
        point.voltage = std::hypot(vd, vq);
        point.valid = output.valid;
        point.saturated = output.saturated;
        return point;
    };

    const double vmax24 = 0.5 * 24.0 * control::kSvmLinearLimit;
    // SPM: below base speed the MTPA point is id=0.
    const Point spm_low = run(0.002, 0.002, 4.0, 24.0, 300.0, 0.2);
    CHECK(spm_low.valid);
    CHECK_NEAR(spm_low.d, 0.0, 1e-9);
    CHECK(spm_low.voltage <= vmax24 + 1e-6);
    // SPM: field weakening at 1500 rpm, reachable torque.
    const Point spm_fw = run(0.002, 0.002, 4.0, 24.0, 1500.0, 0.05);
    CHECK(spm_fw.valid);
    CHECK(spm_fw.d < -0.5);
    CHECK_NEAR(spm_fw.torque, 0.05, 1e-6);
    CHECK(spm_fw.current <= 4.0 + 1e-9);
    CHECK(spm_fw.voltage <= vmax24 + 1e-6);
    // Zero torque at the same speed still needs field weakening.
    const Point spm_zero = run(0.002, 0.002, 4.0, 24.0, 1500.0, 0.0);
    CHECK(spm_zero.valid);
    CHECK(spm_zero.d < -0.5);
    CHECK_NEAR(spm_zero.q, 0.0, 1e-9);
    CHECK(spm_zero.voltage <= vmax24 + 1e-6);

    // IPM with positive saliency: 0.2 N m is reachable at 1200 rpm.
    const Point ipm_fw = run(0.0015, 0.0030, 4.0, 24.0, 1200.0, 0.2);
    CHECK(ipm_fw.valid);
    CHECK(ipm_fw.d < 0.0);
    CHECK_NEAR(ipm_fw.torque, 0.2, 1e-6);
    CHECK(ipm_fw.current <= 4.0 + 1e-9);
    CHECK(ipm_fw.voltage <= vmax24 + 1e-6);

    // Negative saliency remains constrained and finite.
    const Point inverse = run(0.0030, 0.0015, 4.0, 24.0, 300.0, 0.2);
    CHECK(inverse.valid);
    CHECK(inverse.d > 0.0);
    CHECK(inverse.current <= 4.0 + 1e-9);
    CHECK(inverse.voltage <= vmax24 + 1e-6);

    // Demagnetization guard: the d-axis current cannot go below -2 A.
    const Point guarded = run(0.002, 0.002, 4.0, 24.0, 1500.0, 0.05, -2.0);
    // The guard prevents the field-weakening current required at this speed;
    // the controller reports no feasible operating point instead of violating
    // the demagnetization limit.
    CHECK(!guarded.valid);

    // No feasible point at very high speed with the reference machine.
    const Point no_solution = run(0.002, 0.002, 4.0, 24.0, 2000.0, 0.1);
    CHECK(!no_solution.valid);
}

TEST(pmsm_mtpv_maximum_torque_and_bus_variation) {
    struct Point {
        double d = 0.0;
        double q = 0.0;
        double torque = 0.0;
        double current = 0.0;
        double voltage = 0.0;
        bool valid = false;
        bool saturated = false;
    };
    constexpr double flux = 0.05;
    constexpr double pole_pairs = 2;
    constexpr double resistance = 0.5;

    auto run = [&](double ld, double lq, double imax, double bus,
                   double speed_rpm, double torque_reference) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmInterior);
        config.pole_pairs = pole_pairs;
        config.phase_count = 3;
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 1.5 * pole_pairs * flux;
        config.current_loop.stator_resistance_ohm = resistance;
        config.current_loop.d_inductance_h = ld;
        config.current_loop.q_inductance_h = lq;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_rpm = speed_rpm;
        feedback.bus_voltage_v = bus;
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        const auto& snapshot = controller.snapshot();
        Point point;
        point.d = snapshot.d_current_reference_a;
        point.q = snapshot.q_current_reference_a;
        point.torque = snapshot.torque_estimate_nm;
        point.current = std::hypot(point.d, point.q);
        const double we =
            pole_pairs * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double vd = resistance * point.d - we * lq * point.q;
        const double vq =
            resistance * point.q + we * (ld * point.d + flux);
        point.voltage = std::hypot(vd, vq);
        point.valid = output.valid;
        point.saturated = output.saturated;
        return point;
    };

    auto kkt_multipliers = [&](double ld, double lq, double speed_rpm,
                               const Point& point, double& lambda,
                               double& mu) {
        const double we =
            pole_pairs * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double delta = ld - lq;
        const double dtdd =
            1.5 * pole_pairs * delta * point.q;
        const double dtdq =
            1.5 * pole_pairs * (flux + delta * point.d);
        const double did2 = 2.0 * point.d;
        const double diq2 = 2.0 * point.q;
        const double vd =
            resistance * point.d - we * lq * point.q;
        const double vq =
            resistance * point.q + we * (ld * point.d + flux);
        const double dvdd = 2.0 * vd * resistance +
                            2.0 * vq * we * ld;
        const double dvdq = 2.0 * vd * (-we * lq) +
                            2.0 * vq * resistance;
        const double det = did2 * dvdq - dvdd * diq2;
        if (std::abs(det) < 1.0e-18) {
            lambda = 0.0;
            mu = 0.0;
            return;
        }
        lambda = (dtdd * dvdq - dvdd * dtdq) / det;
        mu = (did2 * dtdq - dtdd * diq2) / det;
    };

    const double vmax = 0.5 * 24.0 * control::kSvmLinearLimit;
    // SPM MTPV: both the current circle and voltage ellipse are active.
    const Point spm = run(0.002, 0.002, 4.0, 24.0, 1500.0, 1.0e9);
    CHECK(spm.valid);
    CHECK(spm.saturated);
    CHECK(spm.torque > 0.0);
    CHECK_NEAR(spm.current, 4.0, 1e-6);
    CHECK_NEAR(spm.voltage, vmax, 1e-3);
    double lambda = 0.0;
    double mu = 0.0;
    kkt_multipliers(0.002, 0.002, 1500.0, spm, lambda, mu);
    CHECK(lambda >= -1e-9);
    CHECK(mu >= -1e-9);

    // IPM MTPV at 1200 rpm.
    const Point ipm = run(0.0015, 0.0030, 4.0, 24.0, 1200.0, 1.0e9);
    CHECK(ipm.valid);
    CHECK(ipm.saturated);
    CHECK(ipm.torque > 0.0);
    CHECK_NEAR(ipm.current, 4.0, 1e-6);
    CHECK_NEAR(ipm.voltage, vmax, 1e-3);
    kkt_multipliers(0.0015, 0.0030, 1200.0, ipm, lambda, mu);
    CHECK(lambda >= -1e-9);
    CHECK(mu >= -1e-9);

    // Negative torque has symmetric magnitude and the same constraints.
    const Point negative = run(0.002, 0.002, 4.0, 24.0, 1500.0, -1.0e9);
    CHECK(negative.valid);
    CHECK(negative.torque < 0.0);
    CHECK(negative.current <= 4.0 + 1e-9);
    CHECK(negative.voltage <= vmax + 1e-3);

    // Bus variation: the same reachable torque remains feasible and the
    // voltage constraint is respected at each bus voltage.
    for (double bus : {20.0, 24.0, 28.0}) {
        const Point point = run(0.002, 0.002, 4.0, bus, 1200.0, 0.1);
        CHECK(point.valid);
        CHECK_NEAR(point.torque, 0.1, 1e-6);
        const double limit = 0.5 * bus * control::kSvmLinearLimit;
        CHECK(point.voltage <= limit + 1e-6);
        CHECK(point.current <= 4.0 + 1e-9);
    }

    // No feasible point at 2000 rpm with the reference machine.
    const Point unreachable = run(0.002, 0.002, 4.0, 24.0, 2000.0, 0.0);
    CHECK(!unreachable.valid);
}

TEST(pmsm_mtpv_interior_negative_speed_and_continuity) {
    struct Point {
        double d = 0.0;
        double q = 0.0;
        double torque = 0.0;
        double current = 0.0;
        double voltage = 0.0;
        bool valid = false;
        bool voltage_limited = false;
        bool current_limited = false;
    };
    constexpr double flux = 0.05;
    constexpr double pole_pairs = 2;
    constexpr double resistance = 0.5;

    auto run = [&](double imax, double speed_rpm, double torque_reference,
                   double minimum_d = -1.0e9) {
        ControllerConfig config =
            base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
        config.pole_pairs = pole_pairs;
        config.phase_count = 3;
        config.maximum_current_a = imax;
        config.torque_constant_nm_per_a = 1.5 * pole_pairs * flux;
        config.minimum_d_current_a = minimum_d;
        config.current_loop.stator_resistance_ohm = resistance;
        config.current_loop.d_inductance_h = 0.002;
        config.current_loop.q_inductance_h = 0.002;
        config.current_loop.flux_linkage_wb = flux;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
        feedback.speed_rpm = speed_rpm;
        feedback.speed_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        const DriveOutput output = controller.update(feedback, 0.001);
        const auto& snapshot = controller.snapshot();
        Point point;
        point.d = snapshot.d_current_reference_a;
        point.q = snapshot.q_current_reference_a;
        point.torque = snapshot.torque_estimate_nm;
        point.current = std::hypot(point.d, point.q);
        const double we =
            pole_pairs * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double vd = resistance * point.d - we * 0.002 * point.q;
        const double vq =
            resistance * point.q + we * (0.002 * point.d + flux);
        point.voltage = std::hypot(vd, vq);
        point.valid = output.valid;
        point.voltage_limited = snapshot.saturated &&
                                point.voltage >=
                                    0.5 * 24.0 *
                                            control::kSvmLinearLimit *
                                            (1.0 - 1.0e-4);
        point.current_limited = point.current >= imax * (1.0 - 1.0e-6);
        return point;
    };

    auto kkt = [&](double speed_rpm, const Point& point,
                   double& lambda, double& mu) {
        const double we =
            pole_pairs * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double dtdd = 0.0;
        const double dtdq = 1.5 * pole_pairs * flux;
        const double did2 = 2.0 * point.d;
        const double diq2 = 2.0 * point.q;
        const double vd = resistance * point.d - we * 0.002 * point.q;
        const double vq =
            resistance * point.q + we * (0.002 * point.d + flux);
        const double dvdd =
            2.0 * vd * resistance + 2.0 * vq * we * 0.002;
        const double dvdq =
            2.0 * vd * (-we * 0.002) + 2.0 * vq * resistance;
        const double det = did2 * dvdq - dvdd * diq2;
        if (std::abs(det) < 1.0e-18) {
            lambda = 0.0;
            mu = 0.0;
            return;
        }
        lambda = (dtdd * dvdq - dvdd * dtdq) / det;
        mu = (did2 * dtdq - dtdd * diq2) / det;
    };

    const double vmax = 0.5 * 24.0 * control::kSvmLinearLimit;
    // Voltage-limited interior MTPV: high current limit, current not active.
    const Point interior = run(20.0, 1500.0, 1.0e9);
    CHECK(interior.valid);
    CHECK(interior.torque > 0.0);
    CHECK(interior.current < 20.0 - 1.0e-6);
    CHECK_NEAR(interior.voltage, vmax, 1e-3);
    double lambda = 0.0;
    double mu = 0.0;
    kkt(1500.0, interior, lambda, mu);
    CHECK(lambda >= -1e-5);
    CHECK(mu >= -1e-9);
    CHECK(std::abs(lambda) * (20.0 * 20.0 - interior.current * interior.current) <
          1e-3);

    // Current-limited maximum at low speed: voltage is inactive.
    const Point low = run(4.0, 300.0, 1.0e9);
    CHECK(low.valid);
    CHECK(low.torque > 0.0);
    CHECK_NEAR(low.current, 4.0, 1e-6);
    CHECK(low.voltage < vmax - 1e-3);
    kkt(300.0, low, lambda, mu);
    CHECK(lambda >= -1e-9);
    CHECK(mu >= -1e-9);
    CHECK(std::abs(mu) * (vmax * vmax - low.voltage * low.voltage) < 1e-3);

    // Negative speed: same constraints, mirrored d/q and torque.
    const Point negative_speed = run(4.0, -1500.0, 1.0e9);
    CHECK(negative_speed.valid);
    CHECK(negative_speed.torque > 0.0);
    CHECK(negative_speed.current <= 4.0 + 1e-9);
    CHECK(negative_speed.voltage <= vmax + 1e-3);

    // Desmagnetization limit is respected or the region is infeasible.
    const Point guarded = run(4.0, 1500.0, 0.05, -1.0);
    if (guarded.valid) {
        CHECK(guarded.d >= -1.0 - 1e-9);
    }

    // Continuity of the torque envelope across MTPA and field weakening.
    double previous = 0.0;
    for (int k = 0; k <= 20; ++k) {
        const double request = 0.03 * static_cast<double>(k);
        const Point point = run(4.0, 1200.0, request);
        CHECK(point.valid);
        if (k > 0) {
            CHECK(point.torque >= previous - 1e-4);
            CHECK(point.torque - previous < 0.08);
        }
        previous = point.torque;
    }

    // Independent dense feasible-grid corroboration of the global maximum
    // (KKT is the primary optimality check; the grid is supplementary).
    double grid_max = 0.0;
    const double we = pole_pairs * 1500.0 * 2.0 *
                      3.14159265358979323846 / 60.0;
    for (int i = 0; i <= 720; ++i) {
        const double id = -20.0 + 40.0 * i / 720.0;
        const double iq2 = 400.0 - id * id;
        if (iq2 < 0.0) continue;
        const double iq = std::sqrt(iq2);
        const double vd = resistance * id - we * 0.002 * iq;
        const double vq =
            resistance * iq + we * (0.002 * id + flux);
        if (std::hypot(vd, vq) > vmax * (1.0 + 1e-9)) continue;
        grid_max = std::max(grid_max,
                            1.5 * pole_pairs * flux * iq);
    }
    CHECK(interior.torque >= grid_max - 1e-3);
}

TEST(synchronous_field_weakening_coordinates_stator_and_field) {
    struct Point {
        double d = 0.0;
        double q = 0.0;
        double torque = 0.0;
        double current = 0.0;
        double voltage = 0.0;
        double field_reference = 0.0;
        bool valid = false;
        bool saturated = false;
    };
    auto run = [&](double speed_rpm, double torque_reference, double bus,
                   bool field_valid = true) {
        ControllerConfig config = base_config(
            MotorFamily::Synchronous, Variant::SynchronousCylindrical);
        config.maximum_speed_rpm = 9000.0;
        config.maximum_current_a = 10.0;
        config.pole_pairs = 2;
        config.phase_count = 3;
        config.torque_constant_nm_per_a = 0.054;
        config.field_current_reference_a = 1.0;
        config.field_resistance_ohm = 2.0;
        config.field_magnetizing_inductance_h = 0.018;
        config.minimum_field_current_a = 0.05;
        config.current_loop.stator_resistance_ohm = 0.2;
        config.current_loop.d_inductance_h = 0.005;
        config.current_loop.q_inductance_h = 0.005;
        config.current_loop.flux_linkage_wb = 0.018;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_mode(ControlMode::Torque);
        controller.set_torque_reference_nm(torque_reference);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Synchronous);
        feedback.speed_rpm = speed_rpm;
        feedback.bus_voltage_v = bus;
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        feedback.field_current_a = 1.0;
        feedback.field_valid = field_valid;
        for (int iteration = 0; iteration < 12; ++iteration) {
            const DriveOutput output = controller.update(feedback, 0.001);
            feedback.field_current_a =
                controller.snapshot().field_current_reference_a;
            feedback.d_current_a =
                controller.snapshot().d_current_reference_a;
            feedback.q_current_a =
                controller.snapshot().q_current_reference_a;
            feedback.field_valid = field_valid;
            if (!output.valid) break;
        }
        const auto& snapshot = controller.snapshot();
        Point point;
        point.d = snapshot.d_current_reference_a;
        point.q = snapshot.q_current_reference_a;
        point.torque = snapshot.torque_estimate_nm;
        point.current = std::hypot(point.d, point.q);
        point.field_reference = snapshot.field_current_reference_a;
        const double we =
            2.0 * speed_rpm * 2.0 * 3.14159265358979323846 / 60.0;
        const double flux = 0.018 * point.field_reference;
        const double vd = 0.2 * point.d - we * 0.005 * point.q;
        const double vq =
            0.2 * point.q + we * (0.005 * point.d + flux);
        point.voltage = std::hypot(vd, vq);
        point.valid = controller.snapshot().valid;
        point.saturated = controller.snapshot().saturated;
        return point;
    };

    const double vmax24 = 0.5 * 24.0 * control::kSvmLinearLimit;
    // Below base speed the nominal excitation is retained.
    const Point low = run(500.0, 0.1, 24.0);
    CHECK(low.valid);
    CHECK_NEAR(low.field_reference, 1.0, 1e-9);
    CHECK_NEAR(low.torque, 0.1, 1e-6);
    CHECK(low.voltage <= vmax24 + 1e-6);

    // Above base speed the excitation is reduced while torque is preserved.
    const Point high = run(3500.0, 0.1, 24.0);
    CHECK(high.valid);
    CHECK(high.field_reference < 1.0);
    CHECK(high.field_reference >= 0.05 - 1e-9);
    CHECK_NEAR(high.torque, 0.1, 1e-5);
    CHECK(high.current <= 10.0 + 1e-9);
    CHECK(high.voltage <= vmax24 + 1e-5);

    // Negative torque uses the same coordinated constraint set.
    const Point negative = run(3500.0, -0.1, 24.0);
    CHECK(negative.valid);
    CHECK(negative.torque < 0.0);
    CHECK(negative.voltage <= vmax24 + 1e-5);
    CHECK(negative.current <= 10.0 + 1e-9);

    // Bus variation requires deeper field weakening at lower voltage.
    const Point bus20 = run(3000.0, 0.1, 20.0);
    const Point bus28 = run(3000.0, 0.1, 28.0);
    CHECK(bus20.valid);
    CHECK(bus28.valid);
    CHECK(bus20.field_reference <= bus28.field_reference + 1e-9);
    CHECK(bus20.voltage <= 0.5 * 20.0 * control::kSvmLinearLimit + 1e-5);
    CHECK(bus28.voltage <= 0.5 * 28.0 * control::kSvmLinearLimit + 1e-5);

    // Loss of field feedback must not synthesize a field current.
    const Point lost = run(500.0, 0.1, 24.0, false);
    CHECK(!lost.valid);
}

TEST(synchronous_field_dynamics_step_antwindup_and_energy) {
    auto make_controller = [&](double bus) {
        ControllerConfig config = base_config(
            MotorFamily::Synchronous, Variant::SynchronousCylindrical);
        config.maximum_speed_rpm = 3000.0;
        config.maximum_current_a = 5.0;
        config.pole_pairs = 2;
        config.phase_count = 3;
        config.torque_constant_nm_per_a = 0.054;
        config.field_current_reference_a = 1.0;
        config.field_resistance_ohm = 2.0;
        config.field_inductance_h = 0.04;
        config.field_magnetizing_inductance_h = 0.018;
        config.minimum_field_current_a = 0.05;
        config.field_current = motion::PiConfig{0.20, 1.0, 0.005, -1.0, 1.0};
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = 0.02;
        config.current_loop.q_inductance_h = 0.02;
        config.current_loop.flux_linkage_wb = 0.018;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        auto controller = std::make_unique<MotorController>(config);
        controller->set_enabled(true);
        controller->set_mode(ControlMode::Torque);
        controller->set_torque_reference_nm(0.0);
        return std::pair<std::unique_ptr<MotorController>, ControllerConfig>(
            std::move(controller), config);
    };

    auto step = [&](double bus, int steps, double dt, double& field_current,
                    double& energy, double& peak, int& time_to_63,
                    bool disable = false) {
        auto [controller, config] = make_controller(bus);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Synchronous);
        feedback.speed_rpm = 0.0;
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        feedback.phase_count = 3;
        field_current = 0.0;
        energy = 0.0;
        peak = 0.0;
        time_to_63 = -1;
        double accumulated = 0.0;
        for (int k = 0; k < steps; ++k) {
            feedback.field_current_a = field_current;
            feedback.field_valid = true;
            feedback.bus_voltage_v = bus;
            if (disable && k > steps / 2) {
                controller->set_enabled(false);
            }
            const DriveOutput output = controller->update(feedback, dt);
            const double voltage = output.field_voltage_v;
            const double power =
                voltage * field_current -
                config.field_resistance_ohm * field_current * field_current;
            field_current += dt *
                             (voltage - config.field_resistance_ohm *
                                            field_current) /
                             config.field_inductance_h;
            accumulated += power * dt;
            peak = std::max(peak, field_current);
            if (time_to_63 < 0 && field_current >= 0.63) {
                time_to_63 = k;
            }
        }
        energy = 0.5 * config.field_inductance_h *
                 field_current * field_current;
        return accumulated;
    };

    double field_current = 0.0;
    double energy = 0.0;
    double peak = 0.0;
    int time_to_63 = -1;
    const double accumulated =
        step(24.0, 2000, 0.0002, field_current, energy, peak, time_to_63);
    CHECK_NEAR(field_current, 1.0, 0.02);
    CHECK(peak <= 1.05);
    CHECK(time_to_63 > 5);
    CHECK(time_to_63 < 60);
    CHECK_NEAR(energy, 0.02, 0.001);
    CHECK_NEAR(accumulated, energy, 0.001);

    // Bus saturation: the field voltage cannot exceed the converter bus and
    // the integrator must recover when the bus returns.
    {
        auto [controller, config] = make_controller(1.0);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Synchronous);
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.phase_count = 3;
        double current_a = 0.0;
        for (int k = 0; k < 300; ++k) {
            feedback.field_current_a = current_a;
            feedback.field_valid = true;
            feedback.bus_voltage_v = 1.0;
            const DriveOutput output = controller->update(feedback, 0.001);
            CHECK(output.field_voltage_v <= 1.0 + 1e-9);
            current_a += 0.001 *
                         (output.field_voltage_v -
                          config.field_resistance_ohm * current_a) /
                         config.field_inductance_h;
        }
        CHECK(current_a <= 0.5 + 1e-3);
        for (int k = 0; k < 400; ++k) {
            feedback.field_current_a = current_a;
            feedback.field_valid = true;
            feedback.bus_voltage_v = 24.0;
            const DriveOutput output = controller->update(feedback, 0.001);
            CHECK(output.field_voltage_v <= 24.0 + 1e-9);
            current_a += 0.001 *
                         (output.field_voltage_v -
                          config.field_resistance_ohm * current_a) /
                         config.field_inductance_h;
        }
        CHECK_NEAR(current_a, 1.0, 0.03);
    }

    // De-excitation with the converter off: field current and stored energy
    // decay, and loss of field feedback is reported invalid.
    {
        auto [controller, config] = make_controller(24.0);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Synchronous);
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = true;
        feedback.electrical_angle_valid = true;
        feedback.dq_valid = true;
        feedback.phase_count = 3;
        double current_a = 0.0;
        for (int k = 0; k < 400; ++k) {
            feedback.field_current_a = current_a;
            feedback.field_valid = true;
            feedback.bus_voltage_v = 24.0;
            const DriveOutput output = controller->update(feedback, 0.001);
            current_a += 0.001 *
                         (output.field_voltage_v -
                          config.field_resistance_ohm * current_a) /
                         config.field_inductance_h;
        }
        controller->set_enabled(false);
        for (int k = 0; k < 300; ++k) {
            feedback.field_current_a = current_a;
            feedback.field_valid = true;
            feedback.bus_voltage_v = 24.0;
            const DriveOutput output = controller->update(feedback, 0.001);
            CHECK(output.field_voltage_v == 0.0);
            current_a += 0.001 *
                         (output.field_voltage_v -
                          config.field_resistance_ohm * current_a) /
                         config.field_inductance_h;
        }
        CHECK(current_a < 0.05);
        controller->set_enabled(true);
        feedback.field_valid = false;
        const DriveOutput lost = controller->update(feedback, 0.001);
        CHECK(!lost.valid);
        CHECK(lost.field_voltage_v == 0.0);
    }
}

TEST(srm_hysteresis_zero_demand_and_current_chopping) {
    ControllerConfig config =
        base_config(MotorFamily::Srm, Variant::SrmAnalyticMap);
    config.mode = ControlMode::Torque;
    config.phase_count = 3;
    config.rotor_teeth = 6;
    config.maximum_current_a = 0.7;
    config.srm_turn_on_rad = motors::kPi;
    config.srm_turn_off_rad = 1.95 * motors::kPi;
    config.srm_current_hysteresis_a = 0.20;
    MotorController controller(config);
    controller.set_enabled(true);
    controller.set_mode(ControlMode::Torque);

    FamilyFeedback feedback = basic_feedback(MotorFamily::Srm);
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    feedback.mechanical_angle_valid = true;
    feedback.mechanical_angle_rad = 1.0;
    feedback.electrical_angle_valid = true;
    feedback.electrical_angle_rad = 6.0;
    feedback.phase_count = 3;
    feedback.phase_current_a = {0.0, 0.0, 0.0};

    controller.set_torque_reference_nm(0.0);
    DriveOutput output = controller.update(feedback, 0.001);
    CHECK(output.valid);
    for (std::uint8_t k = 0; k < 3; ++k) {
        CHECK_NEAR(output.phase_duty[k], 0.0, 1e-12);
    }

    controller.set_torque_reference_nm(0.1);
    feedback.phase_current_a = {0.0, 0.0, 0.0};
    output = controller.update(feedback, 0.001);
    bool excited = false;
    for (std::uint8_t k = 0; k < 3; ++k) {
        if (output.phase_duty[k] > 0.5) excited = true;
    }
    CHECK(excited);

    // Above the upper band edge the phase turns off.
    feedback.phase_current_a = {0.9, 0.9, 0.9};
    output = controller.update(feedback, 0.001);
    for (std::uint8_t k = 0; k < 3; ++k) {
        CHECK_NEAR(output.phase_duty[k], 0.0, 1e-12);
    }

    // Below the lower band edge it turns on again.
    feedback.phase_current_a = {0.4, 0.4, 0.4};
    output = controller.update(feedback, 0.001);
    excited = false;
    for (std::uint8_t k = 0; k < 3; ++k) {
        if (output.phase_duty[k] > 0.5) excited = true;
    }
    CHECK(excited);

    // Zero demand clears the hysteresis state.
    controller.set_torque_reference_nm(0.0);
    feedback.phase_current_a = {0.9, 0.9, 0.9};
    output = controller.update(feedback, 0.001);
    for (std::uint8_t k = 0; k < 3; ++k) {
        CHECK_NEAR(output.phase_duty[k], 0.0, 1e-12);
    }
}

TEST(dc_bench_tracks_speed_with_protections_clear) {
    FamilyBenchConfig config = bench_config(
        dc_motor(), base_config(MotorFamily::Dc, Variant::DcPermanentMagnet));
    config.controller.speed = motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    config.controller.torque_constant_nm_per_a = 0.055;
    config.controller.maximum_current_a = 10.0;
    FamilyBench bench(config);
    run_speed_bench(bench, 1000.0, 1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(!snapshot.family_latched);
    CHECK_NEAR(snapshot.speed_rpm, 1000.0, 60.0);
    CHECK(bench.protection().supervision_valid);
}

TEST(bldc_bench_spins_with_six_step_commutation) {
    ControllerConfig controller =
        base_config(MotorFamily::Bldc, Variant::BldcTrapezoidal);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.01, 0.05, 0.01, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    FamilyBench bench(bench_config(bldc_motor(), controller));
    run_speed_bench(bench, 600.0, 1800);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(snapshot.valid);
    // After the current-loop polarity correction the loop must settle instead
    // of limit-cycling; only the six-step commutation ripple remains.
    double sum = 0.0;
    double minimum = 1.0e9;
    double maximum = -1.0e9;
    for (int i = 0; i < 200; ++i) {
        bench.advance_ms(1);
        const double speed = bench.snapshot().speed_rpm;
        sum += speed;
        minimum = std::min(minimum, speed);
        maximum = std::max(maximum, speed);
    }
    CHECK_NEAR(sum / 200.0, 600.0, 20.0);
    CHECK(maximum - minimum < 60.0);
}

TEST(bldc_speed_loop_rejects_load_and_reverses) {
    ControllerConfig controller =
        base_config(MotorFamily::Bldc, Variant::BldcTrapezoidal);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.01, 0.05, 0.01, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    FamilyBench bench(bench_config(bldc_motor(), controller));
    run_speed_bench(bench, 600.0, 1800);
    bench.set_load_torque(0.05);
    bench.advance_ms(600);
    CHECK_NEAR(mean_speed(bench, 100), 600.0, 25.0);
    CHECK(!bench.snapshot().protection_latched);

    bench.set_load_torque(0.0);
    bench.set_speed_reference(-300.0);
    bench.advance_ms(1500);
    CHECK_NEAR(mean_speed(bench, 200), -300.0, 30.0);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
}

TEST(bldc_floating_phase_sensorless_commutation_spins) {
    // Independent plant: the observer drives the six-step commutation through
    // the same terminal-voltage contract used by the HAL. The existing
    // speed-loop bench is intentionally not used here because its six-step
    // speed loop has a pre-existing oscillation unrelated to the observer.
    const auto motor = bldc_motor();
    sim::SimulationEngine engine(sim::EngineConfig{0, 5000, 7}, motor);
    control::BldcSensorlessConfig config;
    config.pole_pairs = 2;
    config.minimum_speed_rad_s = 10.0;
    config.maximum_speed_rad_s = 300.0;
    config.zero_crossing_hysteresis_v = 0.05;
    control::BldcSensorlessObserver observer(config);
    engine.set_input(0, 0.0);
    engine.set_input(1, 0.0);
    engine.set_input(2, 0.0);
    engine.set_input(3, 0.0);
    engine.set_input(4, -1.0);
    engine.start();

    const double amplitude = 3.0;
    const double dt = 0.0001;
    bool sensorless = false;
    int crossings = 0;
    double peak_speed = 0.0;
    for (int n = 0; n < 20000; ++n) {
        engine.advance(100'000);
        const auto& out = engine.outputs();
        hal::PhaseVoltageSample sample;
        sample.valid = true;
        sample.voltage[0] = out[11];
        sample.voltage[1] = out[12];
        sample.voltage[2] = out[13];
        const double angle =
            sensorless ? observer.estimate().electrical_angle_rad
                       : 2.0 * engine.state()[3];
        const double commutation =
            angle - motors::kPi / 6.0;
        const int sector = static_cast<int>(
            motors::wrap_angle(commutation) / (motors::kPi / 3.0)) % 6;
        const auto estimate = observer.update(sample, dt, sector);
        if (estimate.zero_crossing) ++crossings;
        if (!sensorless && estimate.valid) sensorless = true;

        static constexpr int kHigh[6] = {0, 0, 1, 1, 2, 2};
        static constexpr int kLow[6] = {1, 2, 2, 0, 0, 1};
        const int high = kHigh[sector];
        const int low = kLow[sector];
        int floating = 0;
        for (int phase = 0; phase < 3; ++phase) {
            if (phase != high && phase != low) floating = phase;
        }
        engine.set_input(0, high == 0 ? amplitude : (low == 0 ? -amplitude : 0.0));
        engine.set_input(1, high == 1 ? amplitude : (low == 1 ? -amplitude : 0.0));
        engine.set_input(2, high == 2 ? amplitude : (low == 2 ? -amplitude : 0.0));
        engine.set_input(4, static_cast<double>(floating));
        peak_speed = std::max(peak_speed, engine.state()[2]);
    }
    CHECK(sensorless);
    CHECK(crossings > 10);
    CHECK(observer.estimate().valid);
    CHECK(peak_speed > 30.0);
    CHECK(engine.state()[2] > 20.0);
}

TEST(bench_bldc_sensorless_takes_over_after_encoder_loss) {
    ControllerConfig controller =
        base_config(MotorFamily::Bldc, Variant::BldcTrapezoidal);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 1000.0;
    controller.speed = motion::PiConfig{0.01, 0.05, 0.01, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    FamilyBenchConfig config = bench_config(bldc_motor(), controller);
    config.sensorless_observer = true;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(600.0);
    bench.advance_ms(800);
    CHECK(bench.bldc_observer_estimate().valid);
    CHECK_NEAR(bench.bldc_observer_estimate().electrical_speed_rad_s,
               control::rpm_to_rad_s(600.0) * 2.0, 25.0);
    CHECK(!bench.authorize_sensorless());  // encoder still available

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    // The authorization must replace the lost encoder and keep the drive
    // running closed loop on the estimated angle and speed.
    bench.advance_ms(600);
    CHECK(bench.sensorless_active());
    CHECK(bench.bldc_observer_estimate().valid);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
    CHECK_NEAR(mean_speed(bench, 100), 600.0, 40.0);
}

TEST(dc_current_loop_tracks_torque_and_reverses) {
    ControllerConfig controller =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    controller.torque_constant_nm_per_a = 0.055;
    controller.maximum_current_a = 10.0;
    controller.dc_current = motion::PiConfig{0.08, 30.0, 0.002, -1.0, 1.0};
    FamilyBench bench(
        bench_config(dc_motor(0.0), controller));
    bench.enable();
    bench.advance_ms(10);
    bench.set_mode(ControlMode::Torque);
    bench.set_torque_reference(0.3);
    bench.advance_ms(400);
    auto snapshot = bench.snapshot();
    CHECK(snapshot.valid);
    CHECK_NEAR(snapshot.current_a, 0.3 / 0.055, 0.35);
    CHECK_NEAR(snapshot.torque_estimate_nm, 0.3, 0.025);
    CHECK_NEAR(snapshot.torque_reference_nm, 0.3, 1e-9);

    bench.set_torque_reference(-0.2);
    bench.advance_ms(400);
    snapshot = bench.snapshot();
    CHECK_NEAR(bench.controller().snapshot().current_reference_a,
               -0.2 / 0.055, 0.2);
    CHECK_NEAR(snapshot.torque_estimate_nm, -0.2, 0.03);
    CHECK_NEAR(snapshot.torque_reference_nm, -0.2, 1e-9);

    bench.set_load_torque(0.2);
    bench.set_torque_reference(0.3);
    bench.advance_ms(400);
    snapshot = bench.snapshot();
    CHECK_NEAR(snapshot.torque_estimate_nm, 0.3, 0.03);
    CHECK_NEAR(bench.controller().snapshot().current_reference_a,
               0.3 / 0.055, 0.25);
}

TEST(bldc_current_loop_tracks_torque_in_six_step) {
    ControllerConfig controller =
        base_config(MotorFamily::Bldc, Variant::BldcTrapezoidal);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_current_a = 5.0;
    controller.torque_constant_nm_per_a = 0.05;
    controller.bldc_current =
        motion::PiConfig{0.08, 30.0, 0.002, 0.0, 1.0};
    FamilyBench bench(bench_config(bldc_motor(), controller));
    bench.enable();
    bench.advance_ms(10);
    bench.set_mode(ControlMode::Torque);
    bench.set_torque_reference(0.1);
    bench.advance_ms(250);
    auto snapshot = bench.snapshot();
    CHECK(snapshot.valid);
    CHECK(std::isfinite(snapshot.current_a));
    CHECK(snapshot.current_a > 0.2);
    CHECK_NEAR(snapshot.torque_reference_nm, 0.1, 1e-9);
    CHECK_NEAR(bench.controller().snapshot().current_reference_a, 1.0, 0.1);
    // The floating-phase model exposes the six-step torque ripple; average
    // over several commutation periods instead of sampling one instant.
    double torque_mean = 0.0;
    for (int i = 0; i < 20; ++i) {
        bench.advance_ms(1);
        torque_mean += bench.snapshot().torque_estimate_nm;
    }
    torque_mean /= 20.0;
    CHECK_NEAR(torque_mean, 0.1, 0.03);

    // Reverse torque is exercised from standstill on a fresh plant; a
    // reversal at high speed would require the braking/regeneration path.
    FamilyBench reverse_bench(
        bench_config(bldc_motor(), controller));
    reverse_bench.enable();
    reverse_bench.advance_ms(10);
    reverse_bench.set_mode(ControlMode::Torque);
    reverse_bench.set_torque_reference(-0.1);
    reverse_bench.advance_ms(250);
    snapshot = reverse_bench.snapshot();
    CHECK_NEAR(snapshot.torque_reference_nm, -0.1, 1e-9);
    CHECK_NEAR(reverse_bench.controller().snapshot().current_reference_a,
               -1.0, 0.1);
    // Same six-step ripple as forward torque: average over several
    // commutation periods instead of sampling one instant.
    double reverse_mean = 0.0;
    for (int i = 0; i < 20; ++i) {
        reverse_bench.advance_ms(1);
        reverse_mean += reverse_bench.snapshot().torque_estimate_nm;
    }
    reverse_mean /= 20.0;
    CHECK_NEAR(reverse_mean, -0.1, 0.04);
}

TEST(dc_and_bldc_reject_missing_current_feedback) {
    {
        ControllerConfig config =
            base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
        MotorController controller(config);
        controller.set_enabled(true);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Dc);
        feedback.phase_count = 0;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
    }
    {
        ControllerConfig config =
            base_config(MotorFamily::Bldc, Variant::BldcTrapezoidal);
        MotorController controller(config);
        controller.set_enabled(true);
        FamilyFeedback feedback = basic_feedback(MotorFamily::Bldc);
        feedback.phase_count = 2;
        const DriveOutput output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
    }
}

TEST(pmsm_bench_tracks_speed_with_field_oriented_control) {
    ControllerConfig controller =
        base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 4.0;
    controller.torque_constant_nm_per_a = 0.15;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.002;
    controller.current_loop.q_inductance_h = 0.002;
    controller.current_loop.flux_linkage_wb = 0.05;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis = motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis = motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    FamilyBench bench(bench_config(pmsm_motor(PmsmVariant::SurfaceMounted),
                                   controller));
    run_speed_bench(bench, 800.0, 1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(snapshot.speed_rpm > 100.0);
    CHECK(snapshot.valid);
}

TEST(pmsm_step_response_meets_stability_and_precision_criteria) {
    ControllerConfig controller =
        base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 4.0;
    controller.torque_constant_nm_per_a = 0.15;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.002;
    controller.current_loop.q_inductance_h = 0.002;
    controller.current_loop.flux_linkage_wb = 0.05;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    FamilyBench bench(bench_config(pmsm_motor(PmsmVariant::SurfaceMounted),
                                   controller));
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(500.0);
    double peak = 0.0;
    double settled_at = 0.0;
    for (int i = 1; i <= 150; ++i) {
        bench.advance_ms(10);
        const double speed = bench.snapshot().speed_rpm;
        if (speed > peak) peak = speed;
        if (speed > 475.0 && speed < 525.0) {
            if (settled_at == 0.0) settled_at = i * 0.01;
        } else {
            settled_at = 0.0;
        }
    }
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(peak <= 625.0);              // <=25 % overshoot
    CHECK(settled_at > 0.0);           // settled inside +/-5 %
    CHECK_NEAR(snapshot.speed_rpm, 500.0, 25.0);
    bench.set_load_torque(0.05);
    bench.advance_ms(600);
    CHECK_NEAR(bench.snapshot().speed_rpm, 500.0, 25.0);
    CHECK(!bench.snapshot().protection_latched);
}

TEST(induction_bench_runs_with_vf_and_slip_compensation) {
    ControllerConfig controller =
        base_config(MotorFamily::Induction, Variant::InductionSquirrelCage);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.vf_boost = 0.08;
    controller.vf_nominal_frequency_hz = 50.0;
    controller.slip_gain_rad_s_per_a = 2.0;
    FamilyBench bench(bench_config(induction_motor(InductionRotor::SquirrelCage),
                                   controller));
    run_speed_bench(bench, 600.0, 1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(snapshot.speed_rpm > 100.0);
}

TEST(bench_induction_sensorless_holds_speed_after_encoder_loss) {
    ControllerConfig controller =
        base_config(MotorFamily::Induction, Variant::InductionSquirrelCage);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 700.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.vf_boost = 0.08;
    controller.vf_nominal_frequency_hz = 50.0;
    controller.slip_gain_rad_s_per_a = 2.0;
    controller.speed_filter_time_s = 0.002;
    FamilyBenchConfig config = bench_config(
        induction_motor(InductionRotor::SquirrelCage), controller);
    config.sensorless_observer = true;
    // The default adaptation gains are deliberately conservative (the
    // convergence takes about four seconds after the V/f ramp). The simulated
    // signals are noise-free, so the bench uses the faster tuning to keep the
    // test bounded; the stability limit of the same PI law is unchanged.
    config.induction_observer_kp = 20.0;
    config.induction_observer_ki = 500.0;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(600.0);
    bench.advance_ms(2500);
    CHECK(bench.induction_observer_estimate().speed_valid);
    CHECK_NEAR(bench.induction_observer_estimate().speed_rad_s,
               control::rpm_to_rad_s(600.0), 20.0);

    bench.inject_encoder_loss(true);
    CHECK(bench.authorize_sensorless());
    bench.advance_ms(1000);
    CHECK(bench.sensorless_active());
    CHECK_NEAR(mean_speed(bench, 200), 600.0, 45.0);
    CHECK(bench.snapshot().state == state::State::Running);

    // Zero stator frequency is not observable: the authorization must be
    // withdrawn when the machine is stopped instead of holding a frozen value.
    bench.stop();
    bench.advance_ms(3000);
    CHECK(!bench.sensorless_active());
    CHECK(bench.snapshot().state != state::State::Running);
}

TEST(synchronous_bench_regulates_field_and_spins) {
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous, Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.vf_boost = 0.08;
    controller.vf_nominal_frequency_hz = 50.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    FamilyBenchConfig sync_config = bench_config(synchronous_motor(), controller);
    sync_config.thresholds.reversal_time_ns = 5'000'000'000;
    FamilyBench bench(sync_config);
    run_speed_bench(bench, 600.0, 1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(snapshot.speed_rpm > 50.0);
    CHECK(snapshot.field_current_a > 0.2);
}

TEST(stepper_bench_moves_with_microstepping) {
    ControllerConfig controller =
        base_config(MotorFamily::Stepper, Variant::StepperHybrid);
    controller.phase_count = 3;
    controller.rotor_teeth = 50;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 0.5;
    controller.stepper_current = motion::PiConfig{0.1, 20.0, 0.002, -1.0, 1.0};
    controller.stepper_amplitude = 0.9;
    FamilyBenchConfig config = bench_config(
        stepper_motor(StepperVariant::Hybrid, 3), controller);
    config.control_period_ns = 1'000'000;
    FamilyBench bench(config);
    run_speed_bench(bench, 60.0, 1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(!snapshot.protection_latched);
    CHECK(std::abs(snapshot.speed_rpm) > 20.0);
}

TEST(family_guard_detects_stepper_step_loss) {
    protection::FamilyGuardConfig config;
    config.check_following_error = true;
    config.maximum_following_error_rad = 0.5;
    config.confirmation_ns = 1'000'000;
    protection::FamilyGuard guard(config);
    control::FamilyFeedback feedback;
    feedback.bus_valid = true;
    feedback.bus_voltage_v = 24.0;
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    feedback.phase_count = 2;
    feedback.mechanical_angle_valid = true;
    feedback.following_error_valid = true;
    feedback.following_error_rad = 0.8;
    auto output = guard.update(1'000'000, feedback, true, false);
    CHECK(output.step_loss);
    output = guard.update(2'000'000, feedback, true, false);
    CHECK(output.trip);
    CHECK(output.fault == protection::FamilyFault::StepLoss);
    CHECK(guard.latched());
    feedback.following_error_rad = 0.0;
    CHECK(guard.reset(feedback, true, false));
    output = guard.update(3'000'000, feedback, false, false);
    CHECK(!output.trip);
}

TEST(family_guard_detects_phase_loss_and_overspeed) {
    protection::FamilyGuardConfig config;
    config.instantaneous_balance = true;
    config.confirmation_ns = 1'000'000;
    config.phase_loss_fraction = 0.15;
    protection::FamilyGuard guard(config);
    control::FamilyFeedback feedback;
    feedback.bus_valid = true;
    feedback.bus_voltage_v = 24.0;
    feedback.speed_valid = true;
    feedback.speed_rpm = 100.0;
    feedback.phase_count = 3;
    feedback.phase_current_a = {2.0, 2.0, 0.0};
    auto output = guard.update(1'000'000, feedback, true, false);
    CHECK(output.phase_loss);
    output = guard.update(2'000'000, feedback, true, false);
    CHECK(output.trip);
    CHECK(output.fault == protection::FamilyFault::PhaseLoss);
    CHECK(guard.latched());
    feedback.phase_current_a = {2.0, 2.0, 2.0};
    feedback.speed_rpm = 100.0;
    CHECK(guard.reset(feedback, true, false));
    feedback.speed_rpm = 4000.0;
    output = guard.update(3'000'000, feedback, true, false);
    output = guard.update(4'000'000, feedback, true, false);
    CHECK(output.trip);
    CHECK(output.fault == protection::FamilyFault::Overspeed);
}

TEST(family_guard_true_rms_estimator) {
    protection::FamilyGuardConfig config;
    config.instantaneous_balance = false;
    config.rms_alpha = 0.005;
    config.check_phase_balance = false;

    const auto run = [&](double (*signal)(int), int samples,
                         double& average) {
        protection::FamilyGuard guard(config);
        control::FamilyFeedback feedback;
        feedback.phase_count = 1;
        feedback.speed_valid = true;
        feedback.speed_rpm = 0.0;
        protection::FamilyGuardOutput output;
        hal::TimeNs now = 0;
        double sum = 0.0;
        int counted = 0;
        for (int n = 0; n < samples; ++n) {
            feedback.phase_current_a[0] = signal(n);
            output = guard.update(now, feedback, true, false, true);
            now += 1'000'000;
            if (n >= samples - 1000) {
                sum += output.maximum_phase_current_a;
                ++counted;
            }
        }
        CHECK(std::isfinite(output.maximum_phase_current_a));
        average = sum / static_cast<double>(counted);
    };

    const auto sinusoid = [](int n) {
        return 2.0 * std::sin(2.0 * motors::kPi * 50.0 *
                              static_cast<double>(n) * 1.0e-3);
    };
    const auto pulsating = [](int n) {
        return (n % 20) < 4 ? 2.0 : 0.0;
    };
    double average = 0.0;
    run(sinusoid, 5000, average);
    CHECK_NEAR(average, 2.0 / std::sqrt(2.0), 0.01 * 2.0 / std::sqrt(2.0));
    run(pulsating, 5000, average);
    CHECK_NEAR(average, 2.0 * std::sqrt(0.2), 0.01 * 2.0 * std::sqrt(0.2));

    // First-order step response: RMS reaches 2 A within 1 % after 5 tau,
    // and decays symmetrically when the current is removed.
    protection::FamilyGuard guard(config);
    control::FamilyFeedback feedback;
    feedback.phase_count = 1;
    feedback.speed_valid = true;
    protection::FamilyGuardOutput output;
    hal::TimeNs now = 0;
    for (int n = 0; n < 1000; ++n) {
        feedback.phase_current_a[0] = 2.0;
        output = guard.update(now, feedback, true, false, true);
        now += 1'000'000;
    }
    CHECK_NEAR(output.maximum_phase_current_a, 2.0, 0.01 * 2.0);
    for (int n = 0; n < 2000; ++n) {
        feedback.phase_current_a[0] = 0.0;
        output = guard.update(now, feedback, true, false, true);
        now += 1'000'000;
    }
    CHECK(output.maximum_phase_current_a < 0.05);

    // A non-finite sample must not poison the recursive mean square.
    const double previous = output.maximum_phase_current_a;
    feedback.phase_current_a[0] = std::numeric_limits<double>::quiet_NaN();
    output = guard.update(now, feedback, true, false, true);
    CHECK(std::isfinite(output.maximum_phase_current_a));
    CHECK_NEAR(output.maximum_phase_current_a, previous, 1.0e-12);
}

TEST(family_guard_rms_phase_loss_detection) {
    protection::FamilyGuardConfig config;
    config.instantaneous_balance = false;
    config.rms_alpha = 0.1;
    config.confirmation_ns = 20'000'000;
    protection::FamilyGuard guard(config);
    control::FamilyFeedback feedback;
    feedback.phase_count = 3;
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    hal::TimeNs now = 0;
    protection::FamilyGuardOutput output;
    for (int n = 0; n < 300; ++n) {
        const double base = 2.0 * std::sin(2.0 * motors::kPi * 50.0 *
                                            static_cast<double>(n) * 1.0e-3);
        feedback.phase_current_a = {
            base,
            2.0 * std::sin(2.0 * motors::kPi * 50.0 *
                               static_cast<double>(n) * 1.0e-3 -
                           2.0 * motors::kPi / 3.0),
            2.0 * std::sin(2.0 * motors::kPi * 50.0 *
                               static_cast<double>(n) * 1.0e-3 +
                           2.0 * motors::kPi / 3.0)};
        output = guard.update(now, feedback, true, false, true);
        now += 1'000'000;
    }
    CHECK(!output.trip);
    CHECK(!output.phase_loss);
    feedback.phase_current_a[0] = 0.0;
    for (int n = 0; n < 300; ++n) {
        output = guard.update(now, feedback, true, false, true);
        now += 1'000'000;
    }
    CHECK(output.trip);
    CHECK(output.fault == protection::FamilyFault::PhaseLoss);
}

TEST(family_guard_reset_requires_evidence_and_clearance) {
    protection::FamilyGuardConfig config;
    config.instantaneous_balance = true;
    config.confirmation_ns = 1'000'000;
    config.check_following_error = true;
    config.maximum_following_error_rad = 0.5;
    config.minimum_field_current_a = 0.05;

    control::FamilyFeedback feedback;
    feedback.bus_valid = true;
    feedback.bus_voltage_v = 24.0;
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    feedback.phase_count = 3;
    feedback.phase_current_a = {2.0, 2.0, 2.0};
    feedback.following_error_valid = true;
    feedback.following_error_rad = 0.0;
    feedback.field_valid = true;
    feedback.field_current_a = 1.0;

    {
        protection::FamilyGuard guard(config);
        feedback.following_error_rad = 0.8;
        (void)guard.update(1'000'000, feedback, true, false);
        (void)guard.update(2'000'000, feedback, true, false);
        CHECK(guard.latched());
        feedback.following_error_rad = 0.8;
        CHECK(!guard.reset(feedback, true, false));
        feedback.following_error_valid = false;
        CHECK(!guard.reset(feedback, true, false));
        feedback.following_error_valid = true;
        feedback.following_error_rad = 0.0;
        CHECK(guard.reset(feedback, true, false));
    }

    {
        protection::FamilyGuard guard(config);
        feedback.phase_current_a = {2.0, 2.0, 0.0};
        (void)guard.update(1'000'000, feedback, true, false);
        (void)guard.update(2'000'000, feedback, true, false);
        CHECK(guard.latched());
        feedback.phase_current_a = {2.0, 2.0, 2.0};
        // De-energized phase currents cannot prove that the lost phase is
        // connected, so the latch must survive.
        CHECK(!guard.reset(feedback, false, false));
        CHECK(guard.reset(feedback, true, false));
    }

    {
        protection::FamilyGuard guard(config);
        feedback.speed_rpm = 4000.0;
        (void)guard.update(1'000'000, feedback, true, false);
        (void)guard.update(2'000'000, feedback, true, false);
        CHECK(guard.latched());
        CHECK(!guard.reset(feedback, true, false));
        feedback.speed_rpm = 100.0;
        CHECK(guard.reset(feedback, true, false));
    }

    {
        protection::FamilyGuard guard(config);
        feedback.speed_rpm = 4000.0;
        feedback.phase_current_a = {2.0, 2.0, 0.0};
        (void)guard.update(1'000'000, feedback, true, false);
        (void)guard.update(2'000'000, feedback, true, false);
        CHECK(guard.latched());
        // The phase-loss cause clears, but the simultaneous overspeed keeps
        // the latch.
        feedback.phase_current_a = {2.0, 2.0, 2.0};
        CHECK(!guard.reset(feedback, true, false));
        feedback.speed_rpm = 100.0;
        CHECK(guard.reset(feedback, true, false));
    }

    {
        protection::FamilyGuard guard(config);
        feedback.speed_rpm = 0.0;
        feedback.field_current_a = 0.0;
        (void)guard.update(1'000'000, feedback, true, true);
        (void)guard.update(2'000'000, feedback, true, true);
        CHECK(guard.latched());
        CHECK(!guard.reset(feedback, true, true));
        feedback.field_current_a = 1.0;
        CHECK(guard.reset(feedback, true, true));
    }
}

TEST(bench_phase_loss_reset_requires_verified_clearance) {
    FamilyBenchConfig config = bench_config(
        induction_motor(InductionRotor::SquirrelCage),
        base_config(MotorFamily::Induction, Variant::InductionSquirrelCage));
    FamilyBench bench(config);
    run_speed_bench(bench, 500.0, 1000);
    bench.inject_phase_loss(0);
    bench.advance_ms(400);
    auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Fault);
    CHECK(snapshot.family_latched);

    bench.reset();
    bench.advance_ms(50);
    snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Fault);
    CHECK(snapshot.family_latched);

    // Even after the physical fault is removed, a de-energized axis cannot
    // prove phase continuity; the safe block remains until a verified
    // maintenance/enable procedure exists.
    bench.clear_bench_faults();
    bench.advance_ms(10);
    bench.reset();
    bench.advance_ms(50);
    snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Fault);
    CHECK(snapshot.family_latched);
}

TEST(bench_regenerative_braking_enables_chopper) {
    ControllerConfig controller =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    controller.torque_constant_nm_per_a = 0.055;
    controller.maximum_current_a = 10.0;
    FamilyBenchConfig config =
        bench_config(dc_motor(0.0), controller);
    config.braking_available = true;
    config.braking.mode = power::BrakeMode::Chopper;
    config.braking.resistance = 5.0;
    config.braking.chopper_on_voltage = 23.0;
    config.braking.chopper_full_on_voltage = 25.0;
    config.braking.max_absorption_current = 10.0;
    config.braking.max_bus_voltage = 30.0;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(1500.0);
    bench.advance_ms(800);
    bench.set_mode(ControlMode::Torque);
    bench.set_torque_reference(-0.5);
    bench.advance_ms(100);
    const auto snapshot = bench.snapshot();
    CHECK(!snapshot.protection_latched);
    CHECK(snapshot.state == state::State::Running);
    CHECK(snapshot.brake_power_w > 0.0);
    CHECK(snapshot.bus_voltage_v <= 30.0);
}

TEST(bench_encoder_loss_invalidates_speed_and_angles) {
    {
        ControllerConfig controller =
            base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
        controller.pole_pairs = 2;
        controller.phase_count = 3;
        controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
        controller.maximum_current_a = 4.0;
        controller.torque_constant_nm_per_a = 0.15;
        controller.current_loop.stator_resistance_ohm = 0.5;
        controller.current_loop.d_inductance_h = 0.002;
        controller.current_loop.q_inductance_h = 0.002;
        controller.current_loop.flux_linkage_wb = 0.05;
        controller.current_loop.maximum_voltage_v = 20.0;
        controller.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        controller.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        FamilyBench bench(bench_config(pmsm_motor(PmsmVariant::SurfaceMounted),
                                       controller));
        bench.enable();
        bench.advance_ms(10);
        bench.start_speed(400.0);
        bench.advance_ms(600);
        CHECK(bench.feedback().speed_valid);
        CHECK(bench.feedback().mechanical_angle_valid);
        bench.inject_encoder_loss(true);
        bench.advance_ms(5);
        CHECK(!bench.feedback().speed_valid);
        CHECK(!bench.feedback().mechanical_angle_valid);
        CHECK(!bench.feedback().electrical_angle_valid);
        for (double duty : bench.drive_output().phase_duty) {
            CHECK_NEAR(duty, 0.5, 1.0e-12);
        }
        bench.advance_ms(200);
        CHECK(bench.snapshot().state != state::State::Running);
        CHECK(!bench.snapshot().enabled);
        CHECK(!bench.write_enabled());
        CHECK(!bench.protection().speed_known);
    }
    {
        ControllerConfig controller =
            base_config(MotorFamily::Srm, Variant::SrmAnalyticMap);
        controller.phase_count = 3;
        controller.rotor_teeth = 6;
        controller.maximum_speed_rpm = 600.0;
        controller.speed = motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
        controller.maximum_current_a = 0.7;
        controller.srm_turn_on_rad = motors::kPi;
        controller.srm_turn_off_rad = 1.95 * motors::kPi;
        controller.srm_current_hysteresis_a = 0.03;
        controller.speed_filter_time_s = 0.003;
        FamilyBenchConfig config = bench_config(
            srm_motor(), controller);
        config.control_period_ns = 100'000;
        FamilyBench bench(config);
        bench.enable();
        bench.advance_ms(10);
        bench.start_speed(90.0);
        bench.advance_ms(1500);
        CHECK(bench.feedback().speed_valid);
        bench.inject_encoder_loss(true);
        bench.advance_ms(5);
        CHECK(!bench.feedback().speed_valid);
        CHECK(!bench.feedback().mechanical_angle_valid);
        CHECK(!bench.feedback().electrical_angle_valid);
        for (double duty : bench.drive_output().phase_duty) {
            CHECK_NEAR(duty, 0.0, 1.0e-12);
        }
    }
    {
        ControllerConfig controller =
            base_config(MotorFamily::Stepper, Variant::StepperHybrid);
        controller.phase_count = 3;
        controller.rotor_teeth = 50;
        controller.maximum_speed_rpm = 600.0;
        controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
        controller.maximum_current_a = 0.5;
        controller.stepper_current =
            motion::PiConfig{0.1, 20.0, 0.002, -1.0, 1.0};
        controller.stepper_amplitude = 0.9;
        FamilyBenchConfig config = bench_config(
            stepper_motor(StepperVariant::Hybrid, 3), controller);
        config.control_period_ns = 1'000'000;
        FamilyBench bench(config);
        bench.enable();
        bench.advance_ms(10);
        bench.start_speed(60.0);
        bench.advance_ms(1500);
        CHECK(bench.feedback().speed_valid);
        bench.inject_encoder_loss(true);
        bench.advance_ms(5);
        CHECK(!bench.feedback().speed_valid);
        CHECK(!bench.feedback().mechanical_angle_valid);
        CHECK(!bench.feedback().electrical_angle_valid);
        for (double duty : bench.drive_output().phase_duty) {
            CHECK_NEAR(duty, 0.5, 1.0e-12);
        }
    }
}

TEST(bench_fault_injection_stops_and_latches) {
    FamilyBenchConfig config = bench_config(
        dc_motor(), base_config(MotorFamily::Dc, Variant::DcPermanentMagnet));
    config.controller.speed = motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    config.controller.maximum_current_a = 10.0;
    FamilyBench bench(config);
    run_speed_bench(bench, 800.0, 600);
    bench.inject_bus_voltage(5.0);
    bench.advance_ms(200);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Fault);
    CHECK(snapshot.protection_latched);
    CHECK(!snapshot.enabled);
    CHECK(bench.write_enabled() == false);
}

TEST(multi_axis_position_move_is_coordinated) {
    ControllerConfig controller =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    controller.speed = motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    controller.maximum_current_a = 10.0;
    controller.position_profile.maximum_speed_rad_s = 8.0;
    controller.position_profile.acceleration_rad_s2 = 20.0;
    controller.position_profile.deceleration_rad_s2 = 20.0;
    FamilyBenchConfig config_a = bench_config(dc_motor(0.0), controller);
    FamilyBenchConfig config_b = bench_config(dc_motor(0.0), controller);
    FamilyBenchConfig config_c = bench_config(dc_motor(0.0), controller);
    FamilyBench axis_a(config_a);
    FamilyBench axis_b(config_b);
    FamilyBench axis_c(config_c);
    integration::MultiAxisGroup group(5.0);
    group.add_axis(axis_a, 1.0, 0.0);
    group.add_axis(axis_b, 1.0, 0.5);
    group.add_axis(axis_c, 1.0, 1.0);
    group.enable_and_start(0.0);
    group.move_master_to(2.0, 2000);
    const auto snapshot = group.snapshot();
    CHECK(!snapshot.faulted);
    CHECK(snapshot.axis_count == 3);
    CHECK_NEAR(snapshot.axes[0].position_rad, 2.0, 0.05);
    CHECK_NEAR(snapshot.axes[1].position_rad, 2.5, 0.05);
    CHECK_NEAR(snapshot.axes[2].position_rad, 3.0, 0.05);
    CHECK(snapshot.maximum_position_error_rad < 0.6);
}

TEST(multi_axis_fault_stops_the_group) {
    ControllerConfig controller =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    controller.speed = motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    controller.maximum_current_a = 10.0;
    FamilyBenchConfig config_a = bench_config(dc_motor(0.0), controller);
    FamilyBenchConfig config_b = bench_config(dc_motor(0.0), controller);
    FamilyBench axis_a(config_a);
    FamilyBench axis_b(config_b);
    integration::MultiAxisGroup group(100.0);
    group.add_axis(axis_a, 1.0, 0.0);
    group.add_axis(axis_b, 1.0, 0.0);
    group.enable_and_start(300.0);
    group.advance_ms(300);
    CHECK(!group.faulted());
    axis_b.inject_bus_voltage(5.0);
    group.advance_ms(200);
    CHECK(group.faulted());
    CHECK(!group.snapshot().running);
    CHECK(axis_a.snapshot().state != state::State::Running);
    CHECK(axis_b.snapshot().state != state::State::Running);
}

TEST(controller_rejects_missing_feedback_without_inventing_speed) {
    ControllerConfig config = base_config(MotorFamily::Pmsm, Variant::PmsmSurfaceMounted);
    MotorController controller(config);
    controller.set_enabled(true);
    FamilyFeedback feedback = basic_feedback(MotorFamily::Pmsm);
    feedback.speed_valid = false;
    const DriveOutput output = controller.update(feedback, 0.001);
    CHECK(!output.valid);
    CHECK(output.neutral());
}

TEST(position_mode_requires_valid_mechanical_angle) {
    const struct {
        MotorFamily family;
        Variant variant;
    } cases[] = {
        {MotorFamily::Dc, Variant::DcPermanentMagnet},
        {MotorFamily::Bldc, Variant::BldcTrapezoidal},
        {MotorFamily::Pmsm, Variant::PmsmSurfaceMounted},
        {MotorFamily::Induction, Variant::InductionSquirrelCage},
        {MotorFamily::Synchronous, Variant::SynchronousSalient},
        {MotorFamily::Stepper, Variant::StepperHybrid},
        {MotorFamily::Srm, Variant::SrmAnalyticMap}};

    for (const auto& item : cases) {
        ControllerConfig config = base_config(item.family, item.variant);
        config.maximum_current_a = 5.0;
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_position_reference_rad(1.0);

        FamilyFeedback feedback = basic_feedback(item.family);
        feedback.speed_rpm = 0.0;
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = false;
        feedback.mechanical_angle_rad = 0.7;  // must not be used
        feedback.electrical_angle_valid = true;
        feedback.electrical_angle_rad = 0.0;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        feedback.field_current_a = 1.0;
        feedback.field_valid = true;

        DriveOutput output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
        CHECK_NEAR(controller.current_speed_reference_rpm(), 0.0, 1e-12);
        CHECK_NEAR(controller.snapshot().position_reference_rad, 0.0, 1e-12);

        // A valid flag with a non-finite value is still invalid feedback.
        feedback.mechanical_angle_valid = true;
        feedback.mechanical_angle_rad = std::nan("");
        output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
        CHECK_NEAR(controller.current_speed_reference_rpm(), 0.0, 1e-12);

        // Feedback recovery alone does not authorize motion. A maintained
        // enable cycle must not clear the inhibition.
        feedback.mechanical_angle_valid = true;
        feedback.mechanical_angle_rad = 0.2;
        output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
        CHECK(controller.snapshot().position_resume_inhibited);
        CHECK_NEAR(controller.current_speed_reference_rpm(), 0.0, 1e-12);
        CHECK_NEAR(controller.snapshot().position_reference_rad, 0.0, 1e-12);

        controller.set_enabled(false);
        controller.set_enabled(true);
        output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(controller.snapshot().position_resume_inhibited);

        // An explicit resume authorization reseeds from the measured
        // position and preserves the pending target 1.0 rad.
        controller.authorize_position_resume();
        output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        CHECK(!controller.snapshot().position_resume_inhibited);
        CHECK_NEAR(controller.snapshot().position_reference_rad, 0.2, 0.01);
        CHECK(std::abs(controller.current_speed_reference_rpm()) < 100.0);
    }
}

TEST(position_feedback_loss_requires_explicit_authorization) {
    const struct {
        MotorFamily family;
        Variant variant;
    } cases[] = {{MotorFamily::Dc, Variant::DcPermanentMagnet},
                 {MotorFamily::Pmsm, Variant::PmsmSurfaceMounted}};

    for (const auto& item : cases) {
        ControllerConfig config = base_config(item.family, item.variant);
        config.maximum_current_a = 4.0;
        MotorController controller(config);
        controller.set_enabled(true);
        controller.set_position_reference_rad(1.0);

        FamilyFeedback feedback = basic_feedback(item.family);
        feedback.speed_rpm = 0.0;
        feedback.speed_valid = true;
        feedback.mechanical_angle_valid = true;
        feedback.mechanical_angle_rad = 0.1;
        feedback.electrical_angle_valid = true;
        feedback.electrical_angle_rad = 0.0;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        feedback.q_current_a = 0.0;
        feedback.field_current_a = 1.0;
        feedback.field_valid = true;

        for (int k = 0; k < 20; ++k) {
            (void)controller.update(feedback, 0.001);
        }
        CHECK(!controller.snapshot().position_resume_inhibited);
        const double before_loss =
            controller.snapshot().position_reference_rad;

        // Position feedback loss latches the inhibition.
        feedback.mechanical_angle_valid = false;
        DriveOutput output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(output.neutral());
        CHECK(controller.snapshot().position_resume_inhibited);

        // Premature authorization while feedback is still invalid must be
        // rejected and must not survive until a later valid recovery.
        CHECK(!controller.authorize_position_resume());
        CHECK(controller.snapshot().position_resume_inhibited);

        // Feedback recovers without a new authorization: the old target must
        // not resume automatically.
        feedback.mechanical_angle_valid = true;
        feedback.mechanical_angle_rad = 0.3;
        for (int k = 0; k < 5; ++k) {
            output = controller.update(feedback, 0.001);
            CHECK(!output.valid);
            CHECK(controller.snapshot().position_resume_inhibited);
        }
        CHECK_NEAR(controller.snapshot().position_reference_rad,
                   before_loss, 1e-12);
        CHECK_NEAR(controller.current_speed_reference_rpm(), 0.0, 1e-12);

        // A new position order issued after valid feedback is an explicit
        // authorization.
        controller.set_position_reference_rad(1.0);
        output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        CHECK(!controller.snapshot().position_resume_inhibited);
        CHECK_NEAR(controller.snapshot().position_reference_rad, 0.3, 0.01);

        // A new order issued while feedback is invalid must not authorize.
        feedback.mechanical_angle_valid = false;
        (void)controller.update(feedback, 0.001);
        controller.set_position_reference_rad(2.0);
        CHECK(controller.snapshot().position_resume_inhibited);
        feedback.mechanical_angle_valid = true;
        feedback.mechanical_angle_rad = 0.35;
        output = controller.update(feedback, 0.001);
        CHECK(!output.valid);
        CHECK(controller.snapshot().position_resume_inhibited);

        // Authorization after a valid update is accepted and reseeds the
        // profile from 0.35 rad while preserving the pending target 2.0 rad.
        CHECK(controller.authorize_position_resume());
        output = controller.update(feedback, 0.001);
        CHECK(output.valid);
        CHECK(!controller.snapshot().position_resume_inhibited);
        CHECK_NEAR(controller.snapshot().position_reference_rad, 0.35, 0.01);
    }
}

TEST(bench_is_deterministic) {
    auto make_snapshot = [] {
        FamilyBenchConfig config = bench_config(
            dc_motor(), base_config(MotorFamily::Dc, Variant::DcPermanentMagnet));
        config.controller.speed =
            motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
        config.controller.maximum_current_a = 10.0;
        FamilyBench bench(config);
        run_speed_bench(bench, 500.0, 300);
        const auto snapshot = bench.snapshot();
        return std::tuple<double, double, double, double>(
            snapshot.speed_rpm, snapshot.current_a, snapshot.bus_voltage_v,
            snapshot.position_rad);
    };
    const auto first = make_snapshot();
    const auto second = make_snapshot();
    CHECK_NEAR(std::get<0>(first), std::get<0>(second), 1.0e-12);
    CHECK_NEAR(std::get<1>(first), std::get<1>(second), 1.0e-12);
    CHECK_NEAR(std::get<2>(first), std::get<2>(second), 1.0e-12);
    CHECK_NEAR(std::get<3>(first), std::get<3>(second), 1.0e-12);
}

TEST(two_phase_stepper_microstepping_speed_inversion_and_position) {
    FamilyBench bench(two_phase_bench_config());
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(60.0);
    bench.advance_ms(5000);
    CHECK_NEAR(mean_speed(bench, 200), 60.0, 3.0);
    CHECK(bench.snapshot().state == state::State::Running);
    CHECK(!bench.snapshot().protection_latched);
    CHECK(!bench.snapshot().family_latched);

    bench.set_speed_reference(-60.0);
    bench.advance_ms(3000);
    CHECK_NEAR(mean_speed(bench, 200), -60.0, 3.0);

    bench.set_speed_reference(0.0);
    bench.advance_ms(500);
    bench.set_position_target(1.0);
    bench.advance_ms(5000);
    CHECK_NEAR(bench.snapshot().position_rad, 1.0, 0.05);

    // A 0.01 rad move is far below one full step (2*pi/200 = 0.0314 rad).
    // The relative move verifies microstep resolution independently of the
    // absolute position error.
    const double before = bench.snapshot().position_rad;
    bench.set_position_target(before + 0.01);
    bench.advance_ms(1500);
    CHECK_NEAR(bench.snapshot().position_rad - before, 0.01, 0.015);

    bench.set_speed_reference(60.0);
    bench.advance_ms(3000);
    bench.set_load_torque(0.01);
    bench.advance_ms(1500);
    CHECK_NEAR(mean_speed(bench, 200), 60.0, 3.0);
    CHECK(!bench.snapshot().protection_latched);
    bench.set_load_torque(0.0);
}

TEST(two_phase_stepper_excess_load_trips_family_guard) {
    FamilyBenchConfig step_config = two_phase_bench_config();
    step_config.thresholds.acceleration_factor = 1.0e6;
    step_config.thresholds.acceleration_margin_rpm_s = 1.0e9;
    step_config.thresholds.reversal_time_ns = 5'000'000'000;
    FamilyBench bench(step_config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(0.0);
    bench.advance_ms(20);
    bench.set_position_target(1.0);
    bench.set_load_torque(1.0);  // above the pull-out torque of this machine
    bench.advance_ms(1500);
    const auto snapshot = bench.snapshot();
    CHECK(snapshot.state == state::State::Fault);
    CHECK(snapshot.family_latched);
    // The 1 N m load cannot be held by this machine and drags the rotor; the
    // overspeed protection has priority over the following-error detector.
    CHECK(snapshot.family_fault != protection::FamilyFault::None);
    CHECK(std::abs(snapshot.position_rad - 1.0) > 0.5);
}

TEST(induction_precision_load_and_reversal) {
    ControllerConfig controller =
        base_config(MotorFamily::Induction, Variant::InductionSquirrelCage);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.vf_boost = 0.08;
    controller.vf_nominal_frequency_hz = 50.0;
    controller.slip_gain_rad_s_per_a = 2.0;
    controller.speed_filter_time_s = 0.002;
    FamilyBenchConfig config = bench_config(
        induction_motor(InductionRotor::SquirrelCage), controller);
    config.thresholds.reversal_time_ns = 5'000'000'000;
    FamilyBench bench(config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(500.0);
    bench.advance_ms(2500);
    CHECK_NEAR(mean_speed(bench, 200), 500.0, 25.0);
    CHECK(!bench.snapshot().protection_latched);
    bench.set_load_torque(0.03);
    bench.advance_ms(2000);
    CHECK_NEAR(mean_speed(bench, 200), 500.0, 25.0);
    bench.set_load_torque(0.0);
    bench.set_speed_reference(-500.0);
    bench.advance_ms(5000);
    CHECK_NEAR(mean_speed(bench, 200), -500.0, 25.0);
    CHECK(bench.snapshot().state == state::State::Running);
}

TEST(synchronous_precision_load_position_and_field) {
    ControllerConfig controller =
        base_config(MotorFamily::Synchronous,
                    Variant::SynchronousCylindrical);
    controller.pole_pairs = 2;
    controller.phase_count = 3;
    controller.maximum_speed_rpm = 600.0;
    controller.speed = motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
    controller.maximum_current_a = 5.0;
    controller.field_resistance_ohm = 2.0;
    controller.field_current_reference_a = 1.0;
    controller.speed_filter_time_s = 0.001;
    controller.current_loop.stator_resistance_ohm = 0.5;
    controller.current_loop.d_inductance_h = 0.02;
    controller.current_loop.q_inductance_h = 0.02;
    controller.current_loop.flux_linkage_wb = 0.018;
    controller.current_loop.maximum_voltage_v = 20.0;
    controller.current_loop.d_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    controller.current_loop.q_axis =
        motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
    FamilyBenchConfig sync_config = bench_config(synchronous_motor(), controller);
    sync_config.thresholds.reversal_time_ns = 5'000'000'000;
    FamilyBench bench(sync_config);
    bench.enable();
    bench.advance_ms(10);
    bench.start_speed(500.0);
    bench.advance_ms(1500);
    CHECK_NEAR(mean_speed(bench, 200), 500.0, 25.0);
    CHECK_NEAR(bench.snapshot().field_current_a, 1.0, 0.1);
    bench.set_load_torque(0.03);
    bench.advance_ms(1000);
    CHECK_NEAR(mean_speed(bench, 200), 500.0, 25.0);
    bench.set_load_torque(0.0);
    bench.set_speed_reference(-500.0);
    bench.advance_ms(4000);
    CHECK_NEAR(mean_speed(bench, 200), -500.0, 25.0);
    CHECK(bench.snapshot().state == state::State::Running);
}

TEST(srm_precision_load_and_reversal) {
    for (const bool tabulated : {false}) {
        ControllerConfig controller =
            base_config(MotorFamily::Srm,
                        tabulated ? Variant::SrmTabulatedMap
                                  : Variant::SrmAnalyticMap);
        controller.phase_count = 3;
        controller.rotor_teeth = 6;
        controller.maximum_speed_rpm = 600.0;
        controller.speed = motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
        controller.maximum_current_a = 0.7;
        controller.srm_turn_on_rad = motors::kPi;
        controller.srm_turn_off_rad = 1.95 * motors::kPi;
        controller.srm_current_hysteresis_a = 0.03;
        controller.speed_filter_time_s = 0.003;
        std::shared_ptr<SrmMotorModel> motor;
        if (tabulated) {
            std::vector<double> currents;
            std::vector<double> angles;
            std::vector<std::vector<double>> flux;
            for (int i = -10; i <= 10; ++i) currents.push_back(i * 5.0);
            for (int a = 0; a < 24; ++a) {
                angles.push_back(motors::kTwoPi * a / 24.0);
            }
            for (double current : currents) {
                std::vector<double> row;
                for (double angle : angles) {
                    const double inductance =
                        0.001 + 0.0045 * (1.0 + std::cos(6.0 * angle));
                    row.push_back(inductance * 5.0 *
                                  std::tanh(current / 5.0));
                }
                flux.push_back(std::move(row));
            }
            SrmParameters p;
            p.phase_count = 3;
            p.rotor_teeth = 6;
            p.phase_resistance = 0.5;
            p.flux_map = std::make_shared<motors::TabulatedFluxMap>(
                std::move(currents), std::move(angles), std::move(flux));
            p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
            p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
            motor = std::make_shared<SrmMotorModel>(p);
        } else {
            SrmParameters p;
            p.phase_count = 3;
            p.rotor_teeth = 6;
            p.phase_resistance = 0.5;
            p.flux_map =
                std::make_shared<motors::AnalyticSrmFluxMap>(0.001, 0.01, 5.0, 6);
            p.mechanical = mechanical(0.001, 1.0e-4, 0.0, 0.0);
            p.thermal = ThermalParameters::two_node(10.0, 3.0, 1.0, 0.5);
            motor = std::make_shared<SrmMotorModel>(p);
        }
        FamilyBenchConfig config = bench_config(motor, controller);
        config.control_period_ns = 100'000;
            FamilyBench bench(config);
        bench.enable();
        bench.advance_ms(10);
        bench.start_speed(90.0);
        bench.advance_ms(3000);
        CHECK_NEAR(mean_speed(bench, 200), 90.0, 4.5);
        CHECK(!bench.snapshot().protection_latched);
        bench.set_load_torque(0.002);
        bench.advance_ms(2000);
        CHECK_NEAR(mean_speed(bench, 200), 90.0, 4.5);
        bench.set_load_torque(0.0);
    }
}

TEST(srm_tabulated_flux_map_rejects_remanence) {
    std::vector<double> currents{-1.0, 0.0, 1.0};
    std::vector<double> angles{0.0, 0.5 * motors::kPi, motors::kPi,
                               1.5 * motors::kPi};
    std::vector<std::vector<double>> flux;
    for (double current : currents) {
        std::vector<double> row;
        for ([[maybe_unused]] double angle : angles) {
            row.push_back(current > 0.0 ? 0.02 : (current < 0.0 ? -0.02 : 0.01));
        }
        flux.push_back(std::move(row));
    }
    bool threw = false;
    try {
        motors::TabulatedFluxMap map(currents, angles, flux);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    // Removing the bias makes the same grid admissible.
    for (auto& row : flux) {
        if (row[0] == 0.01) {
            for (double& value : row) value = 0.0;
        }
    }
    threw = false;
    try {
        motors::TabulatedFluxMap map(currents, angles, flux);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(!threw);
}

TEST(srm_tabulated_flux_map_bilinear_oracle) {
    constexpr double lmin = 0.001;
    constexpr double lmax = 0.010;
    constexpr double isat = 5.0;
    constexpr int teeth = 6;
    motors::AnalyticSrmFluxMap analytic(lmin, lmax, isat, teeth);
    std::vector<double> currents;
    std::vector<double> angles;
    std::vector<std::vector<double>> flux;
    for (int i = -20; i <= 20; ++i) currents.push_back(0.5 * i);
    for (int j = 0; j < 120; ++j) angles.push_back(motors::kTwoPi * j / 120.0);
    for (double current : currents) {
        std::vector<double> row;
        for (double angle : angles) row.push_back(analytic.flux(current, angle));
        flux.push_back(std::move(row));
    }
    motors::TabulatedFluxMap map(currents, angles, flux);

    double peak_torque = 0.0;
    double peak_coenergy = 0.0;
    double peak_incremental = 0.0;
    double peak_angle_slope = 0.0;
    for (double current : currents) {
        for (double angle : angles) {
            peak_torque = std::max(peak_torque, std::abs(analytic.torque(current, angle)));
            peak_coenergy =
                std::max(peak_coenergy, std::abs(analytic.coenergy(current, angle)));
            peak_incremental = std::max(
                peak_incremental, std::abs(analytic.dflux_dcurrent(current, angle)));
            peak_angle_slope = std::max(
                peak_angle_slope, std::abs(analytic.dflux_dtheta(current, angle)));
        }
    }
    CHECK(peak_torque > 0.0);
    CHECK(peak_coenergy > 0.0);

    double torque_error = 0.0;
    double coenergy_error = 0.0;
    double incremental_error = 0.0;
    double angle_slope_error = 0.0;
    for (std::size_t a = 0; a < currents.size(); ++a) {
        for (std::size_t b = 0; b < angles.size(); ++b) {
            const double current = currents[a];
            const double angle = angles[b];
            // Interpolation reproduces the tabulated nodes.
            CHECK_NEAR(map.flux(current, angle), flux[a][b], 1.0e-12);
            torque_error = std::max(
                torque_error,
                std::abs(map.torque(current, angle) - analytic.torque(current, angle)) /
                    peak_torque);
            coenergy_error = std::max(
                coenergy_error,
                std::abs(map.coenergy(current, angle) -
                         analytic.coenergy(current, angle)) /
                    peak_coenergy);
            incremental_error = std::max(
                incremental_error,
                std::abs(map.dflux_dcurrent(current, angle) -
                         analytic.dflux_dcurrent(current, angle)) /
                    peak_incremental);
            angle_slope_error = std::max(
                angle_slope_error,
                std::abs(map.dflux_dtheta(current, angle) -
                         analytic.dflux_dtheta(current, angle)) /
                    peak_angle_slope);
            CHECK(map.coenergy(current, angle) >= -1.0e-15);
            CHECK_NEAR(map.flux(-current, angle), -map.flux(current, angle), 1.0e-12);
            CHECK_NEAR(map.coenergy(-current, angle), map.coenergy(current, angle),
                       1.0e-12);
            CHECK_NEAR(map.torque(-current, angle), map.torque(current, angle),
                       1.0e-12);
        }
    }
    CHECK_NEAR(map.flux(0.0, 0.37), 0.0, 1.0e-15);
    CHECK_NEAR(map.coenergy(0.0, 0.37), 0.0, 1.0e-15);
    CHECK_NEAR(map.torque(0.0, 0.37), 0.0, 1.0e-15);
    CHECK(torque_error <= 0.02);
    CHECK(coenergy_error <= 0.01);
    CHECK(incremental_error <= 0.01);
    CHECK(angle_slope_error <= 0.02);

    // Mid-cell bilinear interpolation against the analytic reference.
    double flux_midpoint_error = 0.0;
    double torque_midpoint_error = 0.0;
    for (std::size_t a = 0; a + 1 < currents.size(); ++a) {
        for (std::size_t b = 0; b + 1 < angles.size(); ++b) {
            const double current = 0.5 * (currents[a] + currents[a + 1]);
            const double angle = 0.5 * (angles[b] + angles[b + 1]);
            flux_midpoint_error = std::max(
                flux_midpoint_error,
                std::abs(map.flux(current, angle) - analytic.flux(current, angle)) /
                    (isat * lmax));
            torque_midpoint_error = std::max(
                torque_midpoint_error,
                std::abs(map.torque(current, angle) - analytic.torque(current, angle)) /
                    peak_torque);
        }
    }
    CHECK(flux_midpoint_error <= 0.01);
    CHECK(torque_midpoint_error <= 0.01);
}

int main() {
    for (const TestCase& test : registry()) {
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << "EXCEPTION in " << test.name << ": " << error.what()
                      << "\n";
            ++g_failures;
        }
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

TEST(svm_index_uses_peak_phase_over_half_bus) {
    const auto result = control::voltage_to_svm(10.0, 0.0, 24.0);
    CHECK_NEAR(result.modulation_index, 10.0 / 12.0, 1e-12);
    CHECK(!result.limited);
    // Full linear SVM: Vdc/sqrt(3) maps to 2/sqrt(3).
    const auto full = control::voltage_to_svm(24.0 / std::sqrt(3.0), 0.0, 24.0);
    CHECK_NEAR(full.modulation_index, control::kSvmLinearLimit, 1e-12);
    CHECK(!full.limited);
    const auto limited = control::voltage_to_svm(20.0, 0.0, 24.0);
    CHECK_NEAR(limited.modulation_index, control::kSvmLinearLimit, 1e-12);
    CHECK(limited.limited);
}

TEST(svm_rejects_non_finite_inputs_and_separates_saturation) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const struct {
        double alpha;
        double beta;
        double bus;
        double limit;
    } cases[] = {
        {nan, 0.0, 24.0, control::kSvmLinearLimit},
        {0.0, inf, 24.0, control::kSvmLinearLimit},
        {10.0, 0.0, nan, control::kSvmLinearLimit},
        {10.0, 0.0, 24.0, nan},
        {1.7e308, 1.7e308, 24.0, control::kSvmLinearLimit},
    };
    for (const auto& item : cases) {
        const auto result = control::voltage_to_svm(
            item.alpha, item.beta, item.bus, item.limit);
        CHECK(result.modulation_index == 0.0);
        CHECK(result.angle_rad == 0.0);
        CHECK(result.limited);
        CHECK(!result.valid);
    }

    const auto finite = control::voltage_to_svm(10.0, 0.0, 24.0);
    CHECK(finite.valid);
    CHECK(!finite.limited);
    const auto saturated = control::voltage_to_svm(20.0, 0.0, 24.0);
    CHECK(saturated.valid);
    CHECK(saturated.limited);
    CHECK_NEAR(saturated.modulation_index, control::kSvmLinearLimit, 1e-12);
}

TEST(dq_current_loop_vector_limit_corrects_both_integrators) {
    control::CurrentLoopConfig config;
    config.maximum_voltage_v = 20.0;
    config.d_axis = motion::PiConfig{0.0, 30.0, 0.002, -20.0, 20.0};
    config.q_axis = motion::PiConfig{0.0, 30.0, 0.002, -20.0, 20.0};
    control::CurrentLoop loop(config);
    control::CurrentLoopOutput output;
    for (int k = 0; k < 1000; ++k) {
        output = loop.update(20.0, 20.0, 0.0, 0.0, 0.0, 0.001);
    }
    CHECK_NEAR(std::hypot(output.d_voltage_v, output.q_voltage_v), 20.0,
               1e-9);
    // Without the shared-vector correction the integrators would sit at 20.
    // With it they converge to the applied per-axis voltage 20/sqrt(2).
    CHECK(std::abs(loop.d_integrator()) < 15.0);
    CHECK(std::abs(loop.q_integrator()) < 15.0);
    CHECK(loop.d_integrator() > 0.0);
    CHECK(loop.q_integrator() > 0.0);
}

TEST(current_loop_dynamic_voltage_limit_matches_svm) {
    control::CurrentLoopConfig config;
    config.maximum_voltage_v = 20.0;
    config.stator_resistance_ohm = 0.5;
    config.d_inductance_h = 0.002;
    config.q_inductance_h = 0.002;
    config.flux_linkage_wb = 0.0;
    config.d_axis = motion::PiConfig{0.2, 50.0, 0.002, -20.0, 20.0};
    config.q_axis = motion::PiConfig{0.2, 50.0, 0.002, -20.0, 20.0};

    auto saturated_magnitude = [&](double bus_voltage,
                                   double modulation_limit) {
        control::CurrentLoop loop(config);
        double magnitude = 0.0;
        for (int k = 0; k < 500; ++k) {
            const auto out = loop.update(20.0, 20.0, 0.0, 0.0, 0.0,
                                         0.001, bus_voltage,
                                         modulation_limit);
            magnitude = std::hypot(out.d_voltage_v, out.q_voltage_v);
        }
        return magnitude;
    };

    CHECK_NEAR(saturated_magnitude(24.0, control::kSvmLinearLimit),
               24.0 / std::sqrt(3.0), 1e-9);
    CHECK_NEAR(saturated_magnitude(32.0, control::kSvmLinearLimit),
               32.0 / std::sqrt(3.0), 1e-9);
    // An explicit sinusoidal-modulation ceiling (index 1.0) is tighter than
    // the linear SVM limit and must be honored.
    CHECK_NEAR(saturated_magnitude(24.0, 1.0), 12.0, 1e-9);
    // Modulation ceilings above the linear SVM limit are clamped to 2/sqrt(3).
    CHECK_NEAR(saturated_magnitude(24.0, 2.0),
               24.0 / std::sqrt(3.0), 1e-9);

    // Individual axis saturation must use the same shared vector limit.
    auto individual_axis_magnitude = [&](double d_reference,
                                         double q_reference) {
        control::CurrentLoop loop(config);
        double magnitude = 0.0;
        for (int k = 0; k < 500; ++k) {
            const auto out = loop.update(d_reference, q_reference, 0.0, 0.0,
                                         0.0, 0.001, 24.0,
                                         control::kSvmLinearLimit);
            magnitude = std::hypot(out.d_voltage_v, out.q_voltage_v);
        }
        return magnitude;
    };
    CHECK_NEAR(individual_axis_magnitude(20.0, 0.0),
               24.0 / std::sqrt(3.0), 1e-9);
    CHECK_NEAR(individual_axis_magnitude(0.0, 20.0),
               24.0 / std::sqrt(3.0), 1e-9);

    bool threw = false;
    try {
        control::CurrentLoop loop(config);
        (void)loop.update(1.0, 1.0, 0.0, 0.0, 0.0, 0.001, 0.0,
                          control::kSvmLinearLimit);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        control::CurrentLoop loop(config);
        (void)loop.update(1.0, 1.0, 0.0, 0.0, 0.0, 0.001, std::nan(""),
                          control::kSvmLinearLimit);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        control::CurrentLoop loop(config);
        (void)loop.update(std::nan(""), 1.0, 0.0, 0.0, 0.0, 0.001);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(current_loop_recovers_after_prolonged_voltage_saturation) {
    control::CurrentLoopConfig config;
    config.maximum_voltage_v = 20.0;
    config.stator_resistance_ohm = 0.5;
    config.d_inductance_h = 0.002;
    config.q_inductance_h = 0.002;
    config.flux_linkage_wb = 0.0;
    config.d_axis = motion::PiConfig{0.2, 50.0, 0.002, -20.0, 20.0};
    config.q_axis = motion::PiConfig{0.2, 50.0, 0.002, -20.0, 20.0};
    control::CurrentLoop loop(config);

    const double dt = 0.001;
    const double resistance = config.stator_resistance_ohm;
    const double inductance = config.d_inductance_h;
    double id = 0.0;
    double iq = 0.0;
    auto plant_step = [&](const control::CurrentLoopOutput& out) {
        id += dt * (out.d_voltage_v - resistance * id) / inductance;
        iq += dt * (out.q_voltage_v - resistance * iq) / inductance;
    };

    for (int k = 0; k < 2000; ++k) {
        const auto out = loop.update(20.0, 20.0, id, iq, 0.0, dt, 24.0,
                                     control::kSvmLinearLimit);
        CHECK(std::hypot(out.d_voltage_v, out.q_voltage_v) <=
              24.0 / std::sqrt(3.0) + 1e-9);
        plant_step(out);
    }
    CHECK(id > 15.0);
    CHECK(iq > 15.0);

    for (int k = 0; k < 2000; ++k) {
        const auto out = loop.update(0.0, 0.0, id, iq, 0.0, dt, 24.0,
                                     control::kSvmLinearLimit);
        CHECK(std::hypot(out.d_voltage_v, out.q_voltage_v) <=
              24.0 / std::sqrt(3.0) + 1e-9);
        plant_step(out);
    }
    CHECK(std::abs(id) < 0.5);
    CHECK(std::abs(iq) < 0.5);
    CHECK(std::isfinite(loop.d_integrator()));
    CHECK(std::isfinite(loop.q_integrator()));
}

TEST(dq_current_loop_uses_dynamic_svm_limit_for_pmsm_and_synchronous) {
    const struct {
        MotorFamily family;
        Variant variant;
        double speed_rpm;
    } cases[] = {{MotorFamily::Pmsm, Variant::PmsmSurfaceMounted, 800.0},
                 {MotorFamily::Synchronous, Variant::SynchronousCylindrical,
                  3000.0}};
    for (const auto& item : cases) {
        ControllerConfig config = base_config(item.family, item.variant);
        config.pole_pairs = 2;
        config.phase_count = 3;
        config.maximum_current_a = 5.0;
        config.current_loop.maximum_voltage_v = 20.0;
        config.current_loop.stator_resistance_ohm = 0.5;
        config.current_loop.d_inductance_h = 0.002;
        config.current_loop.q_inductance_h = 0.002;
        config.current_loop.flux_linkage_wb = 0.05;
        config.current_loop.d_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        config.current_loop.q_axis =
            motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        MotorController controller(config);
        controller.set_enabled(true);
        FamilyFeedback feedback = basic_feedback(item.family);
        feedback.speed_rpm = item.speed_rpm;
        feedback.speed_valid = true;
        feedback.dq_valid = true;
        feedback.d_current_a = 0.0;
        // The speed loop commands the full negative current because the
        // measured speed is above the zero reference. Matching that current
        // leaves the q-axis PI at zero, so the back-emf feed-forward alone
        // exceeds the linear SVM voltage limit.
        feedback.q_current_a = -5.0;
        feedback.field_current_a = 1.0;
        feedback.field_valid = true;
        DriveOutput output{};
        bool saw_saturation = false;
        for (int k = 0; k < 1000; ++k) {
            output = controller.update(feedback, 0.001);
            saw_saturation = saw_saturation || output.saturated;
        }
        CHECK(output.valid);
        CHECK(saw_saturation);
        CHECK(std::isfinite(output.modulation_index));
        CHECK(output.modulation_index <=
              control::kSvmLinearLimit + 1e-9);
    }
}

TEST(dc_speed_mode_respects_current_reference_limit) {
    ControllerConfig config =
        base_config(MotorFamily::Dc, Variant::DcPermanentMagnet);
    config.mode = ControlMode::Speed;
    config.maximum_current_a = 10.0;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.nominal_bus_voltage_v = 24.0;
    MotorController controller(config);
    controller.set_enabled(true);
    controller.set_speed_reference_rpm(1000.0);
    FamilyFeedback feedback = basic_feedback(MotorFamily::Dc);
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    feedback.phase_count = 1;
    feedback.phase_current_a[0] = 0.0;
    DriveOutput output{};
    for (int i = 0; i < 2000; ++i) {
        output = controller.update(feedback, 0.001);
        // Simple armature plant: L di/dt = duty*Vbus - R*i (omega=0).
        const double di = (output.duty * config.nominal_bus_voltage_v -
                           config.armature_resistance_ohm *
                               feedback.phase_current_a[0]) /
                          0.004;
        feedback.phase_current_a[0] += di * 0.001;
    }
    CHECK(output.current_reference_a <= config.maximum_current_a + 1e-9);
    CHECK(feedback.phase_current_a[0] <=
          config.maximum_current_a + 0.05);
    CHECK(output.duty <= config.maximum_current_a *
                              config.armature_resistance_ohm /
                              config.nominal_bus_voltage_v + 0.01);
}
