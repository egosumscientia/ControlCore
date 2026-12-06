#pragma once

#include "controlcore/integration/family_bench.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"

#include <memory>

namespace controlcore_test {

inline std::shared_ptr<controlcore::motors::DcMotorModel> dc_motor(
    double constant_load = 0.0) {
    using namespace controlcore::motors;
    DcMotorParameters p;
    p.variant = DcVariant::PermanentMagnet;
    p.armature_resistance = 1.2;
    p.armature_inductance = 0.004;
    p.back_emf_constant = 0.055;
    p.torque_constant = 0.055;
    p.mechanical.rotor_inertia = 0.0005;
    p.mechanical.viscous_friction = 5.0e-5;
    p.mechanical.dry_friction = 0.0;
    p.mechanical.constant_load_torque = constant_load;
    p.mechanical.stiction_epsilon = 1.0e-3;
    p.thermal = ThermalParameters::two_node(80.0, 5.0, 2.5, 0.5, 293.15);
    return std::make_shared<DcMotorModel>(p);
}

inline controlcore::integration::FamilyBenchConfig dc_bench_config(
    double constant_load = 0.0) {
    using namespace controlcore;
    integration::FamilyBenchConfig config;
    config.motor = dc_motor(constant_load);
    config.controller.family = control::MotorFamily::Dc;
    config.controller.variant = control::Variant::DcPermanentMagnet;
    config.controller.speed =
        motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    config.controller.maximum_current_a = 10.0;
    config.controller.torque_constant_nm_per_a = 0.055;
    config.thresholds.overvoltage_v = 30.0;
    config.thresholds.undervoltage_v = 10.0;
    config.thresholds.power_loss_voltage_v = 8.0;
    config.thresholds.oc_timed_a = 12.0;
    config.thresholds.oc_instantaneous_a = 18.0;
    config.thresholds.oc_preventive_a = 10.0;
    config.thresholds.motor_stop_c = 130.0;
    config.thresholds.motor_warning_c = 110.0;
    config.thresholds.power_stop_c = 110.0;
    config.thresholds.power_warning_c = 100.0;
    config.overcurrent_threshold_a = 20.0;
    return config;
}

}  // namespace controlcore_test
