#pragma once

#include "../motion/pi.hpp"
#include "current_loop.hpp"
#include "modulation.hpp"
#include "position_profile.hpp"
#include "types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace controlcore::control {

// Variants contemplated by B7. The controller changes the algorithm where the
// electromagnetic variant requires it (field control, MTPA, unipolar stepper,
// reluctance commutation); it never treats a variant as a cosmetic label.
enum class Variant : std::uint8_t {
    DcPermanentMagnet,
    DcSeparatelyExcited,
    DcShunt,
    DcSeries,
    BldcTrapezoidal,
    PmsmSurfaceMounted,
    PmsmInterior,
    InductionSquirrelCage,
    InductionWoundRotor,
    SynchronousSalient,
    SynchronousCylindrical,
    StepperPermanentMagnet,
    StepperVariableReluctance,
    StepperHybrid,
    SrmAnalyticMap,
    SrmTabulatedMap
};

[[nodiscard]] inline const char* variant_name(Variant value) noexcept {
    switch (value) {
        case Variant::DcPermanentMagnet: return "pmdc";
        case Variant::DcSeparatelyExcited: return "separately_excited";
        case Variant::DcShunt: return "shunt";
        case Variant::DcSeries: return "series";
        case Variant::BldcTrapezoidal: return "trapezoidal";
        case Variant::PmsmSurfaceMounted: return "spm";
        case Variant::PmsmInterior: return "ipm";
        case Variant::InductionSquirrelCage: return "squirrel_cage";
        case Variant::InductionWoundRotor: return "wound_rotor";
        case Variant::SynchronousSalient: return "salient";
        case Variant::SynchronousCylindrical: return "cylindrical";
        case Variant::StepperPermanentMagnet: return "permanent_magnet";
        case Variant::StepperVariableReluctance: return "variable_reluctance";
        case Variant::StepperHybrid: return "hybrid";
        case Variant::SrmAnalyticMap: return "analytic_map";
        case Variant::SrmTabulatedMap: return "tabulated_map";
    }
    return "unknown";
}

struct ControllerConfig {
    MotorFamily family = MotorFamily::Dc;
    Variant variant = Variant::DcPermanentMagnet;
    ControlMode mode = ControlMode::Speed;
    int pole_pairs = 1;
    std::uint8_t phase_count = 3;
    int rotor_teeth = 50;

    // Speed loop output is normalized torque/current demand in [-1,1].
    motion::PiConfig speed{0.05, 0.5, 0.01, -1.0, 1.0};
    double position_gain_rad_s_per_rad = 5.0;
    PositionProfileConfig position_profile;
    CurrentLoopConfig current_loop;

    double maximum_current_a = 10.0;
    double maximum_modulation = 0.95;
    double maximum_speed_rpm = 3000.0;
    double nominal_bus_voltage_v = 24.0;

    double torque_constant_nm_per_a = 0.05;
    double armature_resistance_ohm = 1.2;
    double back_emf_constant_v_per_rad_s = 0.055;
    double field_resistance_ohm = 10.0;
    double field_current_reference_a = 1.0;

    double commutation_offset_rad = 0.0;
    double vf_boost = 0.05;
    double vf_nominal_frequency_hz = 50.0;
    double slip_gain_rad_s_per_a = 1.0;
    double stepper_amplitude = 0.8;
    motion::PiConfig stepper_current{0.1, 20.0, 0.002, -1.0, 1.0};
    double srm_turn_on_rad = motors::kPi;
    double srm_turn_off_rad = 1.95 * motors::kPi;
    double srm_current_hysteresis_a = 0.2;

    bool allow_open_loop_angle = false;

    void validate() const {
        if (pole_pairs <= 0) {
            throw std::invalid_argument("pole pairs must be positive");
        }
        if (phase_count < 2 || phase_count > 8) {
            throw std::invalid_argument("invalid phase count");
        }
        if (!(maximum_current_a > 0.0) || !(maximum_modulation > 0.0) ||
            !(maximum_speed_rpm > 0.0) || !(nominal_bus_voltage_v > 0.0)) {
            throw std::invalid_argument("invalid controller limits");
        }
        if (!(torque_constant_nm_per_a > 0.0) ||
            !(armature_resistance_ohm > 0.0) ||
            !(back_emf_constant_v_per_rad_s > 0.0)) {
            throw std::invalid_argument("invalid machine constants");
        }
        if (position_gain_rad_s_per_rad < 0.0) {
            throw std::invalid_argument("invalid position gain");
        }
        speed.validate();
        position_profile.validate();
        current_loop.validate();
    }
};

