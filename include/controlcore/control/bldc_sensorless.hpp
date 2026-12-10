#pragma once

#include "controlcore/hal/hardware.hpp"
#include "controlcore/motors/common/transforms.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::control {

// Sensorless BLDC estimator from three terminal phase voltages. The
// back-EMF vector in the stationary frame feeds a normalized PLL for the
// electrical angle and speed; the zero crossing of the floating phase (chosen
// from the commanded six-step sector) is detected independently for
// diagnostics and for the 30-degree commutation instant. Below the minimum
// speed the EMF is too small and the estimate is invalid; the caller must use
// forced commutation. The class does not start the machine by itself.
struct BldcSensorlessConfig {
    int pole_pairs = 1;
    double minimum_speed_rad_s = 10.0;      // electrical
    double maximum_speed_rad_s = 1000.0;    // electrical
    double zero_crossing_hysteresis_v = 0.05;
    double filter_time_s = 0.0002;
    double zero_crossing_timeout_s = 0.05;
    double pll_bandwidth_rad_s = 100.0;
    double damping_ratio = 1.0;
    double confidence_time_s = 0.002;

    void validate() const {
        if (pole_pairs <= 0 || !(minimum_speed_rad_s > 0.0) ||
            !(maximum_speed_rad_s > minimum_speed_rad_s) ||
            !(zero_crossing_hysteresis_v > 0.0) ||
            !(filter_time_s > 0.0) || !(zero_crossing_timeout_s > 0.0) ||
            !(pll_bandwidth_rad_s > 0.0) || !(damping_ratio > 0.0) ||
            !(confidence_time_s >= 0.0)) {
            throw std::invalid_argument("invalid BLDC sensorless observer");
        }
    }
};

struct BldcSensorlessEstimate {
    double electrical_angle_rad = 0.0;
    double electrical_speed_rad_s = 0.0;
    double mechanical_speed_rad_s = 0.0;
    double confidence = 0.0;
    int sector = 0;
    bool zero_crossing = false;
    bool valid = false;
};

class BldcSensorlessObserver {
public:
    explicit BldcSensorlessObserver(BldcSensorlessConfig config = {})
        : config_(config) {
        config_.validate();
        pll_kp_ = 2.0 * config_.damping_ratio *
                  config_.pll_bandwidth_rad_s;
        pll_ki_ = config_.pll_bandwidth_rad_s *
                  config_.pll_bandwidth_rad_s;
    }

    void reset() noexcept {
        filtered_bemf_ = 0.0;
        previous_bemf_ = 0.0;
        time_since_crossing_s_ = 0.0;
        theta_ = 0.0;
        speed_ = 0.0;
        confident_time_s_ = 0.0;
        has_previous_ = false;
        has_crossing_ = false;
        initialized_ = false;
        estimate_ = BldcSensorlessEstimate{};
    }

