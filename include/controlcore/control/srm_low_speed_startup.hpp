#pragma once

#include "controlcore/control/modulation.hpp"
#include "controlcore/motors/common/transforms.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace controlcore::control {

// Low-speed startup controller for the switched reluctance machine without a
// position sensor. It alternates short torque bursts with a full injection
// measurement cycle: the standstill estimator supplies the angle, the burst
// advances the rotor in the commanded direction, and the next cycle updates
// the angle before the rotor can slip by half a tooth pitch. The estimator
// remains the only source of position; no plant state is used.
//
// The torque burst uses the same phase window and direction mapping as the
// normal controller (EM-SRM-SENSORLESS §3.2 for the gradient measurement).
struct SrmStartupConfig {
    int phase_count = 3;
    int rotor_teeth = 6;
    double turn_on_rad = motors::kPi;
    double turn_off_rad = 1.95 * motors::kPi;
    double target_current_a = 0.6;
    double hysteresis_a = 0.05;
    // Torque burst; it must stay short compared with the time the rotor needs
    // to move half a tooth pitch at the hand-over speed.
    double drive_time_s = 0.01;
    // After a torque burst the driven phase freewheels; its current must
    // decay before the incremental-inductance probes, otherwise the rise is
    // measured on top of a decaying baseline and the estimate is rejected.
    double settle_time_s = 0.03;
    double measure_time_s = 0.005;
    double measure_timeout_s = 0.08;
    // Largest speed the pulsed estimator can resolve; a larger apparent
    // increment is a wrap between measurement cycles and is rejected.
    double maximum_speed_rad_s = 12.0;

    void validate() const {
        if (phase_count <= 0 || phase_count > 8 || rotor_teeth <= 0 ||
            !(turn_on_rad >= 0.0) || !(turn_off_rad >= 0.0) ||
            !(target_current_a > 0.0) || !(hysteresis_a >= 0.0) ||
            !(drive_time_s > 0.0) || !(settle_time_s >= 0.0) ||
            !(measure_time_s >= 0.0) ||
            !(measure_timeout_s > measure_time_s) ||
            !(maximum_speed_rad_s > 0.0)) {
            throw std::invalid_argument("invalid SRM startup configuration");
        }
    }
};

struct SrmStartupOutput {
    std::array<double, 8> duty{};
    int active_phase = -1;
    bool driving = false;
    bool request_measurement = false;
    // Direction-aware speed from successive injection positions. The
    // estimator's position is modulo one tooth pitch, so the direction is
    // used to pick the correct representative of the wrapped difference.
    double speed_rad_s = 0.0;
    bool speed_valid = false;
};

class SrmLowSpeedStartup {
public:
    explicit SrmLowSpeedStartup(SrmStartupConfig config = {})
        : config_(config) {
        config_.validate();
    }

    void reset() noexcept {
        on_.fill(false);
        driving_ = false;
        settling_ = false;
        timer_s_ = 0.0;
        fresh_ = false;
        has_position_ = false;
        speed_valid_ = false;
        speed_rad_s_ = 0.0;
        time_since_position_s_ = 0.0;
        output_ = SrmStartupOutput{};
    }

