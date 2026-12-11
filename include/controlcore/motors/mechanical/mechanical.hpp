#pragma once

#include "../common/parameter_source.hpp"
#include "../common/validation.hpp"

#include <cmath>

namespace controlcore::motors {

// Common mechanical load for every motor family. Dry friction and speed-
// dependent load are regularized with tanh(omega / stiction_epsilon) so the
// model remains a smooth ODE; stiction_epsilon is a numerical parameter, not
// a physical claim. Position and external torque terms are signed.
// Side convention: load-dependent terms are expressed on the LOAD shaft and
// are reflected to the motor by 1/gear_ratio (ideal gear, power conservation);
// friction and external_torque act directly on the MOTOR shaft. The gear ratio
// is r = motor rad / load rad.
struct MechanicalParameters {
    double rotor_inertia = 0.0;              // kg m^2, motor
    double load_inertia = 0.0;               // kg m^2, load
    double gear_ratio = 1.0;                 // motor rad / load rad
    double viscous_friction = 0.0;           // N m s/rad, motor
    double dry_friction = 0.0;               // N m, motor
    double stiction_epsilon = 1.0e-3;        // rad/s
    double constant_load_torque = 0.0;       // N m, load shaft
    double linear_load_coefficient = 0.0;    // N m s/rad, load speed
    double quadratic_load_coefficient = 0.0; // N m s^2/rad^2, load speed
    double position_load_amplitude = 0.0;    // N m, load shaft
    double position_load_frequency = 1.0;    // rad/rad of load angle
    double position_load_phase = 0.0;        // rad
    double external_torque = 0.0;            // N m, motor shaft, signed
    ParameterMetadata metadata;

    void validate() const {
        require_positive(rotor_inertia, "rotor_inertia");
        require_nonnegative(load_inertia, "load_inertia");
        require_positive(gear_ratio, "gear_ratio");
        require_nonnegative(viscous_friction, "viscous_friction");
        require_nonnegative(dry_friction, "dry_friction");
        require_positive(stiction_epsilon, "stiction_epsilon");
        require_nonnegative(constant_load_torque, "constant_load_torque");
        require_nonnegative(linear_load_coefficient, "linear_load_coefficient");
        require_nonnegative(quadratic_load_coefficient,
                            "quadratic_load_coefficient");
        require_nonnegative(position_load_amplitude, "position_load_amplitude");
        require_finite(position_load_frequency, "position_load_frequency");
        require_finite(position_load_phase, "position_load_phase");
        require_finite(external_torque, "external_torque");
    }

    [[nodiscard]] double equivalent_inertia() const {
        const double reflected = load_inertia / (gear_ratio * gear_ratio);
        return rotor_inertia + reflected;
    }

    // Resisting torque referred to the motor shaft, positive opposing motion.
    // The load-side terms are computed with load speed/angle and reflected by
    // 1/gear_ratio; external_torque is already a motor-shaft torque and is not
    // reflected. A negative external_torque therefore assists motion.
    [[nodiscard]] double resisting_torque(double omega_rotor,
                                          double theta_rotor) const {
        const double omega_load = omega_rotor / gear_ratio;
        const double theta_load = theta_rotor / gear_ratio;
        const double motion = std::tanh(omega_rotor / stiction_epsilon);
        const double speed_dependent =
            constant_load_torque +
            linear_load_coefficient * std::abs(omega_load) +
            quadratic_load_coefficient * omega_load * omega_load;
        const double position_dependent =
            position_load_amplitude *
            std::sin(position_load_frequency * theta_load + position_load_phase);
        const double reflected_load =
            (speed_dependent * motion + position_dependent) / gear_ratio;
        return reflected_load + external_torque;
    }

    // Friction torque opposing motion at the motor shaft. Viscous and dry
    // terms are the same ones used by derivative(); models that inject the
    // dissipated heat into a thermal node must use this helper so the heat is
    // counted once and equals friction_torque * omega.
    [[nodiscard]] double friction_torque(double omega_rotor) const {
        return viscous_friction * omega_rotor +
               dry_friction * std::tanh(omega_rotor / stiction_epsilon);
    }

    // Dissipated friction power at the shaft. The torque opposes motion, so
    // the product is non-negative and continuous through standstill and
    // reversal; at rest it is exactly zero.
    [[nodiscard]] double friction_power(double omega_rotor) const {
        return friction_torque(omega_rotor) * omega_rotor;
    }

    void derivative(double torque_electromagnetic, double omega_rotor,
                    double theta_rotor, double& domega, double& dtheta) const {
        const double friction = friction_torque(omega_rotor);
        const double load = resisting_torque(omega_rotor, theta_rotor);
        domega = (torque_electromagnetic - load - friction) /
                 equivalent_inertia();
        dtheta = omega_rotor;
    }
};

}  // namespace controlcore::motors
