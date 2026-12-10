#include "controlcore/control/controller.hpp"

#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

using namespace controlcore;
using namespace controlcore::control;

namespace {

double measure_ns_per_update(MotorController& controller,
                             const FamilyFeedback& feedback,
                             double torque_reference, int iterations,
                             int repetitions) {
    controller.set_torque_reference_nm(torque_reference);
    for (int i = 0; i < 2000; ++i) {
        (void)controller.update(feedback, 0.001);
    }
    std::vector<double> samples;
    for (int r = 0; r < repetitions; ++r) {
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < iterations; ++i) {
            (void)controller.update(feedback, 0.001);
        }
        const auto end = std::chrono::steady_clock::now();
        samples.push_back(
            std::chrono::duration<double, std::nano>(end - start).count() /
            static_cast<double>(iterations));
    }
    double best = samples.front();
    for (double sample : samples) best = std::min(best, sample);
    return best;
}

}  // namespace

int main() {
    ControllerConfig config;
    config.family = MotorFamily::Pmsm;
    config.variant = Variant::PmsmInterior;
    config.mode = ControlMode::Torque;
    config.pole_pairs = 2;
    config.phase_count = 3;
    config.maximum_current_a = 4.0;
    config.torque_constant_nm_per_a = 0.15;
    config.current_loop.stator_resistance_ohm = 0.5;
    config.current_loop.d_inductance_h = 0.0015;
    config.current_loop.q_inductance_h = 0.0030;
    config.current_loop.flux_linkage_wb = 0.05;
    config.current_loop.maximum_voltage_v = 20.0;
    config.current_loop.d_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
    config.current_loop.q_axis =
        motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};

    MotorController controller(config);
    controller.set_enabled(true);
    controller.set_mode(ControlMode::Torque);

    FamilyFeedback feedback;
    feedback.bus_voltage_v = 24.0;
    feedback.bus_valid = true;
    feedback.speed_valid = true;
    feedback.speed_rpm = 0.0;
    feedback.mechanical_angle_valid = true;
    feedback.electrical_angle_valid = true;
    feedback.electrical_angle_rad = 0.0;
    feedback.dq_valid = true;
    feedback.d_current_a = 0.0;
    feedback.q_current_a = 0.0;
    feedback.phase_count = 3;

    constexpr int kIterations = 100'000;
    constexpr int kRepetitions = 5;
    const double reachable = measure_ns_per_update(
        controller, feedback, 0.3, kIterations, kRepetitions);
    const double saturated = measure_ns_per_update(
        controller, feedback, 1.0e9, kIterations, kRepetitions);

    feedback.speed_rpm = 1200.0;
    const double field_weakening = measure_ns_per_update(
        controller, feedback, 0.2, kIterations, kRepetitions);
    const double mtpv = measure_ns_per_update(
        controller, feedback, 1.0e9, kIterations, kRepetitions);

    std::cout << "mtpa_reachable_ns_per_update=" << reachable << "\n";
    std::cout << "mtpa_saturated_ns_per_update=" << saturated << "\n";
    std::cout << "mtpa_bisection_estimated_ns=" << (reachable - saturated)
              << "\n";
    std::cout << "field_weakening_ns_per_update=" << field_weakening << "\n";
    std::cout << "mtpv_ns_per_update=" << mtpv << "\n";
    std::cout << "timing_scope=host-cpu-not-wcet-not-jitter\n";
    return 0;
}
