#pragma once

#include "../motion/pi.hpp"
#include "types.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace controlcore::control {

struct CurrentLoopConfig {
    double stator_resistance_ohm = 0.5;
    double d_inductance_h = 0.002;
    double q_inductance_h = 0.002;
    double flux_linkage_wb = 0.05;
    double maximum_voltage_v = 20.0;
    motion::PiConfig d_axis{0.5, 300.0, 0.002, -20.0, 20.0};
    motion::PiConfig q_axis{0.5, 300.0, 0.002, -20.0, 20.0};

    void validate() const {
        if (!(stator_resistance_ohm > 0.0) || !(d_inductance_h > 0.0) ||
            !(q_inductance_h > 0.0) || !(maximum_voltage_v > 0.0)) {
            throw std::invalid_argument("invalid current loop parameters");
        }
        d_axis.validate();
        q_axis.validate();
    }
};

struct CurrentLoopOutput {
    double d_voltage_v = 0.0;
    double q_voltage_v = 0.0;
    bool saturated = false;
};

// dq current loop for PMSM, induction and synchronous machines. It includes
// the back-emf/decoupling feed-forward terms so the PI only corrects model
// mismatch. Vector voltage limiting preserves the requested voltage angle.
class CurrentLoop {
public:
    explicit CurrentLoop(CurrentLoopConfig config)
        : config_(std::move(config)),
          d_axis_(config_.d_axis),
          q_axis_(config_.q_axis) {
        config_.validate();
    }

    CurrentLoopOutput update(double d_reference_a, double q_reference_a,
                             double d_current_a, double q_current_a,
                             double electrical_speed_rad_s, double dt_s) {
        if (!(dt_s > 0.0) || !std::isfinite(d_reference_a) ||
            !std::isfinite(q_reference_a)) {
            throw std::invalid_argument("invalid current loop update");
        }
        const double d_error = d_reference_a - d_current_a;
        const double q_error = q_reference_a - q_current_a;
        const motion::PiOutput d_pi = d_axis_.update(d_error, dt_s);
        const motion::PiOutput q_pi = q_axis_.update(q_error, dt_s);
        const double omega = electrical_speed_rad_s;
        double d_voltage = d_pi.value -
                           omega * config_.q_inductance_h * q_current_a;
        double q_voltage = q_pi.value +
                           omega * (config_.d_inductance_h * d_current_a +
                                    config_.flux_linkage_wb);
        const double magnitude = std::hypot(d_voltage, q_voltage);
        CurrentLoopOutput result;
        if (magnitude > config_.maximum_voltage_v) {
            const double scale = config_.maximum_voltage_v / magnitude;
            d_voltage *= scale;
            q_voltage *= scale;
            result.saturated = true;
        }
        result.d_voltage_v = d_voltage;
        result.q_voltage_v = q_voltage;
        return result;
    }

    void reset() {
        d_axis_.reset(0.0);
        q_axis_.reset(0.0);
    }

    [[nodiscard]] const CurrentLoopConfig& config() const noexcept {
        return config_;
    }

private:
    CurrentLoopConfig config_;
    motion::PiController d_axis_;
    motion::PiController q_axis_;
};

}  // namespace controlcore::control
