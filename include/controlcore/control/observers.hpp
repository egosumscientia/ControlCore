#pragma once

#include "controlcore/motors/common/transforms.hpp"
#include "controlcore/motors/srm/flux_map.hpp"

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
        reported_speed_ = 0.0;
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
    double reported_speed_ = 0.0;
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

// Sliding-mode back-EMF observer for the wound-field synchronous machine.
// The current observer and the switching function follow EM-WRSM-SMO eqs.
// (7)-(11); the EMF is extracted with eqs. (18)-(19), low-pass filtered, and
// the rotor angle/speed follow from the same normalized PLL used for the PMSM.
// The field current is measured: it sets the EMF amplitude and the confidence.
// Standstill remains unobservable because e is proportional to speed; the
// high-frequency field injection of CT-OBS-WRSM is not applied here.
struct WoundFieldSmoConfig {
    double stator_resistance_ohm = 0.5;
    double q_inductance_h = 0.02;
    double sliding_gain_v = 20.0;
    double filter_cutoff_rad_s = 1000.0;
    double pll_bandwidth_rad_s = 80.0;
    double damping_ratio = 1.0;
    // The sliding-mode equivalent control carries a periodic error at a
    // multiple of the electrical frequency. The PLL mean is exact, but its
    // instantaneous speed oscillates by tens of percent and the speed loop
    // consumes that ripple. A first-order filter on the reported speed keeps
    // the mean while presenting a stable value to the regulator.
    double speed_filter_time_s = 0.05;
    double minimum_emf_v = 0.05;
    double minimum_field_current_a = 0.02;
    double maximum_speed_rad_s = 400.0;
    double confidence_time_s = 0.002;

    void validate() const {
        if (!(stator_resistance_ohm >= 0.0) ||
            !(q_inductance_h > 0.0) || !(sliding_gain_v > 0.0) ||
            !(filter_cutoff_rad_s > 0.0) ||
            !(pll_bandwidth_rad_s > 0.0) ||
            !(damping_ratio > 0.0) ||
            !(speed_filter_time_s > 0.0) || !(minimum_emf_v > 0.0) ||
            !(minimum_field_current_a >= 0.0) ||
            !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument("invalid wound-field SMO observer");
        }
    }
};

class WoundFieldSmoObserver {
public:
    explicit WoundFieldSmoObserver(WoundFieldSmoConfig config)
        : config_(config) {
        config_.validate();
        pll_kp_ = 2.0 * config_.damping_ratio *
                  config_.pll_bandwidth_rad_s;
        pll_ki_ = config_.pll_bandwidth_rad_s *
                  config_.pll_bandwidth_rad_s;
    }

    void reset() noexcept {
        current_alpha_ = 0.0;
        current_beta_ = 0.0;
        filter_alpha_ = 0.0;
        filter_beta_ = 0.0;
        theta_ = 0.0;
        speed_ = 0.0;
        reported_speed_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = ObserverEstimate{};
    }

