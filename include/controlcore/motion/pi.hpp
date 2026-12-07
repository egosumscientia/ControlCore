#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::motion {

struct PiConfig {
    double kp = 0.0150;             // duty/(rad/s)
    double ki = 0.0785;             // duty/rad
    double tracking_time_s = 0.0033;  // anti-windup Tt
    double output_min = -1.0;
    double output_max = 1.0;

    void validate() const {
        if (!std::isfinite(kp) || !std::isfinite(ki) ||
            !std::isfinite(tracking_time_s) || !(tracking_time_s > 0.0)) {
            throw std::invalid_argument("invalid PI configuration");
        }
        if (!(output_min < output_max)) {
            throw std::invalid_argument("invalid PI output limits");
        }
    }
};

struct PiOutput {
    double value = 0.0;
    double unsaturated = 0.0;
    bool saturated = false;
};

// PI with back-calculation anti-windup. The integrator is expressed in output
// units; the correction is (u_sat - u_unsat) * dt / Tt.
class PiController {
public:
    explicit PiController(PiConfig config) : config_(config) {
        config_.validate();
    }

    void reset(double integrator = 0.0) noexcept {
        integrator_ = integrator;
    }

    PiOutput update(double error, double dt_s) {
        if (!(dt_s > 0.0) || !std::isfinite(error)) {
            throw std::invalid_argument("invalid PI update");
        }
        const double proportional = config_.kp * error;
        integrator_ += config_.ki * error * dt_s;
        const double unsaturated = proportional + integrator_;
        const double limited =
            std::clamp(unsaturated, config_.output_min, config_.output_max);
        if (limited != unsaturated) {
            integrator_ += (limited - unsaturated) * dt_s /
                           config_.tracking_time_s;
        }
        PiOutput result;
        result.value = limited;
        result.unsaturated = unsaturated;
        result.saturated = limited != unsaturated;
        return result;
    }

    // Back-calculation for a limit applied outside this PI (for example a
    // vector voltage limit shared by the d and q axes). The correction uses
    // the same tracking time as the internal saturation path and leaves the
    // integrator in output units.
    void apply_external_limit(double applied, double requested, double dt_s) {
        if (!(dt_s > 0.0) || !std::isfinite(applied) ||
            !std::isfinite(requested)) {
            throw std::invalid_argument("invalid PI anti-windup update");
        }
        integrator_ += (applied - requested) * dt_s /
                       config_.tracking_time_s;
    }

    [[nodiscard]] const PiConfig& config() const noexcept { return config_; }
    [[nodiscard]] double integrator() const noexcept { return integrator_; }

private:
    PiConfig config_;
    double integrator_ = 0.0;
};

}  // namespace controlcore::motion
