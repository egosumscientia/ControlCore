#pragma once

#include "controlcore/motors/common/transforms.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>

namespace controlcore::control {

// Amplitude-invariant Clarke transform, consistent with motors::abc_to_dq.
inline void abc_to_alpha_beta(double a, double b, double c,
                                            double& alpha, double& beta) {
    alpha = (2.0 / 3.0) * (a - 0.5 * b - 0.5 * c);
    beta = (b - c) / std::sqrt(3.0);
}

// Reduced-order back-EMF observer for a surface-mounted PMSM represented in
// the stationary alpha/beta frame:
//   v = R i + L di/dt + e,   e = omega psi [-sin(theta), cos(theta)].
// The pair (i, e) is observed with a Luenberger correction (CT-ASTROM-MURRAY,
// state estimation) and the rotor angle/speed follow from a normalized PLL on
// the estimated EMF vector. The EMF magnitude is proportional to |omega|, so
// standstill is unobservable: position_valid stays false instead of inventing
// an angle. Saliency (Ld != Lq) is treated as a disturbance by using the
// average inductance and is declared as a model error.
struct BackEmfObserverConfig {
    double resistance_ohm = 0.5;
    double inductance_h = 0.002;
    double flux_linkage_wb = 0.05;
    double bandwidth_rad_s = 150.0;
    double damping_ratio = 1.0;
    double pll_bandwidth_rad_s = 80.0;
    double minimum_emf_v = 0.05;
    double maximum_speed_rad_s = 400.0;
    double confidence_time_s = 0.002;

    void validate() const {
        if (!(resistance_ohm >= 0.0) || !(inductance_h > 0.0) ||
            !(flux_linkage_wb > 0.0) || !(bandwidth_rad_s > 0.0) ||
            !(damping_ratio > 0.0) || !(pll_bandwidth_rad_s > 0.0) ||
            !(minimum_emf_v > 0.0) || !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument("invalid back-EMF observer");
        }
        if (!(2.0 * damping_ratio * bandwidth_rad_s >
              resistance_ohm / inductance_h)) {
            throw std::invalid_argument(
                "observer bandwidth must exceed R/(2*zeta*L)");
        }
    }
};

struct ObserverEstimate {
    double position_rad = 0.0;   // electrical rotor angle
    double speed_rad_s = 0.0;    // electrical angular speed
    double emf_alpha_v = 0.0;
    double emf_beta_v = 0.0;
    double confidence = 0.0;     // 0..1, from the EMF magnitude
    bool observable = false;
    bool position_valid = false;
    bool speed_valid = false;
};

class BackEmfObserver {
public:
    explicit BackEmfObserver(BackEmfObserverConfig config)
        : config_(config) {
        config_.validate();
        const double bandwidth = config_.bandwidth_rad_s;
        current_gain_ = 2.0 * config_.damping_ratio * bandwidth -
                        config_.resistance_ohm / config_.inductance_h;
        emf_gain_ = config_.inductance_h * bandwidth * bandwidth;
        pll_kp_ = 2.0 * config_.damping_ratio *
                  config_.pll_bandwidth_rad_s;
        pll_ki_ = config_.pll_bandwidth_rad_s *
                  config_.pll_bandwidth_rad_s;
    }

    void reset() noexcept {
        current_alpha_ = 0.0;
        current_beta_ = 0.0;
        emf_alpha_ = 0.0;
        emf_beta_ = 0.0;
        theta_ = 0.0;
        speed_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = ObserverEstimate{};
    }