    ObserverEstimate update(double alpha_voltage_v, double beta_voltage_v,
                            double alpha_current_a, double beta_current_a,
                            double field_current_a, double dt_s,
                            bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid || !std::isfinite(alpha_voltage_v) ||
            !std::isfinite(beta_voltage_v) ||
            !std::isfinite(alpha_current_a) ||
            !std::isfinite(beta_current_a) ||
            !std::isfinite(field_current_a)) {
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        if (!initialized_) {
            current_alpha_ = alpha_current_a;
            current_beta_ = beta_current_a;
            initialized_ = true;
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const double resistance = config_.stator_resistance_ohm;
        const double inductance = config_.q_inductance_h;
        const double error_alpha = current_alpha_ - alpha_current_a;
        const double error_beta = current_beta_ - beta_current_a;
        const double switching_alpha =
            config_.sliding_gain_v * std::tanh(error_alpha);
        const double switching_beta =
            config_.sliding_gain_v * std::tanh(error_beta);
        const double lambda = resistance / inductance;
        const double decay = std::exp(-lambda * dt_s);
        const double drive_alpha =
            (alpha_voltage_v - switching_alpha) / resistance;
        const double drive_beta =
            (beta_voltage_v - switching_beta) / resistance;
        current_alpha_ =
            decay * current_alpha_ + (1.0 - decay) * drive_alpha;
        current_beta_ =
            decay * current_beta_ + (1.0 - decay) * drive_beta;
        // First-order extraction filter; the PLL receives the filtered EMF.
        const double filter_alpha = dt_s * config_.filter_cutoff_rad_s /
                                    (1.0 + dt_s * config_.filter_cutoff_rad_s);
        filter_alpha_ += filter_alpha * (switching_alpha - filter_alpha_);
        filter_beta_ += filter_alpha * (switching_beta - filter_beta_);

        const double magnitude = std::hypot(filter_alpha_, filter_beta_);
        double normalized_error = 0.0;
        if (magnitude > 1.0e-12) {
            normalized_error =
                (-filter_alpha_ * std::cos(theta_) -
                 filter_beta_ * std::sin(theta_)) /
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
            std::abs(field_current_a) >= config_.minimum_field_current_a &&
            std::abs(speed_) <= config_.maximum_speed_rad_s;
        if (!observable) {
            speed_ = 0.0;
            reported_speed_ = 0.0;
        } else {
            const double speed_alpha =
                dt_s / (config_.speed_filter_time_s + dt_s);
            reported_speed_ += speed_alpha * (speed_ - reported_speed_);
        }
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        const bool valid =
            observable && confident_time_s_ >= config_.confidence_time_s;
        // The extraction filter and the one-sample PLL advance add a
        // speed-proportional phase lag; compensate it explicitly.
        const double compensated_theta = motors::wrap_angle(
            theta_ + speed_ * dt_s +
            std::atan2(speed_, config_.filter_cutoff_rad_s));
        const double rotor_angle = compensated_theta;
        estimate_.position_rad = rotor_angle;
        estimate_.speed_rad_s = reported_speed_;
        estimate_.emf_alpha_v = filter_alpha_;
        estimate_.emf_beta_v = filter_beta_;
        estimate_.confidence =
            observable ? std::clamp(
                             magnitude / (2.0 * config_.minimum_emf_v), 0.0,
                             1.0)
                       : 0.0;
        estimate_.observable = observable;
        estimate_.position_valid = valid;
        estimate_.speed_valid = valid;
        return estimate_;
    }

    [[nodiscard]] const WoundFieldSmoConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const ObserverEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    WoundFieldSmoConfig config_;
    double pll_kp_ = 0.0;
    double pll_ki_ = 0.0;
    double current_alpha_ = 0.0;
    double current_beta_ = 0.0;
    double filter_alpha_ = 0.0;
    double filter_beta_ = 0.0;
    double theta_ = 0.0;
    double speed_ = 0.0;
    double reported_speed_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    ObserverEstimate estimate_{};
};

// Field-injection estimator for the wound-field synchronous machine at
// standstill and low speed. The stator is driven with a zero or slowly varying
// voltage while the field current carries a small AC component. The stator
// flux produced by the field is M_f [cos(theta), sin(theta)] i_f (CT-OBS-WRSM
// eq. (8)); the resulting stator current perturbation is aligned with the
// rotor d-axis. Correlating the high-pass stator current with the high-pass
// field current extracts that direction. The impedance phase shifts the
// magnitude but not the spatial direction, so no phase compensation is needed
// for the angle. The method is only valid while a field-injection signature is
// present; it is disabled above the injection speed range.
struct WoundFieldInjectionConfig {
    double stator_inductance_h = 0.02;
    double field_inductance_h = 0.04;
    double field_resistance_ohm = 2.0;
    double field_mutual_inductance_h = 0.018;
    int pole_pairs = 2;
    double current_filter_time_s = 0.02;
    double demodulator_time_s = 0.005;
    double angle_filter_time_s = 0.01;
    double speed_filter_time_s = 0.01;
    double minimum_signature_a2 = 1.0e-6;
    double maximum_speed_rad_s = 40.0;
    double confidence_time_s = 0.02;

    void validate() const {
        if (!(stator_inductance_h > 0.0) || !(field_inductance_h > 0.0) ||
            !(field_resistance_ohm > 0.0) ||
            !(field_mutual_inductance_h > 0.0) || pole_pairs <= 0 ||
            !(current_filter_time_s > 0.0) ||
            !(demodulator_time_s > 0.0) ||
            !(angle_filter_time_s > 0.0) ||
            !(speed_filter_time_s > 0.0) ||
            !(minimum_signature_a2 > 0.0) ||
            !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument(
                "invalid wound-field injection observer");
        }
    }
};

struct WoundFieldInjectionEstimate {
    double position_rad = 0.0;
    double speed_rad_s = 0.0;
    double signature_a2 = 0.0;
    double confidence = 0.0;
    bool observable = false;
    bool position_valid = false;
};

class WoundFieldInjectionObserver {
public:
    explicit WoundFieldInjectionObserver(WoundFieldInjectionConfig config)
        : config_(config) {
        config_.validate();
    }

    void reset() noexcept {
        current_alpha_ = 0.0;
        current_beta_ = 0.0;
        field_low_pass_ = 0.0;
        demod_alpha_ = 0.0;
        demod_beta_ = 0.0;
        previous_demod_alpha_ = 0.0;
        previous_demod_beta_ = 0.0;
        angle_ = 0.0;
        speed_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = WoundFieldInjectionEstimate{};
    }

    WoundFieldInjectionEstimate update(double alpha_current_a,
                                       double beta_current_a,
                                       double field_current_a,
                                       double field_voltage_v, double dt_s,
                                       bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid || !std::isfinite(alpha_current_a) ||
            !std::isfinite(beta_current_a) ||
            !std::isfinite(field_current_a) ||
            !std::isfinite(field_voltage_v)) {
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        if (!initialized_) {
            current_alpha_ = alpha_current_a;
            current_beta_ = beta_current_a;
            field_low_pass_ = field_current_a;
            initialized_ = true;
            estimate_.observable = false;
            estimate_.position_valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const double current_alpha =
            dt_s / (config_.current_filter_time_s + dt_s);
        current_alpha_ += current_alpha * (alpha_current_a - current_alpha_);
        current_beta_ += current_alpha * (beta_current_a - current_beta_);
        field_low_pass_ += current_alpha * (field_current_a - field_low_pass_);
        const double current_ripple_alpha = alpha_current_a - current_alpha_;
        const double current_ripple_beta = beta_current_a - current_beta_;
        const double field_ripple = field_current_a - field_low_pass_;
        const double demod_alpha =
            dt_s / (config_.demodulator_time_s + dt_s);
        demod_alpha_ +=
            demod_alpha * (current_ripple_alpha * field_ripple - demod_alpha_);
        demod_beta_ +=
            demod_alpha * (current_ripple_beta * field_ripple - demod_beta_);
        const double signature = std::hypot(demod_alpha_, demod_beta_);
        // The induced current is opposite to the field flux: i_s is
        // proportional to -M_f/L_s [cos, sin] i_f.
        const double raw_angle =
            std::atan2(-demod_beta_, -demod_alpha_);
        const double angle_alpha =
            dt_s / (config_.angle_filter_time_s + dt_s);
        const double speed_alpha =
            dt_s / (config_.speed_filter_time_s + dt_s);
        if (signature >= config_.minimum_signature_a2) {
            const double delta =
                std::remainder(raw_angle - angle_, motors::kTwoPi);
            angle_ = motors::wrap_angle(angle_ + angle_alpha * delta);
            // Normalized cross product of consecutive demodulated vectors:
            // the amplitude modulation of the injection cancels, leaving the
            // sine of the angle increment.
            const double previous_norm =
                std::hypot(previous_demod_alpha_, previous_demod_beta_);
            if (previous_norm > 0.0) {
                const double cross = previous_demod_alpha_ * demod_beta_ -
                                     previous_demod_beta_ * demod_alpha_;
                const double sine =
                    cross / (previous_norm * signature);
                const double raw_speed =
                    std::asin(std::clamp(sine, -1.0, 1.0)) / dt_s;
                speed_ += speed_alpha * (raw_speed - speed_);
                speed_ = std::clamp(speed_, -config_.maximum_speed_rad_s,
                                    config_.maximum_speed_rad_s);
            }
        }
        previous_demod_alpha_ = demod_alpha_;
        previous_demod_beta_ = demod_beta_;
        const bool observable =
            signature >= config_.minimum_signature_a2 &&
            std::abs(speed_) <= config_.maximum_speed_rad_s;
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        const bool valid =
            observable && confident_time_s_ >= config_.confidence_time_s;
        // The demodulator and the angle filter delay the estimate by a fixed
        // time at constant speed. Adding the speed-proportional lead removes
        // that lag, which otherwise dominates the angle error above a few
        // rad/s (measured 0.87 rad at 30 rad/s with tau = 25 ms).
        estimate_.position_rad = motors::wrap_angle(
            angle_ + speed_ * (config_.angle_filter_time_s +
                               config_.demodulator_time_s));
        estimate_.speed_rad_s = speed_;
        estimate_.signature_a2 = signature;
        estimate_.observable = observable;
        estimate_.position_valid = valid;
        estimate_.confidence =
            observable
                ? std::clamp(signature / (4.0 * config_.minimum_signature_a2),
                             0.0, 1.0)
                : 0.0;
        return estimate_;
    }

    [[nodiscard]] const WoundFieldInjectionConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const WoundFieldInjectionEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    WoundFieldInjectionConfig config_;
    double current_alpha_ = 0.0;
    double current_beta_ = 0.0;
    double field_low_pass_ = 0.0;
    double demod_alpha_ = 0.0;
    double demod_beta_ = 0.0;
    double previous_demod_alpha_ = 0.0;
    double previous_demod_beta_ = 0.0;
    double angle_ = 0.0;
    double speed_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    WoundFieldInjectionEstimate estimate_{};
};

// Flux-linkage position observer for the switched reluctance machine. The
// phase flux is obtained by integrating v - R i while the phase is excited and
// is reset when the phase is off (unipolar operation). The measured current
// and flux are matched against the existing FluxMap over one rotor-tooth
// pitch to produce an angle measurement, which is fused with a two-state EKF
// [theta, omega]. With no excited phase the measurement is unavailable and the
// estimate is declared invalid; the class does not inject diagnostic pulses.
struct SrmFluxObserverConfig {
    int phase_count = 3;
    int rotor_teeth = 6;
    double phase_resistance_ohm = 0.5;
    double minimum_current_a = 0.05;
    double flux_leak_rad_s = 2.0;
    double measurement_sigma_rad = 0.02;
    double process_speed_variance = 1.0;
    double maximum_speed_rad_s = 200.0;
    double confidence_time_s = 0.005;
    // Chopping leaves intervals with no excited phase. The last estimate is
    // held over these gaps (its position and speed coast) instead of
    // declaring the position unobservable at every current zero.
    double zero_current_timeout_s = 0.02;
    int angle_grid_points = 72;

    void validate() const {
        if (phase_count <= 0 || phase_count > 8 || rotor_teeth <= 0 ||
            !(phase_resistance_ohm >= 0.0) ||
            !(minimum_current_a > 0.0) || !(flux_leak_rad_s > 0.0) ||
            !(measurement_sigma_rad > 0.0) ||
            !(process_speed_variance > 0.0) ||
            !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0) ||
            !(zero_current_timeout_s > 0.0) || angle_grid_points < 8) {
            throw std::invalid_argument("invalid SRM flux observer");
        }
    }
};

struct SrmFluxEstimate {
    double position_rad = 0.0;
    double speed_rad_s = 0.0;
    double flux_residual_wb = 0.0;
    double confidence = 0.0;
    int used_phases = 0;
    bool observable = false;
    bool position_valid = false;
};

class SrmFluxObserver {
public:
    SrmFluxObserver(SrmFluxObserverConfig config,
                    std::shared_ptr<const motors::FluxMap> flux_map)
        : config_(config), flux_map_(std::move(flux_map)) {
        config_.validate();
        if (!flux_map_) {
            throw std::invalid_argument("SRM flux observer needs a flux map");
        }
    }

    void reset() noexcept {
        phase_flux_.fill(0.0);
        previous_active_.fill(false);
        position_ = 0.0;
        speed_ = 0.0;
        covariance_[0][0] = 1.0;
        covariance_[0][1] = 0.0;
        covariance_[1][0] = 0.0;
        covariance_[1][1] = 1.0;
        confident_time_s_ = 0.0;
        no_current_time_s_ = 0.0;
        last_residual_wb_ = 0.0;
        valid_ = false;
        initialized_ = false;
        estimate_ = SrmFluxEstimate{};
    }

    // Commissioning seed from a known flux state (for example while an encoder
    // is still available). It does not provide a position; it only removes the
    // unknown integration constant of the unipolar phase flux.
    void seed_phase_flux(const std::array<double, 8>& flux) noexcept {
        for (std::size_t k = 0; k < phase_flux_.size(); ++k) {
            phase_flux_[k] = flux[k];
        }
    }

    // Re-seat the filter state on a trusted external estimate (the validated
    // probing angle at a hand-over). It does not make the estimate valid: the
    // next measurements must still pass the residual and confidence checks,
    // so a wrong seed is rejected instead of propagated.
    void synchronize(double position_rad, double speed_rad_s) noexcept {
        const double pitch =
            motors::kTwoPi / static_cast<double>(config_.rotor_teeth);
        position_ = std::fmod(position_rad, pitch);
        if (position_ < 0.0) position_ += pitch;
        speed_ = std::clamp(speed_rad_s, -config_.maximum_speed_rad_s,
                            config_.maximum_speed_rad_s);
        covariance_[0][0] =
            config_.measurement_sigma_rad * config_.measurement_sigma_rad;
        covariance_[0][1] = 0.0;
        covariance_[1][0] = 0.0;
        covariance_[1][1] = config_.process_speed_variance;
        confident_time_s_ = 0.0;
        no_current_time_s_ = 0.0;
        initialized_ = true;
        valid_ = false;
        estimate_.position_rad = position_;
        estimate_.speed_rad_s = speed_;
        estimate_.position_valid = false;
        estimate_.confidence = 0.0;
    }

    SrmFluxEstimate update(const std::array<double, 8>& currents,
                           const std::array<double, 8>& voltages,
                           const std::array<bool, 8>& active, double dt_s,
                           bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid) {
            estimate_.position_valid = false;
            estimate_.observable = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        // The flux map is periodic in one rotor-tooth pitch; the absolute
        // tooth index is not observable. The EKF state is kept in [0, pitch).
        const double pitch =
            motors::kTwoPi / static_cast<double>(config_.rotor_teeth);
        position_ = std::fmod(position_ + speed_ * dt_s, pitch);
        if (position_ < 0.0) position_ += pitch;
        covariance_[0][0] += dt_s * (2.0 * covariance_[0][1] +
                                     dt_s * covariance_[1][1]);
        covariance_[0][1] += dt_s * covariance_[1][1];
        covariance_[1][0] = covariance_[0][1];
        covariance_[1][1] += config_.process_speed_variance * dt_s;

        for (int k = 0; k < config_.phase_count; ++k) {
            const double current = currents[static_cast<std::size_t>(k)];
            const bool excited = active[static_cast<std::size_t>(k)] &&
                                 std::isfinite(current);
            if (!excited) {
                if (std::abs(current) < config_.minimum_current_a) {
                    phase_flux_[static_cast<std::size_t>(k)] = 0.0;
                }
                previous_active_[static_cast<std::size_t>(k)] = false;
                continue;
            }
            if (!std::isfinite(voltages[static_cast<std::size_t>(k)])) {
                previous_active_[static_cast<std::size_t>(k)] = true;
                continue;
            }
            double& flux = phase_flux_[static_cast<std::size_t>(k)];
            flux += (voltages[static_cast<std::size_t>(k)] -
                     config_.phase_resistance_ohm * current) *
                    dt_s;
            flux -= config_.flux_leak_rad_s * flux * dt_s;
            previous_active_[static_cast<std::size_t>(k)] = true;
        }

        // Angle measurement: grid search over one rotor-tooth pitch.
        const double step = pitch / static_cast<double>(config_.angle_grid_points);
        double best_cost = 1.0e300;
        double best_angle = position_;
        int used = 0;
        for (int j = 0; j < config_.angle_grid_points; ++j) {
            const double candidate = j * step;
            double cost = 0.0;
            int count = 0;
            for (int k = 0; k < config_.phase_count; ++k) {
                const double current = currents[static_cast<std::size_t>(k)];
                if (std::abs(current) < config_.minimum_current_a) continue;
                const double offset =
                    motors::kTwoPi * static_cast<double>(k) /
                    (static_cast<double>(config_.phase_count) *
                     static_cast<double>(config_.rotor_teeth));
                const double phase_angle = candidate - offset;
                const double predicted =
                    flux_map_->flux(current, phase_angle);
                const double difference =
                    predicted - phase_flux_[static_cast<std::size_t>(k)];
                cost += difference * difference;
                ++count;
            }
            if (count > 0 && cost < best_cost) {
                best_cost = cost;
                best_angle = candidate;
                used = count;
            }
        }
        const bool observable = used > 0;
        if (observable) {
            // Wrap the measurement near the prediction and apply the EKF.
            double measurement = best_angle;
            const double difference =
                std::remainder(measurement - position_, pitch);
            measurement = position_ + difference;
            const double variance =
                config_.measurement_sigma_rad * config_.measurement_sigma_rad;
            const double innovation_variance = covariance_[0][0] + variance;
            const double gain_position = covariance_[0][0] / innovation_variance;
            const double gain_speed = covariance_[1][0] / innovation_variance;
            const double innovation = measurement - position_;
            position_ = std::fmod(position_ + gain_position * innovation,
                                  pitch);
            if (position_ < 0.0) position_ += pitch;
            speed_ = std::clamp(speed_ + gain_speed * innovation,
                                -config_.maximum_speed_rad_s,
                                config_.maximum_speed_rad_s);
            const double p00 = (1.0 - gain_position) * covariance_[0][0];
            const double p01 = (1.0 - gain_position) * covariance_[0][1];
            const double p10 = covariance_[1][0] -
                               gain_speed * covariance_[0][0];
            const double p11 = covariance_[1][1] -
                               gain_speed * covariance_[0][1];
            covariance_[0][0] = p00;
            covariance_[0][1] = p01;
            covariance_[1][0] = p10;
            covariance_[1][1] = p11;
            if (!initialized_) {
                position_ = measurement;
                initialized_ = true;
            }
        }
        const double residual = std::sqrt(best_cost);
        if (observable) {
            no_current_time_s_ = 0.0;
            confident_time_s_ += dt_s;
            last_residual_wb_ = residual;
        } else {
            no_current_time_s_ += dt_s;
            if (no_current_time_s_ <= config_.zero_current_timeout_s &&
                valid_) {
                // Coast through the current gap with the last estimate.
                estimate_.used_phases = 0;
                estimate_.observable = true;
                estimate_.position_valid = true;
                estimate_.flux_residual_wb = last_residual_wb_;
                return estimate_;
            }
            confident_time_s_ = 0.0;
        }
        estimate_.position_rad = position_;
        estimate_.speed_rad_s = speed_;
        estimate_.flux_residual_wb = residual;
        estimate_.used_phases = used;
        estimate_.observable = observable;
        estimate_.position_valid =
            observable && initialized_ &&
            confident_time_s_ >= config_.confidence_time_s &&
            residual < 0.1;
        valid_ = estimate_.position_valid;
        estimate_.confidence =
            estimate_.position_valid
                ? std::clamp(1.0 / (1.0 + residual * residual * 100.0), 0.0,
                             1.0)
                : 0.0;
        return estimate_;
    }

    [[nodiscard]] const SrmFluxObserverConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const SrmFluxEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    SrmFluxObserverConfig config_;
    std::shared_ptr<const motors::FluxMap> flux_map_;
    std::array<double, 8> phase_flux_{};
    std::array<bool, 8> previous_active_{};
    double position_ = 0.0;
    double speed_ = 0.0;
    double covariance_[2][2] = {{1.0, 0.0}, {0.0, 1.0}};
    double confident_time_s_ = 0.0;
    double no_current_time_s_ = 0.0;
    double last_residual_wb_ = 0.0;
    bool valid_ = false;
    bool initialized_ = false;
    SrmFluxEstimate estimate_{};
};

// Diagnostic pulse-injection estimator for the switched reluctance machine at
// standstill and low speed. A short voltage pulse on an idle phase gives the
// incremental inductance L = (v - R i) dt / di (EM-SRM-SENSORLESS §3.2). The
// measured inductances of two or more phases are matched against the existing
// flux map over one rotor-tooth pitch. One phase alone has a symmetric
// inductance profile and therefore an angular ambiguity; the estimate is only
// declared valid with at least two measured phases.
struct SrmInjectionConfig {
    int phase_count = 3;
    int rotor_teeth = 6;
    double target_current_a = 0.5;
    double maximum_residual_h = 5.0e-4;
    double speed_filter_time_s = 0.01;
    double maximum_speed_rad_s = 200.0;
    double confidence_time_s = 0.005;
    int angle_grid_points = 72;

    void validate() const {
        if (phase_count <= 0 || phase_count > 8 || rotor_teeth <= 0 ||
            !(target_current_a > 0.0) || !(maximum_residual_h > 0.0) ||
            !(speed_filter_time_s > 0.0) ||
            !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0) || angle_grid_points < 8) {
            throw std::invalid_argument("invalid SRM injection observer");
        }
    }
};

struct SrmInjectionEstimate {
    double position_rad = 0.0;
    double speed_rad_s = 0.0;
    double residual_h = 0.0;
    int used_phases = 0;
    bool observable = false;
    bool position_valid = false;
};

class SrmInjectionObserver {
public:
    SrmInjectionObserver(SrmInjectionConfig config,
                         std::shared_ptr<const motors::FluxMap> flux_map)
        : config_(config), flux_map_(std::move(flux_map)) {
        config_.validate();
        if (!flux_map_) {
            throw std::invalid_argument(
                "SRM injection observer needs a flux map");
        }
    }

