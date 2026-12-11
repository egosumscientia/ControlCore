#pragma once

#include "controlcore/control/modulation.hpp"
#include "controlcore/motors/common/transforms.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace controlcore::control {

// Why the low-speed start stopped safely. EstimateLost covers both a
// measurement that did not produce a valid fresh angle in time and an estimate
// that aged out; Incoherent covers a speed that the position evidence cannot
// support.
enum class SrmStartupFault : std::uint8_t {
    None = 0,
    EstimateLost,
    Incoherent
};

// Low-speed startup controller for the switched reluctance machine without a
// position sensor. It alternates short torque bursts with a full injection
// measurement cycle: the standstill estimator supplies the angle, the burst
// advances the rotor in the commanded direction, and the next cycle updates
// the angle before the rotor can slip by half a tooth pitch. The estimator
// remains the only source of position; no plant state is used.
//
// Every accepted position is extrapolated by the estimated speed over the age
// of the measurement (zero-order prediction). This compensates the latency of
// the injection cycle, which at the top of the probe range is comparable to
// half a tooth pitch. The speed is direction-aware only when no previous speed
// exists to predict with; afterwards the pitch representative closest to the
// prediction is used, and a displacement the prediction cannot explain is
// rejected instead of forced into the commanded direction. That is what lets
// the supervisor see a reversal and what prevents a stale or rejected estimate
// from enabling a torque burst.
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
    // Without a fresh, valid angle in this time the start stops safely: it
    // never applies a torque burst on a stale estimate.
    double measure_timeout_s = 0.08;
    // Largest age of an accepted position that may drive a burst or feed the
    // commutation angle. It must exceed a complete pulse cycle.
    double maximum_position_age_s = 0.2;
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
            !(maximum_position_age_s > 0.0) ||
            !(maximum_position_age_s >= measure_timeout_s) ||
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
    // Commutation angle: the last accepted injection position extrapolated by
    // the estimated speed over the measurement age, wrapped to one tooth
    // pitch. It is the angle the controller must use while starting.
    double position_rad = 0.0;
    bool position_valid = false;
    // Direction-aware speed from successive injection positions. The
    // estimator's position is modulo one tooth pitch, so the predicted
    // representative of the wrapped difference is used.
    double speed_rad_s = 0.0;
    bool speed_valid = false;
    double acceleration_rad_s2 = 0.0;
    bool acceleration_valid = false;
    // Signed travel accumulated from the accepted position intervals.
    double displacement_rad = 0.0;
    bool displacement_valid = false;
    SrmStartupFault fault = SrmStartupFault::None;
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
        fresh_ = false;
        has_position_ = false;
        speed_valid_ = false;
        acceleration_valid_ = false;
        displacement_valid_ = false;
        fault_ = SrmStartupFault::None;
        position_rad_ = 0.0;
        previous_position_rad_ = 0.0;
        speed_rad_s_ = 0.0;
        acceleration_rad_s2_ = 0.0;
        displacement_rad_ = 0.0;
        since_position_s_ = 0.0;
        timer_s_ = 0.0;
        output_ = SrmStartupOutput{};
    }

    // `direction` is the sign of the commanded speed. `position_fresh` is
    // true on the step where a new, valid injection estimate arrived; the
    // caller must not pass rejected or unobservable estimates as fresh.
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
        if (fault_ != SrmStartupFault::None) {
            // Safe stop: no bursts, no probing, no speed or position
            // presented as usable until an explicit reset.
            stop_actuation();
            output_.fault = fault_;
            return output_;
        }
        const bool reverse = direction < 0.0;
        const double pitch =
            motors::kTwoPi / static_cast<double>(config_.rotor_teeth);
        since_position_s_ += dt_s;
        if (has_position_ &&
            since_position_s_ > config_.maximum_position_age_s) {
            speed_valid_ = false;
            acceleration_valid_ = false;
            fault_ = SrmStartupFault::EstimateLost;
            stop_actuation();
            output_.fault = fault_;
            return output_;
        }
        if (position_fresh) {
            const double interval_s = since_position_s_;
            const bool had_previous = has_position_;
            bool accepted = true;
            bool acceleration_measured = false;
            double acceleration = 0.0;
            double candidate = 0.0;
            if (had_previous) {
                if (!(interval_s > 0.0)) {
                    accepted = false;
                } else {
                    const double wrapped = std::remainder(
                        position_rad - previous_position_rad_, pitch);
                    if (speed_valid_ &&
                        interval_s <= config_.maximum_position_age_s) {
                        // Zero-order prediction: pick the pitch
                        // representative closest to the expected travel.
                        const double expected = speed_rad_s_ * interval_s;
                        double best = wrapped;
                        for (const double shift : {-pitch, pitch}) {
                            if (std::abs(wrapped + shift - expected) <
                                std::abs(best - expected)) {
                                best = wrapped + shift;
                            }
                        }
                        // A quarter of a tooth pitch is the largest residual
                        // the prediction can explain for the configured
                        // acceleration and measurement interval.
                        const double tolerance = 0.25 * pitch;
                        if (std::abs(best - expected) <= tolerance) {
                            candidate = best / interval_s;
                        } else if (wrapped < 0.0 &&
                                   std::abs(wrapped) <= tolerance) {
                            // The evidence is unambiguously backwards.
                            candidate = wrapped / interval_s;
                        } else {
                            accepted = false;
                        }
                    } else {
                        // No prediction to gate with: seed from the
                        // commanded direction only for the first interval.
                        candidate = wrapped;
                        if (reverse ? candidate > 0.0 : candidate < 0.0) {
                            candidate += reverse ? -pitch : pitch;
                        }
                        candidate /= interval_s;
                    }
                    if (accepted &&
                        std::abs(candidate) > config_.maximum_speed_rad_s) {
                        accepted = false;
                    }
                    if (accepted && speed_valid_) {
                        acceleration =
                            (candidate - speed_rad_s_) / interval_s;
                        acceleration_measured = true;
                    }
                }
            }
            if (!accepted) {
                speed_valid_ = false;
                acceleration_valid_ = false;
                fault_ = SrmStartupFault::Incoherent;
                stop_actuation();
                output_.fault = fault_;
                return output_;
            }
            if (had_previous && accepted) {
                displacement_rad_ += candidate * interval_s;
                displacement_valid_ = true;
                speed_rad_s_ = candidate;
                speed_valid_ = true;
                acceleration_rad_s2_ = acceleration;
                acceleration_valid_ = acceleration_measured;
            }
            position_rad_ = position_rad;
            previous_position_rad_ = position_rad;
            has_position_ = true;
            since_position_s_ = 0.0;
            fresh_ = true;
        }
        const double position = commutation_position(pitch);
        output_.position_rad = position;
        output_.position_valid = has_position_;
        output_.speed_rad_s = speed_valid_ ? speed_rad_s_ : 0.0;
        output_.speed_valid = speed_valid_;
        output_.acceleration_rad_s2 =
            acceleration_valid_ ? acceleration_rad_s2_ : 0.0;
        output_.acceleration_valid = acceleration_valid_;
        output_.displacement_rad = displacement_rad_;
        output_.displacement_valid = displacement_valid_;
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
                if (srm_phase_active(position,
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
        if (fresh_ && timer_s_ >= config_.measure_time_s) {
            driving_ = true;
            timer_s_ = 0.0;
            fresh_ = false;
            on_.fill(false);
        } else if (timer_s_ >= config_.measure_timeout_s) {
            // Measurement expired without a fresh, valid, sufficiently
            // confident angle: never apply a torque burst on stale evidence.
            speed_valid_ = false;
            acceleration_valid_ = false;
            fault_ = SrmStartupFault::EstimateLost;
            stop_actuation();
            output_.fault = fault_;
            output_.position_valid = false;
            output_.speed_valid = false;
            output_.acceleration_valid = false;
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
    [[nodiscard]] double commutation_position(double pitch) const noexcept {
        double position = position_rad_;
        if (speed_valid_) {
            position += speed_rad_s_ * since_position_s_;
        }
        position = std::fmod(position, pitch);
        if (position < 0.0) position += pitch;
        return position;
    }

    void stop_actuation() noexcept {
        on_.fill(false);
        driving_ = false;
        settling_ = false;
        fresh_ = false;
        timer_s_ = 0.0;
    }

    SrmStartupConfig config_;
    std::array<bool, 8> on_{};
    bool driving_ = false;
    bool settling_ = false;
    bool fresh_ = false;
    bool has_position_ = false;
    bool speed_valid_ = false;
    bool acceleration_valid_ = false;
    bool displacement_valid_ = false;
    SrmStartupFault fault_ = SrmStartupFault::None;

    double position_rad_ = 0.0;
    double previous_position_rad_ = 0.0;
    double speed_rad_s_ = 0.0;
    double acceleration_rad_s2_ = 0.0;
    double displacement_rad_ = 0.0;
    double since_position_s_ = 0.0;
    double timer_s_ = 0.0;
    SrmStartupOutput output_{};
};

}  // namespace controlcore::control
