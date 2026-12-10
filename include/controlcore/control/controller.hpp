#pragma once

#include "../motion/pi.hpp"
#include "../motors/common/transforms.hpp"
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
    // Inner current loops for DC (duty per ampere) and BLDC (amplitude per
    // ampere). Their output limits are normalized actuation, not current.
    motion::PiConfig dc_current{0.05, 10.0, 0.002, -1.0, 1.0};
    motion::PiConfig bldc_current{0.10, 20.0, 0.002, 0.0, 1.0};
    // Field-flux normalization for wound-field DC variants. PM uses flux=1.
    double field_flux_reference_current_a = 1.0;
    double field_flux_saturation_current_a = 100.0;
    double position_gain_rad_s_per_rad = 5.0;
    PositionProfileConfig position_profile;
    CurrentLoopConfig current_loop;

    double maximum_current_a = 10.0;
    // Linear SVM limit: peak phase voltage / (Vdc/2) = 2/sqrt(3).
    double maximum_modulation = kSvmLinearLimit;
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
    // Closed-loop frequency trim for scalar V/f drives. The trim removes the
    // steady-state speed error that open-loop V/f cannot correct; it acts on
    // the stator frequency, not on the acceptance tolerance.
    double vf_speed_trim_kp = 0.5;             // rad/s per rad/s
    double vf_speed_trim_ki = 1.0;             // rad/s per rad/s/s
    double vf_speed_trim_limit_rad_s = 10.0;   // rad/s
    // First-order measurement filter applied to the speed used by the
    // regulators. Steppers and SRMs have large instantaneous torque ripple;
    // feeding the unfiltered speed into the loop excites that ripple. Zero
    // disables the filter (DC/PMSM keep the raw measurement).
    double speed_filter_time_s = 0.0;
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
        if (vf_speed_trim_kp < 0.0 || vf_speed_trim_ki < 0.0 ||
            !(vf_speed_trim_limit_rad_s > 0.0) || speed_filter_time_s < 0.0) {
            throw std::invalid_argument("invalid V/f speed trim");
        }
        if (family == MotorFamily::Pmsm ||
            family == MotorFamily::Synchronous) {
            if (!std::isfinite(current_loop.flux_linkage_wb) ||
                !(current_loop.flux_linkage_wb > 0.0)) {
                throw std::invalid_argument(
                    "PMSM/synchronous flux linkage must be positive");
            }
        }
        speed.validate();
        dc_current.validate();
        bldc_current.validate();
        if (!(field_flux_reference_current_a > 0.0) ||
            !(field_flux_saturation_current_a > 0.0) ||
            !std::isfinite(field_flux_reference_current_a) ||
            !std::isfinite(field_flux_saturation_current_a)) {
            throw std::invalid_argument("invalid DC field flux parameters");
        }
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
    double torque_estimate_nm = 0.0;
    double current_reference_a = 0.0;
    double position_reference_rad = 0.0;
    double d_current_reference_a = 0.0;
    double q_current_reference_a = 0.0;
    bool saturated = false;
    // Mechanical following error reported for position-controlled steppers.
    bool following_error_valid = false;
    double following_error_rad = 0.0;
    // True after position feedback was lost and until an explicit resume
    // authorization is issued. A maintained enable does not clear it.
    bool position_resume_inhibited = false;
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
          dc_current_pi_(config_.dc_current),
          bldc_current_pi_(config_.bldc_current),
          induction_trim_(vf_trim_config(config_)),
          position_(config_.position_profile),
          current_loop_(config_.current_loop) {
        config_.validate();
        refresh_pmsm_torque_limit();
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
        dc_current_pi_.reset(0.0);
        bldc_current_pi_.reset(0.0);
        current_loop_.reset();
        induction_trim_.reset(0.0);
        speed_filter_ready_ = false;
        reset_stepper_loops();
        if (mode == ControlMode::Position) {
            position_seed_pending_ = true;
            pending_position_rad_ = position_.state().position_rad;
        } else {
            position_seed_pending_ = false;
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
        refresh_pmsm_torque_limit();
        speed_pi_ = motion::PiController(config_.speed);
        dc_current_pi_ = motion::PiController(config_.dc_current);
        bldc_current_pi_ = motion::PiController(config_.bldc_current);
        induction_trim_ = motion::PiController(vf_trim_config(config_));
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
        // A new position order can authorize motion only after the controller
        // has observed valid position feedback. It never reuses a target
        // stored before a feedback loss.
        if (last_position_feedback_valid_) {
            position_resume_inhibited_ = false;
        }
        // Seed the profile from the measured axis position on entry so a
        // position command after a speed run does not command a huge error
        // against a profile that still starts at zero.
        pending_position_rad_ = position_rad;
        if (config_.mode != ControlMode::Position ||
            position_seed_pending_) {
            position_seed_pending_ = true;
        } else {
            position_.set_target(position_rad);
        }
        config_.mode = ControlMode::Position;
    }

    // Explicit authorization required after position feedback was lost. It
    // is accepted only if the last update observed a valid mechanical angle,
    // so an authorization issued while feedback is invalid cannot survive
    // until a later recovery. It does not enable power, clear protections or
    // restart motion by itself; the next update reseeds the profile from a
    // valid measured position.
    bool authorize_position_resume() noexcept {
        if (!last_position_feedback_valid_) return false;
        position_resume_inhibited_ = false;
        return true;
    }

    [[nodiscard]] bool position_resume_inhibited() const noexcept {
        return position_resume_inhibited_;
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
        dc_current_pi_.reset(0.0);
        bldc_current_pi_.reset(0.0);
        current_loop_.reset();
        induction_trim_.reset(0.0);
        speed_filter_ready_ = false;
        reset_stepper_loops();
        if (!enabled) {
            speed_reference_rpm_ = 0.0;
            torque_reference_nm_ = 0.0;
            current_speed_reference_rad_s_ = 0.0;
            current_speed_reference_rpm_ = 0.0;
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
        const bool position_angle_valid =
            feedback.mechanical_angle_valid &&
            std::isfinite(feedback.mechanical_angle_rad);
        last_position_feedback_valid_ = position_angle_valid;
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

        const double measured_speed_rad_s = rpm_to_rad_s(feedback.speed_rpm);
        if (config_.speed_filter_time_s > 0.0) {
            if (!speed_filter_ready_) {
                filtered_speed_rad_s_ = measured_speed_rad_s;
                speed_filter_ready_ = true;
            } else {
                const double alpha =
                    dt_s / (config_.speed_filter_time_s + dt_s);
                filtered_speed_rad_s_ +=
                    alpha * (measured_speed_rad_s - filtered_speed_rad_s_);
            }
        } else {
            filtered_speed_rad_s_ = measured_speed_rad_s;
        }

        if (position_seed_pending_ && position_angle_valid &&
            !position_resume_inhibited_) {
            position_.reset(feedback.mechanical_angle_rad);
            position_.set_target(pending_position_rad_);
            position_seed_pending_ = false;
        }
        if (!update_speed_reference(feedback, dt_s)) {
            // Position mode without valid feedback, or with motion inhibited
            // after a feedback loss, must not use a synthetic position. Apply
            // neutral output, keep the profile and its target, and mark the
            // output invalid. The profile is reseeded only after an explicit
            // resume authorization with valid measured position.
            output_ = neutral_base();
            output_.valid = false;
            snapshot_.valid = false;
            snapshot_.enabled = enabled_;
            snapshot_.saturated = false;
            snapshot_.position_resume_inhibited =
                position_resume_inhibited_;
            reset_integrators();
            return output_;
        }
        snapshot_.position_resume_inhibited = position_resume_inhibited_;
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

    [[nodiscard]] static motion::PiConfig vf_trim_config(
        const ControllerConfig& config) {
        const double limit = config.vf_speed_trim_limit_rad_s;
        return motion::PiConfig{config.vf_speed_trim_kp,
                                config.vf_speed_trim_ki, 0.01, -limit, limit};
    }

    void reset_integrators() {
        speed_pi_.reset(0.0);
        dc_current_pi_.reset(0.0);
        bldc_current_pi_.reset(0.0);
        current_loop_.reset();
        induction_trim_.reset(0.0);
        speed_filter_ready_ = false;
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

    bool update_speed_reference(const FamilyFeedback& feedback, double dt_s) {
        if (config_.mode == ControlMode::Position) {
            const bool angle_valid =
                feedback.mechanical_angle_valid &&
                std::isfinite(feedback.mechanical_angle_rad);
            if (!angle_valid) {
                current_speed_reference_rad_s_ = 0.0;
                current_speed_reference_rpm_ = 0.0;
                position_resume_inhibited_ = true;
                // Preserve the commanded target and force a reseed from the
                // measured position after an explicit resume authorization.
                // Do not overwrite a target that has not yet been applied.
                if (!position_seed_pending_) {
                    pending_position_rad_ = position_.target_rad();
                }
                position_seed_pending_ = true;
                return false;
            }
            if (position_resume_inhibited_) {
                current_speed_reference_rad_s_ = 0.0;
                current_speed_reference_rpm_ = 0.0;
                return false;
            }
            const PositionProfileState profile = position_.update(dt_s);
            const double position_error = profile.position_rad -
                                          feedback.mechanical_angle_rad;
            if (!std::isfinite(profile.position_rad) ||
                !std::isfinite(position_error)) {
                current_speed_reference_rad_s_ = 0.0;
                current_speed_reference_rpm_ = 0.0;
                position_resume_inhibited_ = true;
                if (!position_seed_pending_) {
                    pending_position_rad_ = position_.target_rad();
                }
                position_seed_pending_ = true;
                return false;
            }
            double velocity = profile.velocity_rad_s +
                              config_.position_gain_rad_s_per_rad *
                                  position_error;
            const double limit = rpm_to_rad_s(config_.maximum_speed_rpm);
            velocity = std::clamp(velocity, -limit, limit);
            current_speed_reference_rad_s_ = velocity;
            snapshot_.position_reference_rad = profile.position_rad;
        } else if (config_.mode == ControlMode::Speed) {
            // Acceleration envelope: the reference advances at the configured
            // profile acceleration instead of stepping instantaneously. This
            // keeps the torque/current demand inside the B15 acceleration
            // supervision and gives a repeatable transient.
            const double target = rpm_to_rad_s(speed_reference_rpm_);
            const double maximum_delta =
                config_.position_profile.acceleration_rad_s2 * dt_s;
            const double delta = target - current_speed_reference_rad_s_;
            if (std::abs(delta) <= maximum_delta) {
                current_speed_reference_rad_s_ = target;
            } else {
                current_speed_reference_rad_s_ +=
                    std::copysign(maximum_delta, delta);
            }
        } else if (config_.mode == ControlMode::Torque) {
            current_speed_reference_rad_s_ = 0.0;
        } else {
            current_speed_reference_rad_s_ = 0.0;
        }
        current_speed_reference_rpm_ =
            rad_s_to_rpm(current_speed_reference_rad_s_);
        return true;
    }

    [[nodiscard]] double speed_demand(const FamilyFeedback& feedback,
                                      double dt_s) {
        if (config_.mode == ControlMode::Torque) {
            if (config_.family == MotorFamily::Pmsm) {
                const double maximum = maximum_pmsm_torque();
                if (!(maximum > 0.0) || !std::isfinite(maximum)) {
                    snapshot_.saturated = true;
                    return 0.0;
                }
                const double raw = torque_reference_nm_ / maximum;
                snapshot_.saturated = std::abs(raw) > 1.0;
                return std::clamp(raw, -1.0, 1.0);
            }
            // In six-step BLDC operation two phases conduct, so the
            // electromagnetic torque for a phase current i is 2*Kt*i.
            const double torque_per_ampere =
                config_.family == MotorFamily::Bldc
                    ? 2.0 * config_.torque_constant_nm_per_a
                    : config_.torque_constant_nm_per_a;
            const double raw = torque_reference_nm_ /
                               torque_per_ampere /
                               config_.maximum_current_a;
            snapshot_.saturated = std::abs(raw) > 1.0;
            return std::clamp(raw, -1.0, 1.0);
        }
        const double error =
            current_speed_reference_rad_s_ - filtered_speed_rad_s_;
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

    [[nodiscard]] double normalized_dc_flux(double current_a) const noexcept {
        const double isat = config_.field_flux_saturation_current_a;
        const double iref = config_.field_flux_reference_current_a;
        const double numerator =
            current_a / std::sqrt(1.0 + (current_a / isat) *
                                            (current_a / isat));
        const double reference =
            iref / std::sqrt(1.0 + (iref / isat) * (iref / isat));
        return numerator / reference;
    }

    [[nodiscard]] double dc_flux(const FamilyFeedback& feedback) const
        noexcept {
        if (config_.variant == Variant::DcPermanentMagnet) return 1.0;
        if (config_.variant == Variant::DcSeries) {
            return normalized_dc_flux(feedback.phase_current_a[0]);
        }
        return normalized_dc_flux(feedback.field_current_a);
    }

    DriveOutput update_dc(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        output.mode = config_.mode;
        const bool field_required =
            config_.variant == Variant::DcSeparatelyExcited ||
            config_.variant == Variant::DcShunt;
        const bool current_valid =
            feedback.phase_count >= 1 &&
            std::isfinite(feedback.phase_current_a[0]);
        const bool field_valid =
            !field_required ||
            (feedback.field_valid && std::isfinite(feedback.field_current_a));
        if (!current_valid || !field_valid) {
            output.valid = false;
            snapshot_.valid = false;
            snapshot_.enabled = enabled_;
            reset_integrators();
            output_ = output;
            return output;
        }

        const double demand = speed_demand(feedback, dt_s);
        const double current_reference = current_from_demand(demand);
        const double measured_current = feedback.phase_current_a[0];
        const double flux = dc_flux(feedback);
        const double flux_reference =
            config_.variant == Variant::DcSeries
                ? normalized_dc_flux(current_reference)
                : flux;
        const double omega = rpm_to_rad_s(feedback.speed_rpm);
        const motion::PiOutput current_pi =
            dc_current_pi_.update(current_reference - measured_current, dt_s);
        const double requested_duty =
            current_pi.value +
            config_.back_emf_constant_v_per_rad_s * flux * omega /
                bus_voltage_v_;
        const double duty = std::clamp(requested_duty, -1.0, 1.0);
        if (duty != requested_duty) {
            dc_current_pi_.apply_external_limit(duty, requested_duty, dt_s);
        }
        output.duty = duty;
        output.saturated = snapshot_.saturated || current_pi.saturated ||
                           duty != requested_duty;
        output.torque_reference_nm =
            config_.torque_constant_nm_per_a * flux_reference *
            current_reference;
        output.torque_estimate_nm =
            config_.torque_constant_nm_per_a * flux * measured_current;
        output.current_reference_a = current_reference;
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
        snapshot_.torque_estimate_nm = output.torque_estimate_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_bldc(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        double stator_angle = 0.0;
        const double angle = electrical_angle(feedback, stator_angle);
        if (!std::isfinite(angle)) {
            output.valid = false;
            output_ = output;
            snapshot_.valid = false;
            return output;
        }
        const bool current_valid =
            feedback.phase_count >= 3 &&
            std::isfinite(feedback.phase_current_a[0]) &&
            std::isfinite(feedback.phase_current_a[1]) &&
            std::isfinite(feedback.phase_current_a[2]);
        if (!current_valid) {
            output.valid = false;
            snapshot_.valid = false;
            snapshot_.enabled = enabled_;
            reset_integrators();
            output_ = output;
            return output;
        }

        const double demand = speed_demand(feedback, dt_s);
        const double current_reference = current_from_demand(demand);

        // Project the measured phase currents on the trapezoidal back-emf
        // waveforms. In six-step operation two phases conduct, so this
        // equivalent current has the same sign and magnitude as the torque-
        // producing phase current, including during sector transitions.
        double fa = 0.0;
        double fb = 0.0;
        double fc = 0.0;
        motors::bldc_waveforms(angle, fa, fb, fc);
        const double equivalent_current =
            0.5 * (fa * feedback.phase_current_a[0] +
                   fb * feedback.phase_current_a[1] +
                   fc * feedback.phase_current_a[2]);
        const motion::PiOutput current_pi = bldc_current_pi_.update(
            std::abs(current_reference) - std::abs(equivalent_current),
            dt_s);
        const double amplitude = std::clamp(current_pi.value, 0.0, 1.0);
        if (amplitude != current_pi.value) {
            bldc_current_pi_.apply_external_limit(
                amplitude, current_pi.value, dt_s);
        }

        const std::array<double, 3> duties =
            six_step_duties(angle, amplitude);
        const double sign = current_reference < 0.0 ? -1.0 : 1.0;
        for (std::uint8_t k = 0; k < 3; ++k) {
            // Reversing the applied voltage reverses torque without changing
            // the measured commutation angle.
            output.phase_duty[k] =
                sign < 0.0 ? 1.0 - duties[k] : duties[k];
        }
        output.phase_count = 3;
        output.electrical_angle_rad = angle;

        const double torque_estimate =
            2.0 * config_.torque_constant_nm_per_a * equivalent_current;
        output.torque_reference_nm =
            2.0 * config_.torque_constant_nm_per_a * current_reference;
        output.torque_estimate_nm = torque_estimate;
        output.current_reference_a = current_reference;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        output.saturated = snapshot_.saturated || current_pi.saturated ||
                           amplitude != current_pi.value ||
                           amplitude >= 1.0;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.torque_estimate_nm = output.torque_estimate_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    struct CurrentAllocation {
        double d = 0.0;
        double q = 0.0;
    };

    // MTPA locus id(iq) = (lambda - sqrt(lambda^2 + 4*saliency^2*iq^2)) /
    // (2*saliency), with saliency = Lq - Ld. The formula is valid for zero,
    // positive and negative saliency; the sign of saliency selects the
    // d-axis polarity that adds reluctance torque. For surface-mounted
    // machines the implementation keeps id=0.
    [[nodiscard]] double mtpa_d_current(double q_current) const noexcept {
        if (config_.variant != Variant::PmsmInterior) return 0.0;
        const double ld = config_.current_loop.d_inductance_h;
        const double lq = config_.current_loop.q_inductance_h;
        const double flux = config_.current_loop.flux_linkage_wb;
        const double saliency = lq - ld;
        if (saliency == 0.0) return 0.0;
        // Stable form: id = -2*s*iq^2 / (lambda + sqrt(lambda^2+4*s^2*iq^2)).
        // It avoids the cancellation of lambda/(2s) - sqrt(...) for small iq
        // or large lambda/s. hypot prevents overflow in the radicand.
        const double q_abs = std::abs(q_current);
        const double denominator =
            flux + std::hypot(flux, 2.0 * std::abs(saliency) * q_abs);
        if (!(denominator > 0.0)) return 0.0;
        return -2.0 * saliency * q_current * q_current / denominator;
    }

    // Restricted MTPA allocation. If the MTPA vector for the requested q
    // current fits inside the current circle, it is used unchanged. If it
    // does not, the allocation is the intersection of the MTPA locus with
    // id^2+iq^2=Imax^2 (not a radial projection), which is the maximum-torque
    // point on the MTPA locus inside the admissible current envelope.
    [[nodiscard]] CurrentAllocation allocate_mtpa_current(
        double q_demand) const noexcept {
        const double limit = config_.maximum_current_a;
        const double q_desired = std::clamp(q_demand, -limit, limit);
        const double d_desired = mtpa_d_current(q_desired);
        if (std::hypot(d_desired, q_desired) <=
            limit * (1.0 + 1.0e-12)) {
            return {d_desired, q_desired};
        }

        const double ld = config_.current_loop.d_inductance_h;
        const double lq = config_.current_loop.q_inductance_h;
        const double flux = config_.current_loop.flux_linkage_wb;
        const double saliency = lq - ld;
        if (saliency == 0.0) {
            return {0.0, std::copysign(limit, q_desired)};
        }
        // Stable closed-form intersection with the current circle. With
        // r=sqrt(lambda^2+4*s^2*iq^2), the MTPA locus and the circle give
        // r(r-lambda)=2*s^2*Imax^2. The boundary is
        //   id = -s*Imax^2/r,  iq = Imax*sqrt((r+lambda)/(2r)),
        // which avoids r^2-lambda^2 and lambda-r cancellation.
        const double r =
            0.5 * (flux +
                   std::hypot(flux, std::sqrt(8.0) *
                                        std::abs(saliency) * limit));
        if (!(r > 0.0)) return {0.0, std::copysign(limit, q_desired)};
        const double d_limit = -saliency * limit * limit / r;
        const double q_limit = std::min(
            limit, limit * std::sqrt((r + flux) / (2.0 * r)));
        const double sign = q_desired < 0.0 ? -1.0 : 1.0;
        return {d_limit, sign * q_limit};
    }

    [[nodiscard]] double torque_from_current(double d_current,
                                             double q_current) const noexcept {
        return 1.5 * static_cast<double>(config_.pole_pairs) *
               (config_.current_loop.flux_linkage_wb * q_current +
                (config_.current_loop.d_inductance_h -
                 config_.current_loop.q_inductance_h) *
                    d_current * q_current);
    }

    // Maximum positive torque on the MTPA locus inside the current circle.
    // The value and the boundary allocation depend only on the machine and
    // current limit; they are refreshed when the configuration changes.
    [[nodiscard]] double maximum_pmsm_torque() const noexcept {
        return pmsm_maximum_torque_;
    }

    void refresh_pmsm_torque_limit() {
        pmsm_positive_boundary_ = {0.0, 0.0};
        pmsm_maximum_torque_ = 0.0;
        if (config_.family != MotorFamily::Pmsm) return;
        pmsm_positive_boundary_ =
            allocate_mtpa_current(config_.maximum_current_a);
        pmsm_maximum_torque_ = torque_from_current(
            pmsm_positive_boundary_.d, pmsm_positive_boundary_.q);
    }

    // Minimum-current allocation for a requested torque. Reachable requests
    // are inverted on the MTPA locus by bisection; unreachable requests are
    // clamped to the maximum torque on the current circle. The returned
    // current vector is always inside id^2+iq^2=Imax^2.
    [[nodiscard]] CurrentAllocation allocate_mtpa_torque(
        double torque_request) const noexcept {
        const double maximum = maximum_pmsm_torque();
        if (!(maximum > 0.0) || !std::isfinite(torque_request)) {
            return {0.0, 0.0};
        }
        const double sign = torque_request < 0.0 ? -1.0 : 1.0;
        const double target = std::min(std::abs(torque_request), maximum);
        if (target == 0.0) return {0.0, 0.0};

        const CurrentAllocation boundary =
            sign > 0.0
                ? pmsm_positive_boundary_
                : CurrentAllocation{pmsm_positive_boundary_.d,
                                    -pmsm_positive_boundary_.q};
        if (target >= maximum * (1.0 - 1.0e-12)) {
            return boundary;
        }

        double low = 0.0;
        double high = std::abs(boundary.q);
        const double q_tolerance =
            std::max(1.0e-12, config_.maximum_current_a * 1.0e-10);
        const double torque_tolerance =
            std::max(1.0e-12, maximum * 1.0e-10);
        for (int iteration = 0; iteration < 40; ++iteration) {
            const double mid = 0.5 * (low + high);
            const double d_mid = mtpa_d_current(sign * mid);
            const double torque =
                torque_from_current(d_mid, sign * mid);
            if (std::abs(torque - target) <= torque_tolerance) {
                low = mid;
                high = mid;
                break;
            }
            if (std::abs(torque) < target) {
                low = mid;
            } else {
                high = mid;
            }
            if (high - low <= q_tolerance) break;
        }
        const double q = 0.5 * (low + high);
        return {mtpa_d_current(sign * q), sign * q};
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
        const double maximum = maximum_pmsm_torque();
        const double requested_torque =
            std::clamp(demand * maximum, -maximum, maximum);
        const CurrentAllocation allocation =
            allocate_mtpa_torque(requested_torque);
        const double d_reference = allocation.d;
        const double q_reference = allocation.q;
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
            dt_s, bus_voltage_v_, config_.maximum_modulation);
        const double alpha = voltages.d_voltage_v * std::cos(angle) -
                             voltages.q_voltage_v * std::sin(angle);
        const double beta = voltages.d_voltage_v * std::sin(angle) +
                            voltages.q_voltage_v * std::cos(angle);
        const SvmResult svm = voltage_to_svm(
            alpha, beta, bus_voltage_v_, config_.maximum_modulation);
        output.voltage_mode = true;
        output.modulation_index = svm.modulation_index;
        output.electrical_angle_rad = svm.angle_rad;
        output.saturated =
            voltages.saturated || svm.limited || snapshot_.saturated;
        const double torque_estimate =
            torque_from_current(d_reference, q_reference);
        output.torque_reference_nm = requested_torque;
        output.torque_estimate_nm = torque_estimate;
        output.current_reference_a = q_reference;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.d_current_reference_a = d_reference;
        snapshot_.q_current_reference_a = q_reference;
        snapshot_.current_reference_a = q_reference;
        snapshot_.torque_reference_nm = requested_torque;
        snapshot_.torque_estimate_nm = torque_estimate;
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
        double trim = 0.0;
        if (config_.mode != ControlMode::Idle) {
            slip = config_.slip_gain_rad_s_per_a *
                   current_from_demand(demand);
            // Scalar V/f has no inherent speed regulation: the rotor always
            // slips below the commanded synchronous speed. A frequency trim
            // driven by the measured speed removes that steady-state error
            // and makes the loop reject load disturbances. Without it the
            // demand-driven slip feed-forward is positive feedback and the
            // machine runs away.
            if (feedback.speed_valid) {
                const double speed_error =
                    omega_ref - filtered_speed_rad_s_;
                trim = induction_trim_.update(speed_error, dt_s).value;
            }
        }
        const double electrical_ref =
            static_cast<double>(config_.pole_pairs) * omega_ref + slip + trim;
        const double maximum_frequency =
            motors::kTwoPi * config_.vf_nominal_frequency_hz *
            static_cast<double>(config_.pole_pairs);
        // The induction model uses the same sign for the stator frame and the
        // rotor speed: positive stator frequency produces positive rotation.
        // Negating it (as the former open-loop implementation did) drove the
        // machine into a large negative-slip runaway instead of synchronism.
        double frequency = electrical_ref;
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
        double stator_angle = 0.0;
        const double angle = electrical_angle(feedback, stator_angle);
        if (!std::isfinite(angle)) {
            output.valid = false;
            output_ = output;
            snapshot_.valid = false;
            return output;
        }
        const double demand = speed_demand(feedback, dt_s);
        const double q_reference = current_from_demand(demand);
        const double d_reference = 0.0;  // field supplies the d-axis flux
        double d_current = feedback.d_current_a;
        double q_current = feedback.q_current_a;
        if (!feedback.dq_valid && feedback.phase_count >= 3) {
            const motors::Dq currents = motors::abc_to_dq(
                feedback.phase_current_a[0], feedback.phase_current_a[1],
                feedback.phase_current_a[2], angle);
            d_current = currents.d;
            q_current = currents.q;
        }
        const double electrical_speed =
            static_cast<double>(config_.pole_pairs) * filtered_speed_rad_s_;
        const CurrentLoopOutput voltages = current_loop_.update(
            d_reference, q_reference, d_current, q_current,
            electrical_speed, dt_s, bus_voltage_v_,
            config_.maximum_modulation);
        const double alpha = voltages.d_voltage_v * std::cos(angle) -
                             voltages.q_voltage_v * std::sin(angle);
        const double beta = voltages.d_voltage_v * std::sin(angle) +
                            voltages.q_voltage_v * std::cos(angle);
        const SvmResult svm = voltage_to_svm(
            alpha, beta, bus_voltage_v_, config_.maximum_modulation);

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
        output.modulation_index = svm.modulation_index;
        output.electrical_angle_rad = svm.angle_rad;
        output.stator_frequency_rad_s = electrical_speed;
        output.synchronous_speed_rad_s = electrical_speed;
        output.saturated = voltages.saturated || svm.limited;
        output.field_voltage_v = field_voltage;
        output.current_reference_a = current_from_demand(demand);
        output.torque_reference_nm =
            demand * config_.maximum_current_a *
            config_.torque_constant_nm_per_a;
        output.speed_reference_rpm = current_speed_reference_rpm_;
        snapshot_.d_current_reference_a = d_reference;
        snapshot_.q_current_reference_a = q_reference;
        snapshot_.current_reference_a = output.current_reference_a;
        snapshot_.torque_reference_nm = output.torque_reference_nm;
        snapshot_.speed_reference_rpm = output.speed_reference_rpm;
        snapshot_.saturated = output.saturated;
        snapshot_.following_error_valid = false;
        snapshot_.enabled = true;
        snapshot_.valid = true;
        output.valid = true;
        output_ = output;
        return output;
    }

    DriveOutput update_stepper(const FamilyFeedback& feedback, double dt_s) {
        DriveOutput output = neutral_base();
        const double demand = speed_demand(feedback, dt_s);
        const bool unipolar =
            config_.variant == Variant::StepperVariableReluctance;
        const double phase_span =
            config_.phase_count == 2 ? motors::kPi : motors::kTwoPi;
        snapshot_.following_error_valid = false;
        snapshot_.following_error_rad = 0.0;
        if (config_.mode == ControlMode::Position &&
            feedback.mechanical_angle_valid) {
            const PositionProfileState profile = position_.state();
            snapshot_.following_error_valid = true;
            snapshot_.following_error_rad =
                profile.position_rad - feedback.mechanical_angle_rad;
        }

        double rotor_angle = feedback.electrical_angle_rad;
        bool angle_valid = feedback.electrical_angle_valid;
        if (!angle_valid && config_.allow_open_loop_angle) {
            // Open-loop fallback only when explicitly authorised; it cannot
            // detect step loss because there is no position feedback.
            const double speed_rad_s =
                (config_.mode == ControlMode::Speed)
                    ? current_speed_reference_rad_s_
                    : rpm_to_rad_s(feedback.speed_rpm);
            step_angle_ +=
                static_cast<double>(config_.rotor_teeth) * speed_rad_s *
                dt_s;
            step_angle_ = motors::wrap_angle(step_angle_);
            rotor_angle = step_angle_;
            angle_valid = true;
        }
        if (!angle_valid) {
            output.valid = false;
            snapshot_.valid = false;
            output_ = output;
            return output;
        }

        // Closed-loop microstepping. The sinusoidal current vector is
        // referenced to the measured rotor angle, so an open-loop step
        // command cannot drift out of synchronism. For PM/hybrid machines a
        // constant current magnitude with a torque angle delta = asin(demand)
        // gives a well-damped, sign-symmetric torque around zero: at delta=0
        // the vector is aligned with the rotor and produces no torque, while
        // rated positive/negative demand reaches +/-90 degrees. Keeping the
        // current above the detent-torque level avoids the low-current
        // stick-slip limit cycle of a pure amplitude command.
        const double amplitude_floor =
            config_.stepper_amplitude * config_.maximum_current_a;
        double current_amplitude = 0.0;
        double command_angle = rotor_angle;
        if (!unipolar) {
            const double torque_ratio = std::clamp(demand, -1.0, 1.0);
            command_angle = rotor_angle + std::asin(torque_ratio);
            current_amplitude = amplitude_floor;
        } else {
            // Variable-reluctance torque is proportional to i^2 dL/dtheta.
            // Only the phase(s) in the rising-inductance half of their
            // electrical cycle may be excited; exciting the whole rectified
            // sine excites a rising and a falling phase simultaneously and
            // their torques cancel. Reversing the demanded torque direction
            // selects the falling-inductance half instead of changing the
            // current sign (which the reluctance torque ignores).
            current_amplitude =
                std::sqrt(std::abs(demand)) * config_.maximum_current_a;
        }
        double maximum_current = 0.0;
        for (std::uint8_t k = 0; k < config_.phase_count; ++k) {
            const double offset =
                phase_span * static_cast<double>(k) /
                static_cast<double>(config_.phase_count);
            double reference = 0.0;
            if (unipolar) {
                const double phase_angle = rotor_angle - offset;
                const bool rising = std::sin(phase_angle) < 0.0;
                const bool active = demand >= 0.0 ? rising : !rising;
                reference = active ? current_amplitude : 0.0;
            } else {
                reference = current_amplitude * std::cos(command_angle - offset);
            }
            const double measured =
                k < feedback.phase_current_a.size()
                    ? feedback.phase_current_a[k]
                    : 0.0;
            maximum_current = std::max(maximum_current, std::abs(measured));
            const motion::PiOutput loop =
                stepper_loops_[k].update(reference - measured, dt_s);
            if (loop.saturated) output.saturated = true;
            output.phase_duty[k] =
                std::clamp(0.5 + 0.5 * loop.value, 0.0, 1.0);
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
    CurrentAllocation pmsm_positive_boundary_{};
    double pmsm_maximum_torque_ = 0.0;
    motion::PiController speed_pi_;
    motion::PiController dc_current_pi_;
    motion::PiController bldc_current_pi_;
    motion::PiController induction_trim_;
    std::vector<motion::PiController> stepper_loops_;
    PositionProfile position_;
    bool position_seed_pending_ = false;
    bool position_resume_inhibited_ = false;
    bool last_position_feedback_valid_ = false;
    double pending_position_rad_ = 0.0;
    CurrentLoop current_loop_;
    DriveOutput output_{};
    ControllerSnapshot snapshot_{};
    bool enabled_ = false;
    bool speed_reference_clamped_ = false;
    double speed_reference_rpm_ = 0.0;
    double torque_reference_nm_ = 0.0;
    double current_speed_reference_rad_s_ = 0.0;
    double current_speed_reference_rpm_ = 0.0;
    double filtered_speed_rad_s_ = 0.0;
    bool speed_filter_ready_ = false;
    double bus_voltage_v_ = 24.0;
    double stator_angle_ = 0.0;
    double field_integrator_ = 0.0;
    double step_angle_ = 0.0;
    double srm_angle_ = 0.0;
    double last_dt_s_ = 0.001;
};

}  // namespace controlcore::control