struct ControllerSnapshot {
    ControlMode mode = ControlMode::Idle;
    bool enabled = false;
    bool valid = false;
    double speed_reference_rpm = 0.0;
    double torque_reference_nm = 0.0;
    double current_reference_a = 0.0;
    double position_reference_rad = 0.0;
    double d_current_reference_a = 0.0;
    double q_current_reference_a = 0.0;
    bool saturated = false;
};

// One controller for the seven families. Family-specific algorithms are
// selected by `family`, not by text similarity: DC voltage control, BLDC
// six-step, PMSM FOC/MTPA, induction V/f with slip compensation, synchronous
// V/f with field regulation, stepper microstepping and SRM commutation.
class MotorController {
public:
    explicit MotorController(ControllerConfig config)
        : config_(std::move(config)),
          speed_pi_(config_.speed),
          position_(config_.position_profile),
          current_loop_(config_.current_loop) {
        config_.validate();
        stepper_loops_.reserve(config_.phase_count);
        for (std::uint8_t k = 0; k < config_.phase_count; ++k) {
            stepper_loops_.emplace_back(config_.stepper_current);
        }
        neutral_output();
    }

    void set_mode(ControlMode mode) noexcept {
        if (mode == config_.mode) return;
        config_.mode = mode;
        speed_pi_.reset(0.0);
        current_loop_.reset();
        reset_stepper_loops();
        if (mode == ControlMode::Position) {
            position_.set_target(position_.state().position_rad);
        }
    }

    // B17 application point. Family and variant changes require rebuilding the
    // bench; this method only accepts an in-place update of the same machine.
    bool apply_config(ControllerConfig config) {
        try {
            config.validate();
        } catch (const std::invalid_argument&) {
            return false;
        }
        if (config.family != config_.family || config.variant != config_.variant ||
            config.pole_pairs != config_.pole_pairs ||
            config.phase_count != config_.phase_count ||
            config.rotor_teeth != config_.rotor_teeth) {
            return false;
        }
        const ControlMode mode = config.mode;
        config_ = std::move(config);
        config_.mode = mode;
        speed_pi_ = motion::PiController(config_.speed);
        position_.set_config(config_.position_profile);
        current_loop_ = CurrentLoop(config_.current_loop);
        stepper_loops_.clear();
        stepper_loops_.reserve(config_.phase_count);
        for (std::uint8_t k = 0; k < config_.phase_count; ++k) {
            stepper_loops_.emplace_back(config_.stepper_current);
        }
        reset_integrators();
        return true;
    }

    void set_speed_reference_rpm(double rpm) {
        if (!std::isfinite(rpm)) {
            throw std::invalid_argument("invalid speed reference");
        }
        const double limit = config_.maximum_speed_rpm;
        speed_reference_rpm_ = std::clamp(rpm, -limit, limit);
        speed_reference_clamped_ = std::abs(rpm) > limit;
    }

    void set_position_reference_rad(double position_rad) {
        position_.set_target(position_rad);
        config_.mode = ControlMode::Position;
    }

    void set_torque_reference_nm(double torque_nm) {
        if (!std::isfinite(torque_nm)) {
            throw std::invalid_argument("invalid torque reference");
        }
        torque_reference_nm_ = torque_nm;
    }

    void set_enabled(bool enabled) {
        if (enabled == enabled_) return;
        enabled_ = enabled;
        speed_pi_.reset(0.0);
        current_loop_.reset();
        reset_stepper_loops();
        if (!enabled) {
            speed_reference_rpm_ = 0.0;
            torque_reference_nm_ = 0.0;
        }
    }

    // Seeding the position when the drive is enabled avoids a position step.
    void seed_position(double position_rad) {
        position_.reset(position_rad);
    }