    // `direction` is the sign of the commanded speed. `position_fresh` is
    // true on the step where a new injection estimate arrived.
    SrmStartupOutput update(const std::array<double, 8>& current_a,
                            double position_rad, bool enabled,
                            double direction, bool position_fresh,
                            double current_reference_a, double dt_s) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid startup period");
        }
        output_ = SrmStartupOutput{};
        if (!enabled || direction == 0.0) {
            reset();
            return output_;
        }
        const bool reverse = direction < 0.0;
        time_since_position_s_ += dt_s;
        if (position_fresh) {
            const double pitch =
                motors::kTwoPi / static_cast<double>(config_.rotor_teeth);
            if (has_position_ && time_since_position_s_ > 0.0) {
                double delta = std::remainder(
                    position_rad - last_position_rad_, pitch);
                if (reverse && delta > 0.0) delta -= pitch;
                if (!reverse && delta < 0.0) delta += pitch;
                const double candidate =
                    delta / time_since_position_s_;
                if (std::abs(candidate) <= config_.maximum_speed_rad_s) {
                    speed_rad_s_ = candidate;
                    speed_valid_ = true;
                }
            }
            last_position_rad_ = position_rad;
            has_position_ = true;
            time_since_position_s_ = 0.0;
        }
        output_.speed_rad_s = speed_rad_s_;
        output_.speed_valid = speed_valid_;
        if (driving_) {
            output_.driving = true;
            output_.request_measurement = false;
            timer_s_ += dt_s;
            // Positive torque is produced while the phase electrical angle
            // lies in the forward window; the opposite direction requires the
            // complementary window. Using the same angle and the swapped
            // bounds selects, at every rotor position, the phase whose
            // inductance slope opposes the commanded rotation.
            const double turn_on =
                reverse ? config_.turn_off_rad : config_.turn_on_rad;
            const double turn_off =
                reverse ? config_.turn_on_rad : config_.turn_off_rad;
            int active = -1;
            for (int phase = 0; phase < config_.phase_count; ++phase) {
                if (srm_phase_active(position_rad,
                                     static_cast<std::uint8_t>(phase),
                                     static_cast<std::uint8_t>(
                                         config_.phase_count),
                                     config_.rotor_teeth, turn_on, turn_off)) {
                    active = phase;
                    break;
                }
            }
            if (active != output_.active_phase && active >= 0 &&
                active < config_.phase_count) {
                on_.fill(false);
            }
            output_.active_phase = active;
            if (active >= 0) {
                const double target =
                    current_reference_a > 0.0 ? current_reference_a
                                              : config_.target_current_a;
                const double current =
                    current_a[static_cast<std::size_t>(active)];
                bool& on = on_[static_cast<std::size_t>(active)];
                if (on) {
                    if (current >= target + config_.hysteresis_a) {
                        on = false;
                    }
                } else if (current <= target - config_.hysteresis_a) {
                    on = true;
                }
                output_.duty[static_cast<std::size_t>(active)] =
                    on ? 1.0 : 0.0;
            } else {
                // No phase conducts at this angle in the commanded
                // direction: skip the burst instead of applying negative
                // torque.
                timer_s_ = config_.drive_time_s;
            }
            if (timer_s_ >= config_.drive_time_s) {
                driving_ = false;
                settling_ = config_.settle_time_s > 0.0;
                timer_s_ = 0.0;
                on_.fill(false);
            }
            return output_;
        }
        if (settling_) {
            timer_s_ += dt_s;
            if (timer_s_ >= config_.settle_time_s) {
                settling_ = false;
                timer_s_ = 0.0;
                fresh_ = false;
            }
            return output_;
        }
        output_.request_measurement = true;
        timer_s_ += dt_s;
        if (position_fresh) fresh_ = true;
        if ((fresh_ && timer_s_ >= config_.measure_time_s) ||
            timer_s_ >= config_.measure_timeout_s) {
            driving_ = true;
            timer_s_ = 0.0;
            fresh_ = false;
            on_.fill(false);
        }
        return output_;
    }

    [[nodiscard]] const SrmStartupConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const SrmStartupOutput& output() const noexcept {
        return output_;
    }

private:
    SrmStartupConfig config_;
    std::array<bool, 8> on_{};
    bool driving_ = false;
    bool settling_ = false;
    bool fresh_ = false;
    bool has_position_ = false;
    bool speed_valid_ = false;
    double speed_rad_s_ = 0.0;
    double last_position_rad_ = 0.0;
    double time_since_position_s_ = 0.0;
    double timer_s_ = 0.0;
    SrmStartupOutput output_{};
};

}  // namespace controlcore::control