    void reset() noexcept {
        position_ = 0.0;
        speed_ = 0.0;
        previous_position_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = SrmInjectionEstimate{};
    }

    SrmInjectionEstimate update(const std::array<double, 8>& inductances,
                                const std::array<bool, 8>& measured,
                                double dt_since_previous_s, bool valid) {
        if (!(dt_since_previous_s > 0.0) ||
            !std::isfinite(dt_since_previous_s)) {
            throw std::invalid_argument("invalid measurement interval");
        }
        if (!valid) {
            estimate_.observable = false;
            estimate_.position_valid = false;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        const double pitch =
            motors::kTwoPi / static_cast<double>(config_.rotor_teeth);
        const double step =
            pitch / static_cast<double>(config_.angle_grid_points);
        double best_cost = 1.0e300;
        double best_angle = position_;
        int used = 0;
        for (int j = 0; j < config_.angle_grid_points; ++j) {
            const double candidate = j * step;
            double cost = 0.0;
            int count = 0;
            for (int k = 0; k < config_.phase_count; ++k) {
                if (!measured[static_cast<std::size_t>(k)]) continue;
                const double offset =
                    motors::kTwoPi * static_cast<double>(k) /
                    (static_cast<double>(config_.phase_count) *
                     static_cast<double>(config_.rotor_teeth));
                const double predicted = flux_map_->dflux_dcurrent(
                    config_.target_current_a, candidate - offset);
                const double difference =
                    predicted - inductances[static_cast<std::size_t>(k)];
                cost += difference * difference;
                ++count;
            }
            if (count > 0 && cost < best_cost) {
                best_cost = cost;
                best_angle = candidate;
                used = count;
            }
        }
        const bool observable = used > 0;
        if (observable) {
            if (initialized_) {
                const double raw_speed =
                    std::remainder(best_angle - previous_position_, pitch) /
                    dt_since_previous_s;
                const double speed_alpha =
                    dt_since_previous_s /
                    (config_.speed_filter_time_s + dt_since_previous_s);
                speed_ += speed_alpha * (raw_speed - speed_);
                speed_ = std::clamp(speed_, -config_.maximum_speed_rad_s,
                                    config_.maximum_speed_rad_s);
            }
            position_ = best_angle;
            previous_position_ = best_angle;
            initialized_ = true;
        }
        const double residual = std::sqrt(best_cost);
        const bool unambiguous = used >= 2;
        const bool within_map = residual <= config_.maximum_residual_h;
        if (observable && unambiguous && within_map) {
            confident_time_s_ += dt_since_previous_s;
        } else {
            confident_time_s_ = 0.0;
        }
        estimate_.position_rad = position_;
        estimate_.speed_rad_s = speed_;
        estimate_.residual_h = residual;
        estimate_.used_phases = used;
        estimate_.observable = observable;
        estimate_.position_valid =
            observable && unambiguous && within_map &&
            confident_time_s_ >= config_.confidence_time_s;
        return estimate_;
    }

    [[nodiscard]] const SrmInjectionConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const SrmInjectionEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    SrmInjectionConfig config_;
    std::shared_ptr<const motors::FluxMap> flux_map_;
    double position_ = 0.0;
    double speed_ = 0.0;
    double previous_position_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    SrmInjectionEstimate estimate_{};
};

// Model-reference adaptive observer for the induction machine. The reference
// model integrates the stator voltage to obtain the rotor flux (EM-IM-SENSORLESS
// eqs. (71)-(72)); the adaptive model is the rotor current/flux equation driven
// by the estimated speed (eqs. (73)-(74)). The PI adaptation of eq. (53) is
// applied to the cross product of the reference and adaptive rotor-flux
// vectors, the flux-error form of the same PI law. Observability requires a
// non-zero stator frequency (CT-OBS-IM eq. (42)); at zero stator frequency the
// estimate is declared invalid instead of being extrapolated.
struct InductionMrsConfig {
    double stator_resistance_ohm = 0.5;
    double rotor_resistance_ohm = 0.4;
    double stator_inductance_h = 0.08;
    double rotor_inductance_h = 0.08;
    double magnetizing_inductance_h = 0.075;
    int pole_pairs = 2;
    double adaptation_kp = 2.0;
    double adaptation_ki = 50.0;
    // Leaky integration of the voltage model. A pure integrator retains the
    // unknown initial flux and drifts; the leak is an implementation measure
    // for the limitation identified in EM-IM-SENSORLESS §7.
    double flux_leak_rad_s = 5.0;
    double minimum_stator_frequency_rad_s = 2.0;
    double minimum_flux_wb = 0.005;
    double maximum_speed_rad_s = 400.0;
    double confidence_time_s = 0.005;

