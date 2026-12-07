#pragma once

#include "../common/constants.hpp"
#include "../common/parameter_source.hpp"
#include "../common/transforms.hpp"
#include "../common/validation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::motors {

// Numerically stable log(cosh(x)) for coenergy and torque. The direct
// expression overflows for large |x| even though log(cosh(x)) ~ |x| - log 2.
[[nodiscard]] inline double log_cosh(double x) {
    const double magnitude = std::abs(x);
    return magnitude + std::log1p(std::exp(-2.0 * magnitude)) -
           0.69314718055994530942;
}

// Flux-linkage map psi(i, theta). Torque is the derivative of coenergy with
// respect to position at constant current. Implementations may be analytic
// reference maps or interpolated manufacturer/experimental data.
class FluxMap {
public:
    virtual ~FluxMap() = default;
    [[nodiscard]] virtual double flux(double current, double theta) const = 0;
    [[nodiscard]] virtual double dflux_dcurrent(double current, double theta) const = 0;
    [[nodiscard]] virtual double dflux_dtheta(double current, double theta) const = 0;
    [[nodiscard]] virtual double coenergy(double current, double theta) const = 0;
    [[nodiscard]] virtual double torque(double current, double theta) const = 0;
};

// Smooth saturating reference map:
// psi = L(theta) i_sat tanh(i/i_sat),
// L(theta) = Lmin + (Lmax-Lmin)/2 (1 + cos(n theta + phase)).
// Parameters are reference-virtual, not manufacturer data.
class AnalyticSrmFluxMap final : public FluxMap {
public:
    AnalyticSrmFluxMap(double minimum_inductance, double maximum_inductance,
                       double saturation_current, int rotor_teeth,
                       double phase_offset = 0.0,
                       ParameterMetadata metadata = {})
        : minimum_inductance_(minimum_inductance),
          maximum_inductance_(maximum_inductance),
          saturation_current_(saturation_current),
          rotor_teeth_(rotor_teeth),
          phase_offset_(phase_offset),
          metadata_(std::move(metadata)) {
        require_positive(minimum_inductance_, "minimum_inductance");
        require_positive(maximum_inductance_, "maximum_inductance");
        require_condition(maximum_inductance_ > minimum_inductance_,
                          "maximum_inductance must exceed minimum_inductance");
        require_positive(saturation_current_, "saturation_current");
        require_condition(rotor_teeth_ > 0, "rotor_teeth must be positive");
        require_finite(phase_offset_, "phase_offset");
    }

    [[nodiscard]] double flux(double current, double theta) const override {
        return inductance(theta) * saturation_current_ *
               std::tanh(current / saturation_current_);
    }

    [[nodiscard]] double dflux_dcurrent(double current, double theta) const override {
        // 1/cosh(x)^2 written through the decaying exponential; avoids
        // overflow and preserves the positive incremental inductance.
        const double magnitude = std::abs(current / saturation_current_);
        const double decay = std::exp(-2.0 * magnitude);
        const double sech_squared = 4.0 * decay / ((1.0 + decay) * (1.0 + decay));
        return inductance(theta) * sech_squared;
    }

    [[nodiscard]] double dflux_dtheta(double current, double theta) const override {
        return d_inductance(theta) * saturation_current_ *
               std::tanh(current / saturation_current_);
    }

    [[nodiscard]] double coenergy(double current, double theta) const override {
        return inductance(theta) * saturation_current_ * saturation_current_ *
               log_cosh(current / saturation_current_);
    }

    [[nodiscard]] double torque(double current, double theta) const override {
        return d_inductance(theta) * saturation_current_ * saturation_current_ *
               log_cosh(current / saturation_current_);
    }

    [[nodiscard]] const ParameterMetadata& metadata() const noexcept {
        return metadata_;
    }

private:
    [[nodiscard]] double inductance(double theta) const {
        return minimum_inductance_ +
               0.5 * (maximum_inductance_ - minimum_inductance_) *
                   (1.0 + std::cos(rotor_teeth_ * theta + phase_offset_));
    }

    [[nodiscard]] double d_inductance(double theta) const {
        return -0.5 * (maximum_inductance_ - minimum_inductance_) *
               rotor_teeth_ * std::sin(rotor_teeth_ * theta + phase_offset_);
    }

    double minimum_inductance_;
    double maximum_inductance_;
    double saturation_current_;
    int rotor_teeth_;
    double phase_offset_;
    ParameterMetadata metadata_;
};

// Bilinear interpolation of measured/tabulated flux data. Currents must be
// strictly increasing. Angles are periodic in [0, 2*pi) and uniformly spaced.
// Derivatives and coenergy are numerical; use an analytic map when available.
class TabulatedFluxMap final : public FluxMap {
public:
    TabulatedFluxMap(std::vector<double> currents, std::vector<double> angles,
                     std::vector<std::vector<double>> flux,
                     ParameterMetadata metadata = {})
        : currents_(std::move(currents)), angles_(std::move(angles)),
          flux_(std::move(flux)), metadata_(std::move(metadata)) {
        require_condition(currents_.size() >= 2, "flux map needs at least two currents");
        require_condition(angles_.size() >= 3, "flux map needs at least three angles");
        require_size(flux_.size(), currents_.size(), "flux rows");
        require_condition(currents_.front() <= 0.0 && currents_.back() >= 0.0,
                          "flux map current grid must contain zero");
        require_condition(currents_.back() > currents_.front(),
                          "flux map current grid must have positive span");
        for (std::size_t i = 0; i < currents_.size(); ++i) {
            require_finite(currents_[i], "flux map current");
            if (i > 0) require_condition(currents_[i] > currents_[i - 1],
                                         "flux map currents must increase");
            require_size(flux_[i].size(), angles_.size(), "flux columns");
            for (std::size_t j = 0; j < flux_[i].size(); ++j) {
                require_finite(flux_[i][j], "flux value");
                // F15: incremental inductance must be positive everywhere
                // inside the declared table; a non-monotonic or flat map is
                // rejected instead of being hidden by boundary clamping.
                if (i > 0) {
                    require_condition(flux_[i][j] > flux_[i - 1][j],
                                      "flux must increase strictly with current");
                }
            }
        }
        require_condition(std::abs(angles_.front()) <= 1.0e-12,
                          "angle grid must start at zero");
        const double step = kTwoPi / static_cast<double>(angles_.size());
        for (std::size_t i = 0; i < angles_.size(); ++i) {
            require_finite(angles_[i], "flux map angle");
            require_condition(std::abs(angles_[i] - i * step) <= 1.0e-9 * step,
                              "angle grid must be uniform over [0, 2*pi)");
        }
    }