    [[nodiscard]] DriveOutput update(const FamilyFeedback& feedback,
                                     double dt_s) {
        if (!(dt_s > 0.0)) {
            throw std::invalid_argument("controller requires dt > 0");
        }
        last_dt_s_ = dt_s;
        if (!enabled_) {
            output_ = neutral_base();
            snapshot_.enabled = false;
            snapshot_.valid = true;
            return output_;
        }
        if (!feedback.bus_valid || !(feedback.bus_voltage_v > 0.0)) {
            output_ = neutral_base();
            output_.valid = false;
            snapshot_.valid = false;
            return output_;
        }
        bus_voltage_v_ = feedback.bus_voltage_v;

        const bool speed_required = requires_speed_for_mode();
        if (speed_required && !feedback.speed_valid) {
            output_ = neutral_base();
            output_.valid = false;
            snapshot_.valid = false;
            reset_integrators();
            return output_;
        }
        if (!std::isfinite(feedback.speed_rpm)) {
            output_ = neutral_base();
            output_.valid = false;
            snapshot_.valid = false;
            return output_;
        }

        update_speed_reference(feedback, dt_s);
        switch (config_.family) {
            case MotorFamily::Dc: return update_dc(feedback, dt_s);
            case MotorFamily::Bldc: return update_bldc(feedback, dt_s);
            case MotorFamily::Pmsm: return update_pmsm(feedback, dt_s);
            case MotorFamily::Induction:
                return update_induction(feedback, dt_s);
            case MotorFamily::Synchronous:
                return update_synchronous(feedback, dt_s);
            case MotorFamily::Stepper: return update_stepper(feedback, dt_s);
            case MotorFamily::Srm: return update_srm(feedback, dt_s);
        }
        output_ = neutral_base();
        output_.valid = false;
        return output_;
    }

    [[nodiscard]] const ControllerConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const ControllerSnapshot& snapshot() const noexcept {
        return snapshot_;
    }
    [[nodiscard]] const DriveOutput& output() const noexcept {
        return output_;
    }
    [[nodiscard]] double current_speed_reference_rpm() const noexcept {
        return current_speed_reference_rpm_;
    }
    [[nodiscard]] double speed_reference_rpm() const noexcept {
        return speed_reference_rpm_;
    }

private:
    [[nodiscard]] bool requires_speed_for_mode() const noexcept {
        if (config_.family == MotorFamily::Induction ||
            config_.family == MotorFamily::Synchronous) {
            return config_.mode == ControlMode::Position;
        }
        return true;
    }

    void reset_integrators() {
        speed_pi_.reset(0.0);
        current_loop_.reset();
        reset_stepper_loops();
    }

    void reset_stepper_loops() {
        for (auto& loop : stepper_loops_) loop.reset(0.0);
    }

    [[nodiscard]] DriveOutput neutral_base() const {
        DriveOutput output;
        output.family = config_.family;
        output.mode = config_.mode;
        output.enabled = enabled_;
        output.valid = true;
        output.voltage_mode =
            config_.family == MotorFamily::Pmsm ||
            config_.family == MotorFamily::Induction ||
            config_.family == MotorFamily::Synchronous;
        output.phase_count = config_.phase_count;
        output.phase_duty.fill(
            config_.family == MotorFamily::Srm ? 0.0 : 0.5);
        output.speed_reference_rpm = speed_reference_rpm_;
        return output;
    }

    void neutral_output() noexcept { output_ = neutral_base(); }

    void update_speed_reference(const FamilyFeedback& feedback, double dt_s) {
        if (config_.mode == ControlMode::Position) {
            if (!feedback.mechanical_angle_valid &&
                config_.family != MotorFamily::Induction &&
                config_.family != MotorFamily::Synchronous) {
                position_.reset(feedback.mechanical_angle_rad);
            }
            const PositionProfileState profile = position_.update(dt_s);
            const double position_error = profile.position_rad -
                                          feedback.mechanical_angle_rad;
            double velocity = profile.velocity_rad_s +
                              config_.position_gain_rad_s_per_rad *
                                  position_error;
            const double limit = rpm_to_rad_s(config_.maximum_speed_rpm);
            velocity = std::clamp(velocity, -limit, limit);
            current_speed_reference_rad_s_ = velocity;
            snapshot_.position_reference_rad = profile.position_rad;
        } else if (config_.mode == ControlMode::Speed) {
            current_speed_reference_rad_s_ =
                rpm_to_rad_s(speed_reference_rpm_);
        } else if (config_.mode == ControlMode::Torque) {
            current_speed_reference_rad_s_ = 0.0;
        } else {
            current_speed_reference_rad_s_ = 0.0;
        }
        current_speed_reference_rpm_ =
            rad_s_to_rpm(current_speed_reference_rad_s_);
    }