    void validate() const {
        if (!(stator_resistance_ohm >= 0.0) ||
            !(rotor_resistance_ohm > 0.0) ||
            !(stator_inductance_h > 0.0) || !(rotor_inductance_h > 0.0) ||
            !(magnetizing_inductance_h > 0.0) ||
            !(magnetizing_inductance_h <
              std::sqrt(stator_inductance_h * rotor_inductance_h)) ||
            pole_pairs <= 0 || !(adaptation_kp >= 0.0) ||
            !(adaptation_ki >= 0.0) || !(flux_leak_rad_s > 0.0) ||
            !(minimum_stator_frequency_rad_s > 0.0) ||
            !(minimum_flux_wb > 0.0) || !(maximum_speed_rad_s > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument("invalid induction MRAS observer");
        }
    }
};

struct InductionMrsEstimate {
    double flux_alpha_wb = 0.0;
    double flux_beta_wb = 0.0;
    double flux_angle_rad = 0.0;
    double electrical_speed_rad_s = 0.0;
    double speed_rad_s = 0.0;   // mechanical
    double confidence = 0.0;
    bool observable = false;
    bool flux_valid = false;
    bool speed_valid = false;
};

class InductionMrsObserver {
public:
    explicit InductionMrsObserver(InductionMrsConfig config)
        : config_(config) {
        config_.validate();
        sigma_ = 1.0 - config_.magnetizing_inductance_h *
                           config_.magnetizing_inductance_h /
                           (config_.stator_inductance_h *
                            config_.rotor_inductance_h);
    }