    ObserverEstimate update(double alpha_voltage_v, double beta_voltage_v,
                            double alpha_current_a, double beta_current_a,
                            double dt_s, bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid || !std::isfinite(alpha_voltage_v) ||
            !std::isfinite(beta_voltage_v) ||
            !std::isfinite(alpha_current_a) ||
            !std::isfinite(beta_current_a)) {
            // Without measurements the state is frozen and the estimate is
            // declared unusable; no synthetic angle is produced.
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        if (!initialized_) {
            // Seed the current estimate from the first valid sample instead
            // of integrating a fictitious current step and manufacturing a
            // spurious EMF at standstill.
            current_alpha_ = alpha_current_a;
            current_beta_ = beta_current_a;
            initialized_ = true;
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const double resistance = config_.resistance_ohm;
        const double inductance = config_.inductance_h;
        // Backward-Euler solution of the coupled current/EMF observer. The
        // explicit form has a fast oscillatory mode whose discrete magnitude
        // exceeds one at high speed; the implicit form is stable for any
        // period when the continuous observer is stable.
        using Complex = std::complex<double>;
        const Complex imaginary(0.0, 1.0);
        const Complex one(1.0, 0.0);
        const Complex current_state(current_alpha_, current_beta_);
        const Complex emf_state(emf_alpha_, emf_beta_);
        const Complex measured(alpha_current_a, beta_current_a);
        const Complex voltage(alpha_voltage_v, beta_voltage_v);
        const double damping = resistance / inductance + current_gain_;
        const double coupling = 1.0 / inductance;
        const double correction = emf_gain_;
        const Complex right_current =
            current_state + dt_s * (current_gain_ * measured +
                                    voltage / inductance);
        const Complex right_emf = emf_state - dt_s * correction * measured;
        const Complex denominator =
            (one + dt_s * damping) * (one - imaginary * dt_s * speed_) +
            dt_s * dt_s * correction / inductance;
        const Complex next_current =
            (right_current * (one - imaginary * dt_s * speed_) -
             dt_s * coupling * right_emf) /
            denominator;
        const Complex next_emf =
            ((one + dt_s * damping) * right_emf +
             dt_s * correction * right_current) /
            denominator;
        current_alpha_ = next_current.real();
        current_beta_ = next_current.imag();
        emf_alpha_ = next_emf.real();
        emf_beta_ = next_emf.imag();

        const double magnitude = std::hypot(emf_alpha_, emf_beta_);
        double normalized_error = 0.0;
        if (magnitude > 1.0e-12) {
            normalized_error =
                (-emf_alpha_ * std::cos(theta_) -
                 emf_beta_ * std::sin(theta_)) /
                magnitude;
            normalized_error = std::clamp(normalized_error, -1.0, 1.0);
        }
        speed_ += pll_ki_ * normalized_error * dt_s;
        speed_ = std::clamp(speed_, -config_.maximum_speed_rad_s,
                            config_.maximum_speed_rad_s);
        theta_ = motors::wrap_angle(
            theta_ + (speed_ + pll_kp_ * normalized_error) * dt_s);

        const bool observable =
            magnitude >= config_.minimum_emf_v &&
            std::abs(speed_) <= config_.maximum_speed_rad_s;
        if (!observable) {
            // Below the EMF floor the speed is not observable; do not let the
            // PLL coast on a transient estimate.
            speed_ = 0.0;
        }
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        const bool valid = observable &&
                           confident_time_s_ >= config_.confidence_time_s;
        // For negative speed the PLL locks to the EMF vector, which points
        // opposite to the magnet flux. The rotor angle is the PLL angle minus
        // pi; validity is false near standstill, so the correction is applied
        // only where the direction is observable.
        const double rotor_angle =
            speed_ < 0.0 ? motors::wrap_angle(theta_ - motors::kPi) : theta_;
        estimate_.position_rad = rotor_angle;
        estimate_.speed_rad_s = speed_;
        estimate_.emf_alpha_v = emf_alpha_;
        estimate_.emf_beta_v = emf_beta_;
        estimate_.confidence = std::clamp(
            magnitude / (2.0 * config_.minimum_emf_v), 0.0, 1.0);
        estimate_.observable = observable;
        estimate_.position_valid = valid;
        estimate_.speed_valid = valid;
        return estimate_;
    }

    [[nodiscard]] const BackEmfObserverConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const ObserverEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    BackEmfObserverConfig config_;
    double current_gain_ = 0.0;
    double emf_gain_ = 0.0;
    double pll_kp_ = 0.0;
    double pll_ki_ = 0.0;
    double current_alpha_ = 0.0;
    double current_beta_ = 0.0;
    double emf_alpha_ = 0.0;
    double emf_beta_ = 0.0;
    double theta_ = 0.0;
    double speed_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    ObserverEstimate estimate_{};
};

// DC machine back-EMF observer: v = R i + L di/dt + K_e omega. Only speed is
// observable from the electrical terminals; an absolute position requires an
// index or encoder and is not fabricated here.
struct DcBackEmfObserverConfig {
    double resistance_ohm = 1.2;
    double inductance_h = 0.004;
    double back_emf_constant_v_per_rad_s = 0.055;
    double bandwidth_rad_s = 150.0;
    double damping_ratio = 1.0;
    double minimum_emf_v = 0.02;
    double maximum_speed_rad_s = 400.0;
    double confidence_time_s = 0.002;

