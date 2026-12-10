#pragma once

#include "../motion/pi.hpp"
#include "modulation.hpp"
#include "types.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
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
        if (!std::isfinite(stator_resistance_ohm) ||
            !(stator_resistance_ohm > 0.0) ||
            !std::isfinite(d_inductance_h) || !(d_inductance_h > 0.0) ||
            !std::isfinite(q_inductance_h) || !(q_inductance_h > 0.0) ||
            !std::isfinite(flux_linkage_wb) || flux_linkage_wb < 0.0 ||
            !std::isfinite(maximum_voltage_v) ||
            !(maximum_voltage_v > 0.0)) {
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
        return update_with_limit(d_reference_a, q_reference_a, d_current_a,
                                 q_current_a, electrical_speed_rad_s, dt_s,
                                 config_.maximum_voltage_v,
                                 config_.flux_linkage_wb);
    }

    // Dynamic limit for a two-level voltage-source inverter. The effective
    // vector limit is the smallest of the configured voltage, the linear SVM
    // capability `Vbus/√3` (peak phase voltage for modulation index 2/√3),
    // and an explicitly configured modulation ceiling. The latter is passed
    // as a modulation index (peak phase / (Vbus/2)).
    CurrentLoopOutput update(double d_reference_a, double q_reference_a,
                             double d_current_a, double q_current_a,
                             double electrical_speed_rad_s, double dt_s,
                             double bus_voltage_v, double modulation_limit,
                             double flux_linkage_wb =
                                 std::numeric_limits<double>::quiet_NaN()) {
        if (!std::isfinite(bus_voltage_v) || !(bus_voltage_v > 0.0) ||
            !std::isfinite(modulation_limit) || !(modulation_limit > 0.0)) {
            throw std::invalid_argument("invalid current loop voltage limit");
        }
        const double linear_modulation =
            std::min(modulation_limit, kSvmLinearLimit);
        const double svm_voltage_limit =
            0.5 * bus_voltage_v * linear_modulation;
        const double effective_flux =
            std::isfinite(flux_linkage_wb) ? flux_linkage_wb
                                           : config_.flux_linkage_wb;
        return update_with_limit(
            d_reference_a, q_reference_a, d_current_a, q_current_a,
            electrical_speed_rad_s, dt_s,
            std::min(config_.maximum_voltage_v, svm_voltage_limit),
            effective_flux);
    }

    void reset() {
        d_axis_.reset(0.0);
        q_axis_.reset(0.0);
    }

private:
    CurrentLoopOutput update_with_limit(double d_reference_a,
                                        double q_reference_a,
                                        double d_current_a,
                                        double q_current_a,
                                        double electrical_speed_rad_s,
                                        double dt_s, double voltage_limit,
                                        double flux_linkage_wb) {
        if (!(dt_s > 0.0) || !std::isfinite(d_reference_a) ||
            !std::isfinite(q_reference_a)) {
            throw std::invalid_argument("invalid current loop update");
        }
        if (!std::isfinite(voltage_limit) || !(voltage_limit > 0.0)) {
            throw std::invalid_argument("invalid current loop voltage limit");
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
                                    flux_linkage_wb);
        const double requested_d_voltage = d_voltage;
        const double requested_q_voltage = q_voltage;
        const double magnitude = std::hypot(d_voltage, q_voltage);
        CurrentLoopOutput result;
        if (magnitude > voltage_limit) {
            const double scale = voltage_limit / magnitude;
            d_voltage *= scale;
            q_voltage *= scale;
            result.saturated = true;
            // D-09: the scalar PI anti-windup only sees its per-axis limit.
            // When the shared voltage vector is limited, both integrators
            // must also be corrected against the actually applied voltage.
            d_axis_.apply_external_limit(d_voltage, requested_d_voltage, dt_s);
            q_axis_.apply_external_limit(q_voltage, requested_q_voltage, dt_s);
        }
        result.d_voltage_v = d_voltage;
        result.q_voltage_v = q_voltage;
        return result;
    }

public:
    [[nodiscard]] const CurrentLoopConfig& config() const noexcept {
        return config_;
    }
    // Diagnostic accessors for the d/q integrators (output units).
    [[nodiscard]] double d_integrator() const noexcept {
        return d_axis_.integrator();
    }
    [[nodiscard]] double q_integrator() const noexcept {
        return q_axis_.integrator();
    }

private:
    CurrentLoopConfig config_;
    motion::PiController d_axis_;
    motion::PiController q_axis_;
};

}  // namespace controlcore::control
