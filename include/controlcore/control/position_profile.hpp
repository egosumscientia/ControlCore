#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace controlcore::control {

struct PositionProfileConfig {
    double maximum_speed_rad_s = 10.0;
    double acceleration_rad_s2 = 50.0;
    double deceleration_rad_s2 = 50.0;
    double tolerance_rad = 0.001;
    // 0 keeps the historical trapezoidal profile. A positive value enables
    // the jerk-limited S-curve, which bounds |jerk| by this value and uses
    // min(acceleration, deceleration) as its symmetric acceleration bound.
    double jerk_rad_s3 = 0.0;

    void validate() const {
        if (!(maximum_speed_rad_s > 0.0) || !(acceleration_rad_s2 > 0.0) ||
            !(deceleration_rad_s2 > 0.0) || !(tolerance_rad > 0.0) ||
            !(jerk_rad_s3 >= 0.0) || !std::isfinite(jerk_rad_s3)) {
            throw std::invalid_argument("invalid position profile");
        }
    }
};

struct PositionProfileState {
    double position_rad = 0.0;
    double velocity_rad_s = 0.0;
    double acceleration_rad_s2 = 0.0;
    double jerk_rad_s3 = 0.0;
    double reference_rad = 0.0;
    double error_rad = 0.0;
    bool at_target = true;
    bool saturated = false;
};

// Position profile generator. With jerk_rad_s3=0 it is the historical
// trapezoidal profile (bounded acceleration, no jerk limit). With a positive
// jerk it generates a seven-segment S-curve: jerk up, constant acceleration,
// jerk down, cruise, and the mirror for deceleration. The S-curve is planned
// analytically from rest; a target change while moving first executes a
// jerk-limited stop and then plans the new move from rest. Position, velocity
// and acceleration are continuous across every plan transition.
class PositionProfile {
public:
    explicit PositionProfile(PositionProfileConfig config,
                             double initial_position_rad = 0.0)
        : config_(config) {
        config_.validate();
        state_.position_rad = initial_position_rad;
        state_.reference_rad = initial_position_rad;
    }

    void set_target(double target_rad) {
        if (!std::isfinite(target_rad)) {
            throw std::invalid_argument("invalid position target");
        }
        target_rad_ = target_rad;
        state_.at_target = false;
        if (config_.jerk_rad_s3 <= 0.0) return;
        if (s_plan_active_ && !stopping_ && target_rad_ == active_target_) {
            return;
        }
        if (stopping_) {
            pending_target_rad_ = target_rad_;
            return;
        }
        replan_requested_ = true;
    }

    void set_config(PositionProfileConfig config) {
        config.validate();
        config_ = config;
        if (config_.jerk_rad_s3 > 0.0 && !at_rest()) {
            // The active plan was built with the previous limits. Stop with
            // the new limits and replan; a caller that changes limits while
            // moving accepts a jerk-limited deceleration from the present
            // state.
            pending_target_rad_ = target_rad_;
            stopping_ = true;
            build_stop_plan();
        } else if (config_.jerk_rad_s3 <= 0.0) {
            s_plan_active_ = false;
            stopping_ = false;
            replan_requested_ = false;
        }
    }

    PositionProfileState update(double dt_s) {
        if (!std::isfinite(dt_s) || !(dt_s > 0.0)) {
            throw std::invalid_argument("position profile requires finite dt > 0");
        }
        if (config_.jerk_rad_s3 > 0.0) {
            update_scurve(dt_s);
            return state_;
        }
        return update_trapezoid(dt_s);
    }

    void reset(double position_rad, double velocity_rad_s = 0.0,
               double acceleration_rad_s2 = 0.0) {
        if (!std::isfinite(position_rad) || !std::isfinite(velocity_rad_s) ||
            !std::isfinite(acceleration_rad_s2)) {
            throw std::invalid_argument("invalid position profile state");
        }
        state_ = PositionProfileState{};
        state_.position_rad = position_rad;
        state_.velocity_rad_s = velocity_rad_s;
        state_.acceleration_rad_s2 = acceleration_rad_s2;
        state_.reference_rad = position_rad;
        target_rad_ = position_rad;
        s_plan_active_ = false;
        stopping_ = false;
        replan_requested_ = false;
        plan_count_ = 0;
        plan_index_ = 0;
        segment_remaining_s_ = 0.0;
    }