    [[nodiscard]] double flux(double current, double theta) const override {
        require_current(current);
        const auto ci = current_bracket(current);
        const double wrapped = wrap_angle(theta);
        const auto ai = angle_bracket(wrapped);
        const double i0 = currents_[ci.first], i1 = currents_[ci.second];
        const double a0 = angles_[ai.first];
        const double a1 = ai.second == 0 ? kTwoPi : angles_[ai.second];
        const double ti = (current - i0) / (i1 - i0);
        const double ta = (wrapped - a0) / (a1 - a0);
        const double f00 = flux_[ci.first][ai.first];
        const double f01 = flux_[ci.first][ai.second];
        const double f10 = flux_[ci.second][ai.first];
        const double f11 = flux_[ci.second][ai.second];
        return (1 - ti) * (1 - ta) * f00 + (1 - ti) * ta * f01 +
               ti * (1 - ta) * f10 + ti * ta * f11;
    }

    [[nodiscard]] double dflux_dcurrent(double current, double theta) const override {
        require_current(current);
        const double minimum = currents_.front();
        const double maximum = currents_.back();
        const double base_delta =
            std::max(1.0e-6, 0.01 * (currents_[1] - currents_[0]));
        if (current >= maximum) {
            const double delta = std::min(base_delta, maximum - minimum);
            return (flux(maximum, theta) - flux(maximum - delta, theta)) / delta;
        }
        if (current <= minimum) {
            const double delta = std::min(base_delta, maximum - minimum);
            return (flux(minimum + delta, theta) - flux(minimum, theta)) / delta;
        }
        // Stay inside the table for boundary cells.
        const double delta = std::min({base_delta, maximum - current, current - minimum});
        if (!(delta > 0.0)) return 0.0;
        return (flux(current + delta, theta) - flux(current - delta, theta)) /
               (2.0 * delta);
    }

    [[nodiscard]] double dflux_dtheta(double current, double theta) const override {
        require_current(current);
        const double delta = 1.0e-5;
        return (flux(current, theta + delta) - flux(current, theta - delta)) /
               (2.0 * delta);
    }

    [[nodiscard]] double coenergy(double current, double theta) const override {
        require_current(current);
        if (current == 0.0) return 0.0;
        // Signed integration from zero: for an odd flux map the product of
        // negative flux and negative step keeps coenergy non-negative.
        constexpr int kSteps = 64;
        const double step = current / kSteps;
        double sum = 0.5 * flux(0.0, theta);
        for (int k = 1; k < kSteps; ++k) {
            sum += flux(k * step, theta);
        }
        sum += 0.5 * flux(current, theta);
        return sum * step;
    }

    [[nodiscard]] double torque(double current, double theta) const override {
        const double delta = 1.0e-5;
        return (coenergy(current, theta + delta) -
                coenergy(current, theta - delta)) /
               (2.0 * delta);
    }

    [[nodiscard]] const ParameterMetadata& metadata() const noexcept {
        return metadata_;
    }

    [[nodiscard]] double minimum_current() const noexcept { return currents_.front(); }
    [[nodiscard]] double maximum_current() const noexcept { return currents_.back(); }

private:
    void require_current(double current) const {
        if (!(current >= currents_.front() && current <= currents_.back())) {
            throw std::out_of_range("flux map current outside declared grid");
        }
    }

    [[nodiscard]] std::pair<std::size_t, std::size_t> current_bracket(
        double current) const {
        auto it = std::lower_bound(currents_.begin(), currents_.end(), current);
        if (it == currents_.begin()) return {0, 1};
        if (it == currents_.end()) return {currents_.size() - 2, currents_.size() - 1};
        const std::size_t upper = static_cast<std::size_t>(it - currents_.begin());
        if (*it == current) {
            if (upper + 1 < currents_.size()) return {upper, upper + 1};
            return {upper - 1, upper};
        }
        return {upper - 1, upper};
    }

    [[nodiscard]] std::pair<std::size_t, std::size_t> angle_bracket(
        double theta) const {
        const double wrapped = wrap_angle(theta);
        const double step = kTwoPi / static_cast<double>(angles_.size());
        std::size_t lower = static_cast<std::size_t>(wrapped / step);
        if (lower >= angles_.size()) lower = angles_.size() - 1;
        const std::size_t upper = (lower + 1) % angles_.size();
        return {lower, upper};
    }

    std::vector<double> currents_;
    std::vector<double> angles_;
    std::vector<std::vector<double>> flux_;
    ParameterMetadata metadata_;
};

}  // namespace controlcore::motors