    void reset() noexcept {
        stator_flux_alpha_ = 0.0;
        stator_flux_beta_ = 0.0;
        rotor_flux_alpha_ = 0.0;
        rotor_flux_beta_ = 0.0;
        reference_alpha_ = 0.0;
        reference_beta_ = 0.0;
        adaptation_integral_ = 0.0;
        speed_electrical_ = 0.0;
        rotor_angle_estimate_ = 0.0;
        rotor_flux_d_ = 0.0;
        rotor_flux_q_ = 0.0;
        previous_voltage_alpha_ = 0.0;
        previous_voltage_beta_ = 0.0;
        confident_time_s_ = 0.0;
        initialized_ = false;
        estimate_ = InductionMrsEstimate{};
    }

    InductionMrsEstimate update(double alpha_voltage_v, double beta_voltage_v,
                                double alpha_current_a, double beta_current_a,
                                double stator_frequency_rad_s, double dt_s,
                                bool measurement_valid) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        if (!measurement_valid || !std::isfinite(alpha_voltage_v) ||
            !std::isfinite(beta_voltage_v) ||
            !std::isfinite(alpha_current_a) ||
            !std::isfinite(beta_current_a) ||
            !std::isfinite(stator_frequency_rad_s)) {
            estimate_.observable = false;
            estimate_.flux_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            confident_time_s_ = 0.0;
            return estimate_;
        }
        if (!initialized_) {
            previous_voltage_alpha_ =
                alpha_voltage_v - config_.stator_resistance_ohm *
                                      alpha_current_a;
            previous_voltage_beta_ =
                beta_voltage_v - config_.stator_resistance_ohm *
                                     beta_current_a;
            initialized_ = true;
            estimate_.observable = false;
            estimate_.flux_valid = false;
            estimate_.speed_valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        // Reference model: leaky-trapezoidal integration of v - R i, then
        // remove the leakage term to obtain the rotor flux.
        const double voltage_alpha =
            alpha_voltage_v - config_.stator_resistance_ohm * alpha_current_a;
        const double voltage_beta =
            beta_voltage_v - config_.stator_resistance_ohm * beta_current_a;
        stator_flux_alpha_ +=
            0.5 * (previous_voltage_alpha_ + voltage_alpha) * dt_s -
            config_.flux_leak_rad_s * stator_flux_alpha_ * dt_s;
        stator_flux_beta_ +=
            0.5 * (previous_voltage_beta_ + voltage_beta) * dt_s -
            config_.flux_leak_rad_s * stator_flux_beta_ * dt_s;
        previous_voltage_alpha_ = voltage_alpha;
        previous_voltage_beta_ = voltage_beta;
        const double leakage =
            sigma_ * config_.stator_inductance_h;
        reference_alpha_ =
            config_.rotor_inductance_h /
            config_.magnetizing_inductance_h *
            (stator_flux_alpha_ - leakage * alpha_current_a);
        reference_beta_ =
            config_.rotor_inductance_h /
            config_.magnetizing_inductance_h *
            (stator_flux_beta_ - leakage * beta_current_a);

        // Adaptive model in the estimated rotor frame: the stator current is
        // rotated by -theta_hat, the scalar rotor-flux equation is integrated
        // with its exact zero-order-hold solution, and the flux is rotated
        // back for comparison. This avoids the fast explicit rotation that is
        // numerically unstable at 1 ms and 100 rad/s.
        const double cosine = std::cos(rotor_angle_estimate_);
        const double sine = std::sin(rotor_angle_estimate_);
        const double current_d =
            cosine * alpha_current_a + sine * beta_current_a;
        const double current_q =
            -sine * alpha_current_a + cosine * beta_current_a;
        const double decay =
            std::exp(-dt_s * config_.rotor_resistance_ohm /
                     config_.rotor_inductance_h);
        rotor_flux_d_ = decay * rotor_flux_d_ +
                        (1.0 - decay) * config_.magnetizing_inductance_h *
                            current_d;
        rotor_flux_q_ = decay * rotor_flux_q_ +
                        (1.0 - decay) * config_.magnetizing_inductance_h *
                            current_q;
        rotor_flux_alpha_ =
            cosine * rotor_flux_d_ - sine * rotor_flux_q_;
        rotor_flux_beta_ =
            sine * rotor_flux_d_ + cosine * rotor_flux_q_;

        const double reference_magnitude_squared =
            reference_alpha_ * reference_alpha_ +
            reference_beta_ * reference_beta_;
        const double adaptive_magnitude =
            std::hypot(rotor_flux_alpha_, rotor_flux_beta_);
        double error = 0.0;
        if (reference_magnitude_squared > 1.0e-12 &&
            adaptive_magnitude > 1.0e-12) {
            error = (rotor_flux_alpha_ * reference_beta_ -
                     rotor_flux_beta_ * reference_alpha_) /
                    (adaptive_magnitude *
                     std::sqrt(reference_magnitude_squared));
        }
        error = std::clamp(error, -1.0, 1.0);
        adaptation_integral_ +=
            config_.adaptation_ki * error * dt_s;
        adaptation_integral_ = std::clamp(
            adaptation_integral_, -config_.maximum_speed_rad_s,
            config_.maximum_speed_rad_s);
        speed_electrical_ = std::clamp(
            config_.adaptation_kp * error + adaptation_integral_,
            -config_.maximum_speed_rad_s,
            config_.maximum_speed_rad_s);
        rotor_angle_estimate_ = motors::wrap_angle(
            rotor_angle_estimate_ + speed_electrical_ * dt_s);

        const double reference_magnitude =
            std::sqrt(reference_magnitude_squared);
        const bool observable =
            std::abs(stator_frequency_rad_s) >=
                config_.minimum_stator_frequency_rad_s &&
            reference_magnitude >= config_.minimum_flux_wb &&
            std::abs(speed_electrical_) <= config_.maximum_speed_rad_s;
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        const bool valid =
            observable && confident_time_s_ >= config_.confidence_time_s;
        estimate_.flux_alpha_wb = reference_alpha_;
        estimate_.flux_beta_wb = reference_beta_;
        estimate_.flux_angle_rad =
            motors::wrap_angle(std::atan2(reference_beta_, reference_alpha_));
        estimate_.electrical_speed_rad_s = speed_electrical_;
        estimate_.speed_rad_s =
            speed_electrical_ / static_cast<double>(config_.pole_pairs);
        estimate_.confidence = std::clamp(
            reference_magnitude / (2.0 * config_.minimum_flux_wb), 0.0, 1.0);
        estimate_.observable = observable;
        estimate_.flux_valid = valid;
        estimate_.speed_valid = valid;
        return estimate_;
    }

    [[nodiscard]] const InductionMrsConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const InductionMrsEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    InductionMrsConfig config_;
    double sigma_ = 0.0;
    double stator_flux_alpha_ = 0.0;
    double stator_flux_beta_ = 0.0;
    double rotor_flux_alpha_ = 0.0;
    double rotor_flux_beta_ = 0.0;
    double reference_alpha_ = 0.0;
    double reference_beta_ = 0.0;
    double adaptation_integral_ = 0.0;
    double speed_electrical_ = 0.0;
    double rotor_angle_estimate_ = 0.0;
    double rotor_flux_d_ = 0.0;
    double rotor_flux_q_ = 0.0;
    double previous_voltage_alpha_ = 0.0;
    double previous_voltage_beta_ = 0.0;
    double confident_time_s_ = 0.0;
    bool initialized_ = false;
    InductionMrsEstimate estimate_{};
};

}  // namespace controlcore::control