    void validate() const {
        if (!(resistance_ohm >= 0.0) || !(inductance_h > 0.0) ||
            !(back_emf_constant_v_per_rad_s > 0.0) ||
            !(bandwidth_rad_s > 0.0) || !(damping_ratio > 0.0) ||
            !(minimum_emf_v > 0.0) || !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument("invalid DC back-EMF observer");
        }
        if (!(2.0 * damping_ratio * bandwidth_rad_s >
              resistance_ohm / inductance_h)) {
            throw std::invalid_argument(
                "observer bandwidth must exceed R/(2*zeta*L)");
        }
    }
};

struct DcObserverEstimate {
    double speed_rad_s = 0.0;
    double back_emf_v = 0.0;
    double confidence = 0.0;
    bool speed_valid = false;
};

class DcBackEmfObserver {
public:
    explicit DcBackEmfObserver(DcBackEmfObserverConfig config)
        : config_(config) {
        config_.validate();
        const double bandwidth = config_.bandwidth_rad_s;
        current_gain_ = 2.0 * config_.damping_ratio * bandwidth -
                        config_.resistance_ohm / config_.inductance_h;
        emf_gain_ = config_.inductance_h * bandwidth * bandwidth;
    }

    void reset() noexcept {
        current_ = 0.0;
        emf_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = DcObserverEstimate{};
    }

    DcObserverEstimate update(double voltage_v, double current_a,
                              double dt_s, bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid || !std::isfinite(voltage_v) ||
            !std::isfinite(current_a)) {
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        if (!initialized_) {
            current_ = current_a;
            initialized_ = true;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const double error = current_a - current_;
        current_ += dt_s *
            ((voltage_v - config_.resistance_ohm * current_ - emf_) /
                 config_.inductance_h +
             current_gain_ * error);
        emf_ -= dt_s * emf_gain_ * error;
        const double speed = emf_ / config_.back_emf_constant_v_per_rad_s;
        const bool observable =
            std::abs(emf_) >= config_.minimum_emf_v &&
            std::abs(speed) <= config_.maximum_speed_rad_s;
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        estimate_.speed_rad_s = speed;
        estimate_.back_emf_v = emf_;
        estimate_.confidence = std::clamp(
            std::abs(emf_) / (2.0 * config_.minimum_emf_v), 0.0, 1.0);
        estimate_.speed_valid =
            observable && confident_time_s_ >= config_.confidence_time_s;
        return estimate_;
    }

    [[nodiscard]] const DcBackEmfObserverConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const DcObserverEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    DcBackEmfObserverConfig config_;
    double current_gain_ = 0.0;
    double emf_gain_ = 0.0;
    double current_ = 0.0;
    double emf_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    DcObserverEstimate estimate_{};
};

}  // namespace controlcore::control