    [[nodiscard]] double speed_demand(const FamilyFeedback& feedback,
                                      double dt_s) {
        if (config_.mode == ControlMode::Torque) {
            return std::clamp(torque_reference_nm_ /
                                  config_.torque_constant_nm_per_a /
                                  config_.maximum_current_a,
                              -1.0, 1.0);
        }
        const double error =
            current_speed_reference_rad_s_ - rpm_to_rad_s(feedback.speed_rpm);
        const motion::PiOutput pi = speed_pi_.update(error, dt_s);
        snapshot_.saturated = pi.saturated;
        return pi.value;
    }

    [[nodiscard]] double current_from_demand(double demand) const noexcept {
        return std::clamp(demand, -1.0, 1.0) * config_.maximum_current_a;
    }

    [[nodiscard]] double electrical_angle(const FamilyFeedback& feedback,
                                          double& stator_angle) {
        if (feedback.electrical_angle_valid) {
            return feedback.electrical_angle_rad + config_.commutation_offset_rad;
        }
        if (feedback.mechanical_angle_valid) {
            return static_cast<double>(config_.pole_pairs) *
                       feedback.mechanical_angle_rad +
                   config_.commutation_offset_rad;
        }
        if (config_.allow_open_loop_angle && feedback.speed_valid) {
            stator_angle +=
                static_cast<double>(config_.pole_pairs) *
                rpm_to_rad_s(feedback.speed_rpm) * last_dt_s_;
            return stator_angle;
        }
        return NAN;
    }

