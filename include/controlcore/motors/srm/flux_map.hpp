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
// The table is interpreted under the no-remanence hypothesis psi(0, theta)=0;
// a map with a permanent-magnet bias must declare it explicitly and cannot use
// this class. Derivatives and coenergy are evaluated exactly for the bilinear
// interpolant at O(number of current intervals) cost, without quadrature error.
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

        // No-remanence invariant: psi(0, theta)=0 for every tabulated angle.
        // Without it the coenergy integral carries a bias and the torque is
        // wrong. The tolerance is relative to the largest tabulated flux and
        // only admits floating-point roundoff, not a physical remanence.
        double maximum_magnitude = 0.0;
        for (const auto& row : flux_) {
            for (double value : row) {
                maximum_magnitude = std::max(maximum_magnitude, std::abs(value));
            }
        }
        require_condition(maximum_magnitude > 0.0,
                          "flux map must contain a non-zero flux value");
        auto zero = current_bracket(0.0);
        const double zero_ti =
            (0.0 - currents_[zero.first]) /
            (currents_[zero.second] - currents_[zero.first]);
        const double zero_tolerance = 1.0e-9 * maximum_magnitude;
        for (std::size_t j = 0; j < angles_.size(); ++j) {
            const double psi_zero =
                (1.0 - zero_ti) * flux_[zero.first][j] +
                zero_ti * flux_[zero.second][j];
            require_condition(
                std::abs(psi_zero) <= zero_tolerance,
                "flux map must satisfy psi(0, theta) = 0; a remanence term "
                "requires an explicit model");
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
        const double wrapped = wrap_angle(theta);
        const auto ai = angle_bracket(wrapped);
        const auto ci = current_bracket(current);
        const double ta = angle_fraction(ai, wrapped);
        const double right = cell_dflux_dcurrent(ci, ai, ta);
        // At an interior current node the left and right cell slopes differ.
        // The symmetric average is the second-order central derivative of the
        // sampled smooth map; away from a node the cell slope is exact.
        const double span = currents_.back() - currents_.front();
        const bool at_node =
            ci.first > 0 &&
            std::abs(current - currents_[ci.first]) <= 1.0e-12 * span;
        if (!at_node) return right;
        const std::pair<std::size_t, std::size_t> left{ci.first - 1, ci.first};
        return 0.5 * (right + cell_dflux_dcurrent(left, ai, ta));
    }

    [[nodiscard]] double dflux_dtheta(double current, double theta) const override {
        require_current(current);
        const double wrapped = wrap_angle(theta);
        const auto ai = angle_bracket(wrapped);
        const auto ci = current_bracket(current);
        const double ti = current_fraction(ci, current);
        std::size_t node = 0;
        if (!angle_is_node(wrapped, node)) {
            return cell_dflux_dtheta(ci, ti, ai);
        }
        const std::size_t count = angles_.size();
        const std::pair<std::size_t, std::size_t> right{node, (node + 1) % count};
        const std::pair<std::size_t, std::size_t> left{(node + count - 1) % count,
                                                       node};
        return 0.5 * (cell_dflux_dtheta(ci, ti, right) +
                      cell_dflux_dtheta(ci, ti, left));
    }

    [[nodiscard]] double coenergy(double current, double theta) const override {
        require_current(current);
        if (current == 0.0) return 0.0;
        const double wrapped = wrap_angle(theta);
        const auto ai = angle_bracket(wrapped);
        const double ta = angle_fraction(ai, wrapped);
        // The bilinear interpolant is linear in current inside each cell, so
        // the trapezoid over the grid intervals is exact: no 64-step
        // quadrature and no truncation error from the integration itself.
        double integral = 0.0;
        double previous_current = 0.0;
        double previous_flux = 0.0;
        if (current > 0.0) {
            for (std::size_t k = 0; k < currents_.size(); ++k) {
                if (currents_[k] <= 0.0 || currents_[k] >= current) continue;
                const double value = node_flux(k, ai, ta);
                integral += trapezoid(previous_flux, value,
                                      previous_current, currents_[k]);
                previous_current = currents_[k];
                previous_flux = value;
            }
        } else {
            for (std::size_t k = currents_.size(); k-- > 0;) {
                if (currents_[k] >= 0.0 || currents_[k] <= current) continue;
                const double value = node_flux(k, ai, ta);
                integral += trapezoid(previous_flux, value,
                                      previous_current, currents_[k]);
                previous_current = currents_[k];
                previous_flux = value;
            }
        }
        integral += trapezoid(previous_flux, flux_at_angle(current, ai, ta),
                              previous_current, current);
        return integral;
    }

    [[nodiscard]] double torque(double current, double theta) const override {
        require_current(current);
        if (current == 0.0) return 0.0;
        const double wrapped = wrap_angle(theta);
        const auto ai = angle_bracket(wrapped);
        std::size_t node = 0;
        if (!angle_is_node(wrapped, node)) {
            return integrate_angle_slope(current, ai);
        }
        const std::size_t count = angles_.size();
        const std::pair<std::size_t, std::size_t> right{node, (node + 1) % count};
        const std::pair<std::size_t, std::size_t> left{(node + count - 1) % count,
                                                       node};
        return 0.5 * (integrate_angle_slope(current, right) +
                      integrate_angle_slope(current, left));
    }

    [[nodiscard]] const ParameterMetadata& metadata() const noexcept {
        return metadata_;
    }

    [[nodiscard]] double minimum_current() const noexcept { return currents_.front(); }
    [[nodiscard]] double maximum_current() const noexcept { return currents_.back(); }

