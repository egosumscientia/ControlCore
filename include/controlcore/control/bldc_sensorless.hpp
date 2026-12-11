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
    // Filter applied to the speed obtained from the interval between zero
    // crossings. Each interval spans 60 electrical degrees.
    double speed_filter_time_s = 0.002;
    double zero_crossing_timeout_s = 0.05;
    double confidence_time_s = 0.002;

    void validate() const {
        if (pole_pairs <= 0 || !(minimum_speed_rad_s > 0.0) ||
            !(maximum_speed_rad_s > minimum_speed_rad_s) ||
            !(zero_crossing_hysteresis_v > 0.0) ||
            !(filter_time_s > 0.0) || !(speed_filter_time_s > 0.0) ||
            !(zero_crossing_timeout_s > 0.0) ||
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
    }

    void reset() noexcept {
        filtered_bemf_ = 0.0;
        time_since_crossing_s_ = 0.0;
        theta_ = 0.0;
        speed_ = 0.0;
        confident_time_s_ = 0.0;
        previous_sector_ = -1;
        previous_commanded_sector_ = -1;
        previous_crossing_angle_ = 0.0;
        last_physical_crossing_ = 0.0;
        direction_ = 1.0;
        armed_positive_ = false;
        armed_negative_ = false;
        has_crossing_ = false;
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
        // Direction of rotation from the commanded sector sequence. For
        // negative speed the measured EMF is inverted with respect to the
        // phase waveform, so a measured rising crossing corresponds to a
        // falling crossing of the flux waveform.
        if (previous_commanded_sector_ >= 0) {
            const int delta =
                ((sector - previous_commanded_sector_ + 9) % 6) - 3;
            if (delta > 0) {
                direction_ = 1.0;
            } else if (delta < 0) {
                direction_ = -1.0;
            }
        }
        previous_commanded_sector_ = sector;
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
        // The zero crossing of the floating phase is the fundamental timing
        // signal (EM-BLDC-SENSORLESS §3.1). The electrical angle is known at
        // each crossing; the speed comes from the interval between crossings
        // (60 electrical degrees) and the angle is integrated in between. This
        // avoids a full-angle PLL on a waveform whose flat tops carry no
        // position information.
        const int floating = floating_phase(sector);
        const double floating_bemf =
            floating == 0 ? bemf_a : (floating == 1 ? bemf_b : bemf_c);
        if (sector != previous_sector_) {
            // The filtered signal belongs to another phase now; restart it so
            // the phase change is not mistaken for a crossing. The new phase
            // starts far from zero, which arms the corresponding band.
            filtered_bemf_ = floating_bemf;
            const double hysteresis = config_.zero_crossing_hysteresis_v;
            armed_positive_ = filtered_bemf_ >= hysteresis;
            armed_negative_ = filtered_bemf_ <= -hysteresis;
            previous_sector_ = sector;
        }
        const double alpha_filter =
            dt_s / (config_.filter_time_s + dt_s);
        filtered_bemf_ += alpha_filter * (floating_bemf - filtered_bemf_);
        time_since_crossing_s_ += dt_s;
        // Schmitt trigger on the filtered floating-phase EMF. A crossing is
        // confirmed only after the signal has been armed in the opposite band,
        // so a slow sweep through zero is not missed and noise inside one band
        // does not retrigger.
        const double hysteresis = config_.zero_crossing_hysteresis_v;
        bool rising = false;
        bool falling = false;
        if (armed_positive_ && filtered_bemf_ <= -hysteresis) {
            falling = true;
            armed_positive_ = false;
            armed_negative_ = true;
        } else if (armed_negative_ && filtered_bemf_ >= hysteresis) {
            rising = true;
            armed_negative_ = false;
            armed_positive_ = true;
        } else if (filtered_bemf_ >= hysteresis) {
            armed_positive_ = true;
            armed_negative_ = false;
        } else if (filtered_bemf_ <= -hysteresis) {
            armed_negative_ = true;
            armed_positive_ = false;
        }
        if (rising || falling) {
            estimate_.zero_crossing = true;
            const bool physical_rising =
                direction_ >= 0.0 ? rising : !rising;
            const double crossing =
                crossing_angle(floating, physical_rising);
            if (has_crossing_ && time_since_crossing_s_ > 0.0) {
                const double travelled = std::remainder(
                    crossing - last_physical_crossing_, motors::kTwoPi);
                const double raw_speed =
                    travelled / time_since_crossing_s_;
                // The filter is updated once per crossing, so its coefficient
                // uses the crossing interval, not the control period.
                const double speed_alpha =
                    time_since_crossing_s_ /
                    (config_.speed_filter_time_s + time_since_crossing_s_);
                speed_ += speed_alpha * (raw_speed - speed_);
            }
            theta_ = crossing;
            speed_ = std::clamp(speed_, -config_.maximum_speed_rad_s,
                                config_.maximum_speed_rad_s);
            last_physical_crossing_ = crossing;
            previous_crossing_angle_ = crossing;
            time_since_crossing_s_ = 0.0;
            has_crossing_ = true;
        }
        if (has_crossing_) {
            theta_ = motors::wrap_angle(
                previous_crossing_angle_ + speed_ * time_since_crossing_s_);
        }

        // A short interval without a measurable EMF (for example while the
        // current loop momentarily commands zero voltage) must not discard a
        // valid estimate: the angle coasts from the last crossing. Only a gap
        // longer than the declared timeout makes the position unobservable.
        const bool recent_crossing =
            has_crossing_ &&
            time_since_crossing_s_ <= config_.zero_crossing_timeout_s;
        const bool observable =
            recent_crossing &&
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

    // Electrical angle of the zero crossing of a phase EMF. The trapezoidal
    // waveform crosses zero at 0 and pi for phase A, shifted by 120 degrees
    // for B and C.
    [[nodiscard]] static double crossing_angle(int phase,
                                               bool rising) noexcept {
        const double base = motors::kTwoPi * static_cast<double>(phase) / 3.0;
        return motors::wrap_angle(base + (rising ? 0.0 : motors::kPi));
    }

    BldcSensorlessConfig config_;
    double filtered_bemf_ = 0.0;
    double time_since_crossing_s_ = 0.0;
    double theta_ = 0.0;
    double speed_ = 0.0;
    double confident_time_s_ = 0.0;
    double previous_crossing_angle_ = 0.0;
    double last_physical_crossing_ = 0.0;
    int previous_sector_ = -1;
    int previous_commanded_sector_ = -1;
    double direction_ = 1.0;
    bool armed_positive_ = false;
    bool armed_negative_ = false;
    bool has_crossing_ = false;
    BldcSensorlessEstimate estimate_{};
};

}  // namespace controlcore::control
