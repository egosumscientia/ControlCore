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

// Losses added to the thermal network must be drawn from the shaft, otherwise
// the emulated machine creates energy. These helpers return the resisting
// torque whose product with the shaft speed is exactly the heat injected.
// Windage: P = c w^2 => T = c w.
[[nodiscard]] inline double mechanical_loss_torque(double coefficient,
                                                   double omega) {
    return coefficient * omega;
}

// Iron: P = h |w_e| + e w_e^2. Dividing by the shaft speed refers the loss to
// the rotor; tanh regularizes the sign at standstill so no heat is created
// without a mechanical energy source. The caller must inject T * w, not P.
[[nodiscard]] inline double iron_loss_torque(double hysteresis_coefficient,
                                             double eddy_coefficient,
                                             double electrical_omega,
                                             double shaft_omega,
                                             double stiction_epsilon) {
    const double power = iron_loss(hysteresis_coefficient, eddy_coefficient,
                                   electrical_omega);
    const double magnitude = std::abs(shaft_omega);
    const double scale =
        magnitude > stiction_epsilon ? magnitude : stiction_epsilon;
    return power * std::tanh(shaft_omega / stiction_epsilon) / scale;
}

}  // namespace controlcore::motors