    DriveOutput update_dc(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        output.mode = config_.mode;
        const double demand = speed_demand(feedback, dt_s);
        double duty = 0.0;
        if (config_.mode == ControlMode::Torque) {
            const double current = current_from_demand(demand);
            duty = (current * config_.armature_resistance_ohm +
                    config_.back_emf_constant_v_per_rad_s *
                        rpm_to_rad_s(feedback.speed_rpm)) /
                   bus_voltage_v_;
        } else {
            duty = demand;
        }
        output.duty = std::clamp(duty, -1.0, 1.0);
        output.saturated = snapshot_.saturated || std::abs(duty) > 1.0;
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.current_reference_a = current_from_demand(demand);
        output.speed_reference_rpm = current_speed_reference_rpm_;
        if (config_.variant == Variant::DcSeparatelyExcited) {
            output.field_voltage_v =
                config_.field_current_reference_a *
                config_.field_resistance_ohm;
        } else if (config_.variant == Variant::DcShunt) {
            output.field_voltage_v = output.duty * bus_voltage_v_;
        }
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_bldc(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        double stator_angle = 0.0;
        double angle = electrical_angle(feedback, stator_angle);
        if (!std::isfinite(angle)) {
            output.valid = false;
            output_ = output;
            snapshot_.valid = false;
            return output;
        }
        const double demand = speed_demand(feedback, dt_s);
        const std::array<double, 3> duties = six_step_duties(
            angle, std::clamp(std::abs(demand), 0.0, 1.0));
        const double sign = demand < 0.0 ? -1.0 : 1.0;
        for (std::uint8_t k = 0; k < 3; ++k) {
            // Reversing the applied voltage reverses torque without changing
            // the measured commutation angle.
            output.phase_duty[k] =
                sign < 0.0 ? 1.0 - duties[k] : duties[k];
        }
        output.phase_count = 3;
        output.electrical_angle_rad = angle;
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.current_reference_a = current_from_demand(demand);
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    [[nodiscard]] double mtpa_d_current(double q_current) const noexcept {
        if (config_.variant != Variant::PmsmInterior) return 0.0;
        const double ld = config_.current_loop.d_inductance_h;
        const double lq = config_.current_loop.q_inductance_h;
        const double flux = config_.current_loop.flux_linkage_wb;
        const double saliency = lq - ld;
        if (!(saliency > 0.0)) return 0.0;
        const double term = flux / (2.0 * saliency);
        return term - std::sqrt(term * term + q_current * q_current);
    }

    DriveOutput update_pmsm(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        double stator_angle = 0.0;
        double angle = electrical_angle(feedback, stator_angle);
        if (!std::isfinite(angle)) {
            output.valid = false;
            output_ = output;
            snapshot_.valid = false;
            return output;
        }
        const double demand = speed_demand(feedback, dt_s);
        const double q_reference = current_from_demand(demand);
        const double d_reference = mtpa_d_current(q_reference);
        double d_current = feedback.d_current_a;
        double q_current = feedback.q_current_a;
        if (!feedback.dq_valid) {
            d_current = (feedback.phase_count >= 3)
                            ? motors::abc_to_dq(
                                  feedback.phase_current_a[0],
                                  feedback.phase_current_a[1],
                                  feedback.phase_current_a[2], angle)
                                  .d
                            : 0.0;
            q_current = (feedback.phase_count >= 3)
                            ? motors::abc_to_dq(
                                  feedback.phase_current_a[0],
                                  feedback.phase_current_a[1],
                                  feedback.phase_current_a[2], angle)
                                  .q
                            : 0.0;
        }
        const CurrentLoopOutput voltages = current_loop_.update(
            d_reference, q_reference, d_current, q_current,
            static_cast<double>(config_.pole_pairs) *
                rpm_to_rad_s(feedback.speed_rpm),
            dt_s);
        const double alpha = voltages.d_voltage_v * std::cos(angle) -
                             voltages.q_voltage_v * std::sin(angle);
        const double beta = voltages.d_voltage_v * std::sin(angle) +
                            voltages.q_voltage_v * std::cos(angle);
        const SvmResult svm = voltage_to_svm(
            alpha, beta, bus_voltage_v_, config_.maximum_modulation);
        output.voltage_mode = true;
        output.modulation_index = svm.modulation_index;
        output.electrical_angle_rad = svm.angle_rad;
        output.saturated = voltages.saturated || svm.limited;
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.current_reference_a = q_reference;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.d_current_reference_a = d_reference;
        snapshot_.q_current_reference_a = q_reference;
        snapshot_.current_reference_a = q_reference;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_induction(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        const double demand = speed_demand(feedback, dt_s);
        const double omega_ref = current_speed_reference_rad_s_;
        double slip = 0.0;
        if (config_.mode != ControlMode::Idle) {
            slip = config_.slip_gain_rad_s_per_a *
                   current_from_demand(demand);
        }
        const double electrical_ref =
            static_cast<double>(config_.pole_pairs) * omega_ref + slip;
        const double maximum_frequency =
            motors::kTwoPi * config_.vf_nominal_frequency_hz *
            static_cast<double>(config_.pole_pairs);
        double frequency = -electrical_ref;
        if (std::abs(frequency) > maximum_frequency) {
            frequency = std::copysign(maximum_frequency, frequency);
            output.saturated = true;
        }
        const double ratio =
            std::abs(frequency) /
            (motors::kTwoPi * config_.vf_nominal_frequency_hz *
             static_cast<double>(config_.pole_pairs));
        double modulation = config_.vf_boost +
                            (1.0 - config_.vf_boost) *
                                std::min(1.0, ratio);
        modulation = std::min(modulation, config_.maximum_modulation);
        stator_angle_ += frequency * dt_s;
        stator_angle_ = motors::wrap_angle(stator_angle_);
        output.voltage_mode = true;
        output.modulation_index = modulation;
        output.electrical_angle_rad = stator_angle_;
        output.stator_frequency_rad_s = frequency;
        output.synchronous_speed_rad_s = frequency;
        if (config_.variant == Variant::InductionWoundRotor) {
            output.rotor_d_voltage_v = 0.0;
            output.rotor_q_voltage_v = 0.0;
        }
        output.current_reference_a = current_from_demand(demand);
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_synchronous(const FamilyFeedback& feedback,
                                   double dt_s) {
        DriveOutput output = neutral_base();
        const double demand = speed_demand(feedback, dt_s);
        const double omega_ref = current_speed_reference_rad_s_;
        const double correction =
            10.0 * (omega_ref - rpm_to_rad_s(feedback.speed_rpm));
        double frequency = -(static_cast<double>(config_.pole_pairs) *
                                 omega_ref + correction);
        const double maximum_frequency =
            motors::kTwoPi * config_.vf_nominal_frequency_hz *
            static_cast<double>(config_.pole_pairs);
        if (std::abs(frequency) > maximum_frequency) {
            frequency = std::copysign(maximum_frequency, frequency);
            output.saturated = true;
        }
        const double ratio =
            std::abs(frequency) /
            (motors::kTwoPi * config_.vf_nominal_frequency_hz *
             static_cast<double>(config_.pole_pairs));
        double modulation = config_.vf_boost +
                            (1.0 - config_.vf_boost) *
                                std::min(1.0, ratio) * 0.9;
        modulation = std::min(modulation, config_.maximum_modulation);
        stator_angle_ += frequency * dt_s;
        stator_angle_ = motors::wrap_angle(stator_angle_);

        const double field_error =
            config_.field_current_reference_a - feedback.field_current_a;
        field_integrator_ += 0.5 * field_error * dt_s;
        field_integrator_ = std::clamp(
            field_integrator_, 0.0,
            config_.field_resistance_ohm *
                std::max(1.0, config_.field_current_reference_a));
        double field_voltage = config_.field_resistance_ohm *
                                   config_.field_current_reference_a +
                               0.5 * field_error + field_integrator_;
        field_voltage = std::clamp(field_voltage, 0.0,
                                   bus_voltage_v_);

        output.voltage_mode = true;
        output.modulation_index = modulation;
        output.electrical_angle_rad = stator_angle_;
        output.stator_frequency_rad_s = frequency;
        output.field_voltage_v = field_voltage;
        output.current_reference_a = current_from_demand(demand);
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_stepper(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        const double demand = speed_demand(feedback, dt_s);
        if (config_.mode == ControlMode::Position) {
            const PositionProfileState profile = position_.state();
            step_angle_ = motors::wrap_angle(
                static_cast<double>(config_.rotor_teeth) *
                profile.position_rad);
        } else {
            const double speed_rad_s =
                (config_.mode == ControlMode::Speed)
                    ? current_speed_reference_rad_s_
                    : rpm_to_rad_s(feedback.speed_rpm);
            step_angle_ +=
                static_cast<double>(config_.rotor_teeth) * speed_rad_s *
                dt_s;
            step_angle_ = motors::wrap_angle(step_angle_);
        }
        const double lead = 0.35 * demand;
        const bool unipolar =
            config_.variant == Variant::StepperVariableReluctance;
        const double command_angle = step_angle_ + lead;
        const double current_amplitude =
            std::abs(demand) * config_.maximum_current_a;
        double maximum_current = 0.0;
        if (config_.phase_count == 2) {
            // The B7 two-phase model places its phases 2*pi/N apart (180
            // electrical degrees), so a quadrature microstep vector produces
            // no net torque. Its two stable positions per electrical cycle are
            // driven by a full-step sequence, one phase at a time. Three or
            // more phases use the sinusoidal microstep vector below.
            const long step = static_cast<long>(
                std::floor(command_angle / motors::kPi + 0.5));
            const std::uint8_t phase =
                static_cast<std::uint8_t>(std::abs(step) % 2);
            const bool positive = ((std::abs(step) / 2) % 2) == 0;
            for (std::uint8_t k = 0; k < config_.phase_count; ++k) {
                double reference = 0.0;
                if (k == phase) {
                    reference = current_amplitude;
                    if (!unipolar && !positive) reference = -reference;
                }
                const double measured =
                    k < feedback.phase_current_a.size()
                        ? feedback.phase_current_a[k]
                        : 0.0;
                maximum_current =
                    std::max(maximum_current, std::abs(measured));
                const motion::PiOutput loop =
                    stepper_loops_[k].update(reference - measured, dt_s);
                if (loop.saturated) output.saturated = true;
                output.phase_duty[k] =
                    unipolar ? std::clamp(0.5 + 0.5 * loop.value, 0.0, 1.0)
                             : std::clamp(0.5 + 0.5 * loop.value, 0.0, 1.0);
            }
        } else {
            const double phase_span = motors::kTwoPi;
            for (std::uint8_t k = 0; k < config_.phase_count; ++k) {
                const double offset =
                    phase_span * static_cast<double>(k) /
                    static_cast<double>(config_.phase_count);
                const double cosine = std::cos(command_angle - offset);
                // Variable-reluctance torque is proportional to i^2 dL/dtheta.
                // Exciting the region of rising inductance is what produces
                // positive torque; |cos| would also excite the falling region
                // and cancel it.
                const double reference =
                    unipolar
                        ? current_amplitude *
                              std::max(0.0, -std::sin(command_angle - offset))
                        : current_amplitude * cosine;
                const double measured =
                    k < feedback.phase_current_a.size()
                        ? feedback.phase_current_a[k]
                        : 0.0;
                maximum_current =
                    std::max(maximum_current, std::abs(measured));
                const motion::PiOutput loop =
                    stepper_loops_[k].update(reference - measured, dt_s);
                if (loop.saturated) output.saturated = true;
                output.phase_duty[k] =
                    unipolar ? std::clamp(0.5 + 0.5 * loop.value, 0.0, 1.0)
                             : std::clamp(0.5 + 0.5 * loop.value, 0.0, 1.0);
            }
        }
        output.phase_count = config_.phase_count;
        output.electrical_angle_rad = command_angle;
        output.saturated =
            output.saturated || maximum_current > config_.maximum_current_a;
        output.current_reference_a = current_from_demand(demand);
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_srm(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        const double demand = speed_demand(feedback, dt_s);
        const double current_reference =
            std::abs(current_from_demand(demand));
        double angle = feedback.mechanical_angle_rad;
        if (!feedback.mechanical_angle_valid) {
            if (!config_.allow_open_loop_angle) {
                output.valid = false;
                output_ = output;
                snapshot_.valid = false;
                return output;
            }
            srm_angle_ += rpm_to_rad_s(feedback.speed_rpm) * dt_s;
            angle = srm_angle_;
        }
        const bool reverse = demand < 0.0;
        for (std::uint8_t phase = 0; phase < config_.phase_count; ++phase) {
            const std::uint8_t effective_phase =
                reverse ? static_cast<std::uint8_t>(
                              config_.phase_count - 1 - phase)
                        : phase;
            const bool active = srm_phase_active(
                angle, effective_phase, config_.phase_count,
                config_.rotor_teeth, config_.srm_turn_on_rad,
                config_.srm_turn_off_rad);
            if (!active) {
                output.phase_duty[phase] = 0.0;
                continue;
            }
            const double measured =
                phase < feedback.phase_current_a.size()
                    ? std::abs(feedback.phase_current_a[phase])
                    : 0.0;
            // Current chopping with hysteresis. The duty is either full on or
            // off; averaged bridge models integrate it over the switching
            // period.
            output.phase_duty[phase] =
                measured < current_reference + config_.srm_current_hysteresis_a
                    ? 1.0
                    : 0.0;
        }
        output.phase_count = config_.phase_count;
        output.current_reference_a = current_reference;
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    ControllerConfig config_;
    motion::PiController speed_pi_;
    std::vector<motion::PiController> stepper_loops_;
    PositionProfile position_;
    CurrentLoop current_loop_;
    DriveOutput output_{};
    ControllerSnapshot snapshot_{};
    bool enabled_ = false;
    bool speed_reference_clamped_ = false;
    double speed_reference_rpm_ = 0.0;
    double torque_reference_nm_ = 0.0;
    double current_speed_reference_rad_s_ = 0.0;
    double current_speed_reference_rpm_ = 0.0;
    double bus_voltage_v_ = 24.0;
    double stator_angle_ = 0.0;
    double field_integrator_ = 0.0;
    double step_angle_ = 0.0;
    double srm_angle_ = 0.0;
    double last_dt_s_ = 0.001;
};

}  // namespace controlcore::control