    BldcSensorlessEstimate update(const hal::PhaseVoltageSample& sample,
                                  double dt_s, int commanded_sector) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid observer period");
        }
        estimate_.zero_crossing = false;
        if (!sample.valid || !std::isfinite(sample.voltage[0]) ||
            !std::isfinite(sample.voltage[1]) ||
            !std::isfinite(sample.voltage[2])) {
            estimate_.valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const int sector = ((commanded_sector % 6) + 6) % 6;
        const double neutral =
            (sample.voltage[0] + sample.voltage[1] + sample.voltage[2]) / 3.0;
        const double bemf_a = sample.voltage[0] - neutral;
        const double bemf_b = sample.voltage[1] - neutral;
        const double bemf_c = sample.voltage[2] - neutral;
        // Amplitude-invariant Clarke: e_alpha/e_beta.
        const double alpha = (2.0 / 3.0) *
                             (bemf_a - 0.5 * bemf_b - 0.5 * bemf_c);
        const double beta = (bemf_b - bemf_c) / std::sqrt(3.0);
        const double magnitude = std::hypot(alpha, beta);
        if (!initialized_) {
            previous_angle_ = std::atan2(-alpha, beta);
            initialized_ = true;
            estimate_.valid = false;
            estimate_.confidence = 0.0;
            return estimate_;
        }
        const double raw_angle = std::atan2(-alpha, beta);
        const double raw_speed =
            std::remainder(raw_angle - previous_angle_,
                           motors::kTwoPi) /
            dt_s;
        previous_angle_ = raw_angle;
        const double speed_alpha =
            dt_s / (0.002 + dt_s);
        speed_ += speed_alpha * (raw_speed - speed_);
        speed_ = std::clamp(speed_, -config_.maximum_speed_rad_s,
                            config_.maximum_speed_rad_s);
        theta_ = motors::wrap_angle(raw_angle - motors::kPi);

        // Independent zero-crossing detection on the floating phase.
        const int floating = floating_phase(sector);
        const double floating_bemf =
            floating == 0 ? bemf_a : (floating == 1 ? bemf_b : bemf_c);
        const double alpha_filter =
            dt_s / (config_.filter_time_s + dt_s);
        filtered_bemf_ += alpha_filter * (floating_bemf - filtered_bemf_);
        time_since_crossing_s_ += dt_s;
        if (has_previous_) {
            const double hysteresis = config_.zero_crossing_hysteresis_v;
            const bool crossed =
                (previous_bemf_ < -hysteresis &&
                 filtered_bemf_ >= hysteresis) ||
                (previous_bemf_ > hysteresis &&
                 filtered_bemf_ <= -hysteresis);
            if (crossed) {
                estimate_.zero_crossing = true;
                time_since_crossing_s_ = 0.0;
                has_crossing_ = true;
            }
            previous_bemf_ = filtered_bemf_;
        } else {
            previous_bemf_ = filtered_bemf_;
            has_previous_ = true;
        }

        const bool observable =
            magnitude >= 2.0 * config_.zero_crossing_hysteresis_v &&
            std::abs(speed_) >= config_.minimum_speed_rad_s &&
            std::abs(speed_) <= config_.maximum_speed_rad_s;
        if (observable) {
            confident_time_s_ += dt_s;
        } else {
            confident_time_s_ = 0.0;
        }
        const bool valid =
            observable && confident_time_s_ >= config_.confidence_time_s;
        const double electrical_angle = theta_;
        estimate_.electrical_angle_rad = electrical_angle;
        estimate_.electrical_speed_rad_s = speed_;
        estimate_.mechanical_speed_rad_s =
            speed_ / static_cast<double>(config_.pole_pairs);
        estimate_.sector =
            static_cast<int>(electrical_angle / (motors::kPi / 3.0)) % 6;
        estimate_.confidence =
            valid ? std::clamp(
                        magnitude / (4.0 * config_.zero_crossing_hysteresis_v),
                        0.0, 1.0)
                  : 0.0;
        estimate_.valid = valid;
        return estimate_;
    }

    [[nodiscard]] const BldcSensorlessConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const BldcSensorlessEstimate& estimate() const noexcept {
        return estimate_;
    }

private:
    [[nodiscard]] static int floating_phase(int sector) noexcept {
        static constexpr int kHigh[6] = {0, 0, 1, 1, 2, 2};
        static constexpr int kLow[6] = {1, 2, 2, 0, 0, 1};
        const int s = ((sector % 6) + 6) % 6;
        for (int phase = 0; phase < 3; ++phase) {
            if (phase != kHigh[s] && phase != kLow[s]) return phase;
        }
        return 0;
    }

    BldcSensorlessConfig config_;
    double pll_kp_ = 0.0;
    double pll_ki_ = 0.0;
    double filtered_bemf_ = 0.0;
    double previous_bemf_ = 0.0;
    double time_since_crossing_s_ = 0.0;
    double theta_ = 0.0;
    double previous_angle_ = 0.0;
    double speed_ = 0.0;
    double confident_time_s_ = 0.0;
    bool has_previous_ = false;
    bool has_crossing_ = false;
    bool initialized_ = false;
    BldcSensorlessEstimate estimate_{};
};

}  // namespace controlcore::control
