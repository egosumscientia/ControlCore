#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::control {

struct PositionProfileConfig {
    double maximum_speed_rad_s = 10.0;
    double acceleration_rad_s2 = 50.0;
    double deceleration_rad_s2 = 50.0;
    double tolerance_rad = 0.001;

    void validate() const {
        if (!(maximum_speed_rad_s > 0.0) || !(acceleration_rad_s2 > 0.0) ||
            !(deceleration_rad_s2 > 0.0) || !(tolerance_rad > 0.0)) {
            throw std::invalid_argument("invalid position profile");
        }
    }
};

struct PositionProfileState {
    double position_rad = 0.0;
    double velocity_rad_s = 0.0;
    double reference_rad = 0.0;
    double error_rad = 0.0;
    bool at_target = true;
    bool saturated = false;
};

// Trapezoidal position profile. The reference is generated with bounded
// acceleration and deceleration; it stops at the target without overshoot.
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
    }

    void set_config(PositionProfileConfig config) {
        config.validate();
        config_ = config;
    }

    PositionProfileState update(double dt_s) {
        if (!(dt_s > 0.0)) {
            throw std::invalid_argument("position profile requires dt > 0");
        }
        const double error = target_rad_ - state_.position_rad;
        const double direction = error >= 0.0 ? 1.0 : -1.0;
        const double distance = std::abs(error);
        if (distance <= config_.tolerance_rad) {
            state_.position_rad = target_rad_;
            state_.velocity_rad_s = 0.0;
            state_.reference_rad = target_rad_;
            state_.error_rad = 0.0;
            state_.at_target = true;
            return state_;
        }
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
        state_.reference_rad = state_.position_rad;
        state_.error_rad = target_rad_ - state_.position_rad;
        state_.at_target = std::abs(state_.error_rad) <= config_.tolerance_rad;
        return state_;
    }

    void reset(double position_rad) {
        state_ = PositionProfileState{};
        state_.position_rad = position_rad;
        state_.reference_rad = position_rad;
        target_rad_ = position_rad;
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
    PositionProfileConfig config_;
    PositionProfileState state_{};
    double target_rad_ = 0.0;
};

}  // namespace controlcore::control