    void force_at_target(double position_rad) {
        target_rad_ = position_rad;
        reset(position_rad);
    }

    [[nodiscard]] double target_rad() const noexcept { return target_rad_; }
    [[nodiscard]] const PositionProfileConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const PositionProfileState& state() const noexcept {
        return state_;
    }

private:
    struct Segment {
        double jerk_rad_s3 = 0.0;
        double duration_s = 0.0;
    };

    static constexpr double kRestEpsilon = 1.0e-12;

    [[nodiscard]] bool at_rest() const noexcept {
        return std::abs(state_.velocity_rad_s) <= kRestEpsilon &&
               std::abs(state_.acceleration_rad_s2) <= kRestEpsilon;
    }

    [[nodiscard]] PositionProfileState update_trapezoid(double dt_s) {
        const double error = target_rad_ - state_.position_rad;
        const double direction = error >= 0.0 ? 1.0 : -1.0;
        const double distance = std::abs(error);
        if (distance <= config_.tolerance_rad) {
            state_.position_rad = target_rad_;
            state_.velocity_rad_s = 0.0;
            state_.acceleration_rad_s2 = 0.0;
            state_.jerk_rad_s3 = 0.0;
            state_.reference_rad = target_rad_;
            state_.error_rad = 0.0;
            state_.at_target = true;
            return state_;
        }
        const double previous_velocity = state_.velocity_rad_s;
        const double stopping_distance =
            state_.velocity_rad_s * state_.velocity_rad_s /
            (2.0 * config_.deceleration_rad_s2);
        const bool braking = stopping_distance >= distance;
        const double rate = braking ? config_.deceleration_rad_s2
                                    : config_.acceleration_rad_s2;
        // Velocity in the direction of the remaining error. If the profile is
        // moving the wrong way, decelerate through zero before reversing.
        const double signed_velocity = state_.velocity_rad_s * direction;
        double next_signed = signed_velocity + rate * dt_s;
        next_signed = std::min(next_signed, config_.maximum_speed_rad_s);
        const double max_step = distance / dt_s;
        if (next_signed > max_step) {
            next_signed = max_step;
            state_.saturated = true;
        } else {
            state_.saturated = false;
        }
        const double next_velocity = direction * std::max(0.0, next_signed);
        state_.velocity_rad_s = next_velocity;
        state_.position_rad += next_velocity * dt_s;
        if ((target_rad_ - state_.position_rad) * direction < 0.0) {
            state_.position_rad = target_rad_;
            state_.velocity_rad_s = 0.0;
        }
        state_.acceleration_rad_s2 =
            (state_.velocity_rad_s - previous_velocity) / dt_s;
        state_.jerk_rad_s3 = 0.0;
        state_.reference_rad = state_.position_rad;
        state_.error_rad = target_rad_ - state_.position_rad;
        state_.at_target = std::abs(state_.error_rad) <= config_.tolerance_rad;
        return state_;
    }

    void update_scurve(double dt_s) {
        if (replan_requested_) {
            replan_requested_ = false;
            if (at_rest()) {
                build_move_plan(target_rad_);
            } else {
                pending_target_rad_ = target_rad_;
                build_stop_plan();
            }
        }
        if (s_plan_active_) execute_plan(dt_s);
        state_.jerk_rad_s3 =
            s_plan_active_ ? plan_[plan_index_].jerk_rad_s3 : 0.0;
        if (!s_plan_active_) {
            if (stopping_) {
                stopping_ = false;
                state_.velocity_rad_s = 0.0;
                state_.acceleration_rad_s2 = 0.0;
                state_.jerk_rad_s3 = 0.0;
                if (std::abs(pending_target_rad_ - state_.position_rad) >
                    config_.tolerance_rad) {
                    build_move_plan(pending_target_rad_);
                } else {
                    finish_at(pending_target_rad_);
                }
            } else if (std::abs(active_target_ - state_.position_rad) <=
                           config_.tolerance_rad &&
                       at_rest()) {
                finish_at(active_target_);
            }
        }
        state_.reference_rad = state_.position_rad;
        state_.error_rad = target_rad_ - state_.position_rad;
        state_.at_target =
            !s_plan_active_ && !stopping_ && at_rest() &&
            std::abs(state_.error_rad) <= config_.tolerance_rad;
        state_.saturated = false;
    }

