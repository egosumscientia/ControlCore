#pragma once

#include <cmath>

namespace controlcore::motors {

[[nodiscard]] inline double copper_loss(double resistance, double current) {
    return resistance * current * current;
}

[[nodiscard]] inline double iron_loss(double hysteresis_coefficient,
                                      double eddy_coefficient,
                                      double electrical_omega) {
    const double w = std::abs(electrical_omega);
    return hysteresis_coefficient * w + eddy_coefficient * w * w;
}

[[nodiscard]] inline double mechanical_loss(double coefficient,
                                            double omega) {
    return coefficient * omega * omega;
}

}  // namespace controlcore::motors
