#pragma once

#include "constants.hpp"

#include <cmath>
#include <cstddef>

namespace controlcore::motors {

// Amplitude-invariant Clarke transform: phase peak equals dq peak.
struct Dq {
    double d = 0.0;
    double q = 0.0;
};

[[nodiscard]] inline Dq abc_to_dq(double a, double b, double c, double theta) {
    const double d = (2.0 / 3.0) *
        (a * std::cos(theta) + b * std::cos(theta - kTwoPi / 3.0) +
         c * std::cos(theta + kTwoPi / 3.0));
    const double q = -(2.0 / 3.0) *
        (a * std::sin(theta) + b * std::sin(theta - kTwoPi / 3.0) +
         c * std::sin(theta + kTwoPi / 3.0));
    return {d, q};
}

inline void dq_to_abc(double d, double q, double theta,
                      double& a, double& b, double& c) {
    a = d * std::cos(theta) - q * std::sin(theta);
    b = d * std::cos(theta - kTwoPi / 3.0) - q * std::sin(theta - kTwoPi / 3.0);
    c = d * std::cos(theta + kTwoPi / 3.0) - q * std::sin(theta + kTwoPi / 3.0);
}

[[nodiscard]] inline double wrap_angle(double angle) {
    angle = std::fmod(angle, kTwoPi);
    if (angle < 0.0) angle += kTwoPi;
    return angle;
}

// Normalized trapezoidal back-EMF shape with 120 electrical degrees of flat
// top and 60 degrees of linear transition. The sum of the three phases is zero.
[[nodiscard]] inline double trapezoid_wave(double theta) {
    const double x = wrap_angle(theta) / kTwoPi;  // [0, 1)
    if (x < 1.0 / 6.0) return x * 6.0;
    if (x < 0.5) return 1.0;
    if (x < 2.0 / 3.0) return 1.0 - (x - 0.5) * 6.0;
    if (x < 5.0 / 6.0) return -1.0;
    return -1.0 + (x - 5.0 / 6.0) * 6.0;
}

inline void bldc_waveforms(double theta_e, double& fa, double& fb,
                           double& fc) {
    const double a = trapezoid_wave(theta_e);
    const double b = trapezoid_wave(theta_e - kTwoPi / 3.0);
    const double c = trapezoid_wave(theta_e + kTwoPi / 3.0);
    // Remove the zero-sequence component so the star-connected phase EMFs
    // sum to zero at every rotor angle.
    const double common = (a + b + c) / 3.0;
    fa = a - common;
    fb = b - common;
    fc = c - common;
}

}  // namespace controlcore::motors