    void finish_at(double position_rad) {
        state_.position_rad = position_rad;
        state_.velocity_rad_s = 0.0;
        state_.acceleration_rad_s2 = 0.0;
        state_.jerk_rad_s3 = 0.0;
        state_.reference_rad = position_rad;
        state_.error_rad = target_rad_ - position_rad;
        state_.at_target = true;
    }

    void add_segment(double jerk_rad_s3, double duration_s) {
        if (duration_s <= kRestEpsilon) return;
        if (plan_count_ >= plan_.size()) {
            throw std::logic_error("position profile plan overflow");
        }
        plan_[plan_count_++] = Segment{jerk_rad_s3, duration_s};
    }

    // Distance and time to raise the speed from rest to peak using a
    // trapezoidal (or triangular) acceleration profile.
    [[nodiscard]] double acceleration_distance(double peak) const {
        const double a = acceleration_bound();
        const double j = config_.jerk_rad_s3;
        if (peak <= a * a / j) return peak * std::sqrt(peak / j);
        return peak * peak / (2.0 * a) + peak * a / (2.0 * j);
    }

    [[nodiscard]] double acceleration_bound() const noexcept {
        return std::min(config_.acceleration_rad_s2,
                        config_.deceleration_rad_s2);
    }

    void add_acceleration_phase(double peak, double direction) {
        const double a = acceleration_bound();
        const double j = config_.jerk_rad_s3;
        if (peak <= a * a / j) {
            const double tj = std::sqrt(peak / j);
            add_segment(direction * j, tj);
            add_segment(-direction * j, tj);
        } else {
            const double tj = a / j;
            const double ta = peak / a - tj;
            add_segment(direction * j, tj);
            add_segment(0.0, ta);
            add_segment(-direction * j, tj);
        }
    }

    void add_deceleration_phase(double peak, double direction) {
        const double a = acceleration_bound();
        const double j = config_.jerk_rad_s3;
        if (peak <= a * a / j) {
            const double tj = std::sqrt(peak / j);
            add_segment(-direction * j, tj);
            add_segment(direction * j, tj);
        } else {
            const double tj = a / j;
            const double ta = peak / a - tj;
            add_segment(-direction * j, tj);
            add_segment(0.0, ta);
            add_segment(direction * j, tj);
        }
    }

    void build_move_plan(double target_rad) {
        plan_count_ = 0;
        plan_index_ = 0;
        segment_remaining_s_ = 0.0;
        stopping_ = false;
        active_target_ = target_rad;
        const double distance = target_rad - state_.position_rad;
        if (std::abs(distance) <= config_.tolerance_rad) {
            finish_at(target_rad);
            return;
        }
        const double direction = distance > 0.0 ? 1.0 : -1.0;
        const double span = std::abs(distance);
        const double maximum_speed = config_.maximum_speed_rad_s;
        const double a = acceleration_bound();
        const double j = config_.jerk_rad_s3;
        double peak = maximum_speed;
        double cruise_distance = 0.0;
        const double full_acceleration_distance =
            acceleration_distance(maximum_speed);
        if (2.0 * full_acceleration_distance >= span) {
            const double triangular_limit = a * a / j;
            const double candidate =
                std::pow(0.5 * span * std::sqrt(j), 2.0 / 3.0);
            if (candidate <= triangular_limit) {
                peak = candidate;
            } else {
                const double ratio = a / j;
                peak = 0.5 * a *
                       (-ratio + std::sqrt(ratio * ratio + 4.0 * span / a));
            }
            peak = std::min(peak, maximum_speed);
        } else {
            cruise_distance =
                span - 2.0 * full_acceleration_distance;
        }
        add_acceleration_phase(peak, direction);
        if (cruise_distance > kRestEpsilon && peak > 0.0) {
            add_segment(0.0, cruise_distance / peak);
        }
        add_deceleration_phase(peak, direction);
        s_plan_active_ = plan_count_ > 0;
        if (s_plan_active_) segment_remaining_s_ = plan_[0].duration_s;
        else finish_at(target_rad);
    }