private:
    [[nodiscard]] static double trapezoid(double f0, double f1,
                                          double i0, double i1) noexcept {
        return 0.5 * (f0 + f1) * (i1 - i0);
    }

    [[nodiscard]] double current_fraction(
        std::pair<std::size_t, std::size_t> ci, double current) const {
        return (current - currents_[ci.first]) /
               (currents_[ci.second] - currents_[ci.first]);
    }

    [[nodiscard]] double angle_fraction(
        std::pair<std::size_t, std::size_t> ai, double wrapped) const {
        const double a0 = angles_[ai.first];
        const double a1 = ai.second == 0 ? kTwoPi : angles_[ai.second];
        return (wrapped - a0) / (a1 - a0);
    }

    [[nodiscard]] double node_flux(std::size_t current_index,
                                   std::pair<std::size_t, std::size_t> ai,
                                   double ta) const {
        return (1.0 - ta) * flux_[current_index][ai.first] +
               ta * flux_[current_index][ai.second];
    }

    [[nodiscard]] double flux_at_angle(
        double current, std::pair<std::size_t, std::size_t> ai,
        double ta) const {
        const auto ci = current_bracket(current);
        const double ti = current_fraction(ci, current);
        return (1.0 - ti) * node_flux(ci.first, ai, ta) +
               ti * node_flux(ci.second, ai, ta);
    }

    // Exact derivative of the bilinear interpolant with respect to current.
    [[nodiscard]] double cell_dflux_dcurrent(
        std::pair<std::size_t, std::size_t> ci,
        std::pair<std::size_t, std::size_t> ai, double ta) const {
        const double delta =
            currents_[ci.second] - currents_[ci.first];
        const double lower = flux_[ci.second][ai.first] -
                             flux_[ci.first][ai.first];
        const double upper = flux_[ci.second][ai.second] -
                             flux_[ci.first][ai.second];
        return ((1.0 - ta) * lower + ta * upper) / delta;
    }

    // Exact derivative of the bilinear interpolant with respect to angle.
    [[nodiscard]] double cell_dflux_dtheta(
        std::pair<std::size_t, std::size_t> ci, double ti,
        std::pair<std::size_t, std::size_t> ai) const {
        const double a0 = angles_[ai.first];
        const double a1 = ai.second == 0 ? kTwoPi : angles_[ai.second];
        const double lower = flux_[ci.first][ai.second] - flux_[ci.first][ai.first];
        const double upper = flux_[ci.second][ai.second] - flux_[ci.second][ai.first];
        return ((1.0 - ti) * lower + ti * upper) / (a1 - a0);
    }

    // Exact integral over current of dpsi/dtheta inside one angle cell: the
    // slope is linear in current, so the trapezoid over grid intervals is
    // exact.
    [[nodiscard]] double integrate_angle_slope(
        double current, std::pair<std::size_t, std::size_t> ai) const {
        const double a0 = angles_[ai.first];
        const double a1 = ai.second == 0 ? kTwoPi : angles_[ai.second];
        const double inverse_span = 1.0 / (a1 - a0);
        const auto slope = [&](std::size_t k) {
            return (flux_[k][ai.second] - flux_[k][ai.first]) * inverse_span;
        };
        double integral = 0.0;
        double previous_current = 0.0;
        double previous_slope = 0.0;
        if (current > 0.0) {
            for (std::size_t k = 0; k < currents_.size(); ++k) {
                if (currents_[k] <= 0.0 || currents_[k] >= current) continue;
                const double value = slope(k);
                integral += trapezoid(previous_slope, value,
                                      previous_current, currents_[k]);
                previous_current = currents_[k];
                previous_slope = value;
            }
        } else {
            for (std::size_t k = currents_.size(); k-- > 0;) {
                if (currents_[k] >= 0.0 || currents_[k] <= current) continue;
                const double value = slope(k);
                integral += trapezoid(previous_slope, value,
                                      previous_current, currents_[k]);
                previous_current = currents_[k];
                previous_slope = value;
            }
        }
        const auto ci = current_bracket(current);
        const double ti = current_fraction(ci, current);
        const double endpoint = (1.0 - ti) * slope(ci.first) +
                                ti * slope(ci.second);
        integral += trapezoid(previous_slope, endpoint,
                              previous_current, current);
        return integral;
    }

    [[nodiscard]] bool angle_is_node(double wrapped,
                                     std::size_t& node) const {
        const double step = kTwoPi / static_cast<double>(angles_.size());
        const auto candidate =
            static_cast<std::size_t>(std::llround(wrapped / step));
        if (candidate >= angles_.size()) {
            if (std::abs(wrapped - kTwoPi) <= 1.0e-9 * step) {
                node = 0;
                return true;
            }
            return false;
        }
        if (std::abs(wrapped - angles_[candidate]) <= 1.0e-9 * step) {
            node = candidate;
            return true;
        }
        return false;
    }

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
