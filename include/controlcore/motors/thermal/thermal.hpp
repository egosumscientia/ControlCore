#pragma once

#include "../common/parameter_source.hpp"
#include "../common/validation.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace controlcore::motors {

// Lumped thermal network. Node i: C_i dT_i/dt = loss_i
// + sum_j G_ij (T_j - T_i) + G_amb_i (T_amb - T_i).
struct ThermalParameters {
    std::vector<double> capacity;              // J/K
    std::vector<double> initial_temperature;   // K
    double ambient_temperature = 293.15;       // K
    std::vector<double> ambient_conductance;   // W/K
    std::vector<std::vector<double>> conductance;  // W/K, symmetric, zero diagonal
    ParameterMetadata metadata;

    [[nodiscard]] std::size_t size() const { return capacity.size(); }

    void validate() const {
        const std::size_t n = capacity.size();
        require_condition(n > 0, "thermal network needs at least one node");
        require_size(initial_temperature.size(), n, "initial_temperature");
        require_size(ambient_conductance.size(), n, "ambient_conductance");
        require_size(conductance.size(), n, "conductance rows");
        require_finite(ambient_temperature, "ambient_temperature");
        for (std::size_t i = 0; i < n; ++i) {
            require_positive(capacity[i], "thermal capacity");
            require_finite(initial_temperature[i], "initial temperature");
            require_nonnegative(ambient_conductance[i], "ambient conductance");
            require_size(conductance[i].size(), n, "conductance columns");
            require_condition(conductance[i][i] == 0.0,
                              "thermal conductance diagonal must be zero");
            for (std::size_t j = 0; j < n; ++j) {
                require_nonnegative(conductance[i][j], "thermal conductance");
                const double scale =
                    std::max(1.0, std::max(std::abs(conductance[i][j]),
                                           std::abs(conductance[j][i])));
                require_condition(
                    std::abs(conductance[i][j] - conductance[j][i]) <=
                        1.0e-12 * scale,
                    "thermal conductance matrix must be symmetric");
            }
        }
    }

    void derivative(const double* temperature, const double* losses,
                    double* derivative) const {
        const std::size_t n = capacity.size();
        for (std::size_t i = 0; i < n; ++i) {
            double net = losses[i] + ambient_conductance[i] *
                                        (ambient_temperature - temperature[i]);
            for (std::size_t j = 0; j < n; ++j) {
                net += conductance[i][j] * (temperature[j] - temperature[i]);
            }
            derivative[i] = net / capacity[i];
        }
    }

    [[nodiscard]] static ThermalParameters two_node(
        double winding_capacity, double frame_capacity,
        double winding_frame_conductance, double frame_ambient_conductance,
        double ambient_temperature = 293.15) {
        ThermalParameters thermal;
        thermal.capacity = {winding_capacity, frame_capacity};
        thermal.initial_temperature = {ambient_temperature, ambient_temperature};
        thermal.ambient_temperature = ambient_temperature;
        thermal.ambient_conductance = {0.0, frame_ambient_conductance};
        thermal.conductance = {{0.0, winding_frame_conductance},
                               {winding_frame_conductance, 0.0}};
        return thermal;
    }

    [[nodiscard]] static ThermalParameters three_node(
        double stator_capacity, double rotor_capacity, double frame_capacity,
        double stator_rotor, double stator_frame, double rotor_frame,
        double frame_ambient_conductance,
        double ambient_temperature = 293.15) {
        ThermalParameters thermal;
        thermal.capacity = {stator_capacity, rotor_capacity, frame_capacity};
        thermal.initial_temperature = {ambient_temperature, ambient_temperature,
                                       ambient_temperature};
        thermal.ambient_temperature = ambient_temperature;
        thermal.ambient_conductance = {0.0, 0.0, frame_ambient_conductance};
        thermal.conductance = {{0.0, stator_rotor, stator_frame},
                               {stator_rotor, 0.0, rotor_frame},
                               {stator_frame, rotor_frame, 0.0}};
        return thermal;
    }
};

[[nodiscard]] inline double temperature_factor(double temperature,
                                               double reference_temperature,
                                               double coefficient) {
    return 1.0 + coefficient * (temperature - reference_temperature);
}

}  // namespace controlcore::motors