    // Bring the present velocity and acceleration to zero without a position
    // target. The first segment removes acceleration, the following ones
    // remove velocity with a jerk-limited triangular or trapezoidal profile.
    void build_stop_plan() {
        plan_count_ = 0;
        plan_index_ = 0;
        segment_remaining_s_ = 0.0;
        s_plan_active_ = false;
        stopping_ = true;
        const double j = config_.jerk_rad_s3;
        const double a_bound = acceleration_bound();
        double velocity = state_.velocity_rad_s;
        double acceleration = state_.acceleration_rad_s2;
        if (std::abs(acceleration) > kRestEpsilon) {
            const double sign = acceleration > 0.0 ? 1.0 : -1.0;
            add_segment(-sign * j, std::abs(acceleration) / j);
            velocity += sign * acceleration * acceleration / (2.0 * j);
            acceleration = 0.0;
        }
        if (std::abs(velocity) > kRestEpsilon) {
            const double sign = velocity > 0.0 ? 1.0 : -1.0;
            const double speed = std::abs(velocity);
            if (speed <= a_bound * a_bound / j) {
                const double tj = std::sqrt(speed / j);
                add_segment(-sign * j, tj);
                add_segment(sign * j, tj);
            } else {
                const double tj = a_bound / j;
                const double hold = speed / a_bound - tj;
                add_segment(-sign * j, tj);
                add_segment(0.0, hold);
                add_segment(sign * j, tj);
            }
        }
        s_plan_active_ = plan_count_ > 0;
        if (s_plan_active_) segment_remaining_s_ = plan_[0].duration_s;
    }

    void execute_plan(double dt_s) {
        double remaining = dt_s;
        while (remaining > 0.0 && s_plan_active_) {
            const double step = std::min(remaining, segment_remaining_s_);
            integrate(plan_[plan_index_].jerk_rad_s3, step);
            remaining -= step;
            segment_remaining_s_ -= step;
            if (segment_remaining_s_ <= 1.0e-15) {
                ++plan_index_;
                if (plan_index_ >= plan_count_) {
                    s_plan_active_ = false;
                    segment_remaining_s_ = 0.0;
                } else {
                    segment_remaining_s_ = plan_[plan_index_].duration_s;
                }
            }
        }
    }

    // Exact integration of constant jerk over a step.
    void integrate(double jerk, double dt_s) {
        const double t = dt_s;
        const double t2 = t * t;
        state_.position_rad += state_.velocity_rad_s * t +
                               0.5 * state_.acceleration_rad_s2 * t2 +
                               jerk * t2 * t / 6.0;
        state_.velocity_rad_s += state_.acceleration_rad_s2 * t +
                                 0.5 * jerk * t2;
        state_.acceleration_rad_s2 += jerk * t;
    }

    PositionProfileConfig config_;
    PositionProfileState state_{};
    double target_rad_ = 0.0;
    double active_target_ = 0.0;
    double pending_target_rad_ = 0.0;
    std::array<Segment, 8> plan_{};
    std::size_t plan_count_ = 0;
    std::size_t plan_index_ = 0;
    double segment_remaining_s_ = 0.0;
    bool s_plan_active_ = false;
    bool stopping_ = false;
    bool replan_requested_ = false;
};

}  // namespace controlcore::control
