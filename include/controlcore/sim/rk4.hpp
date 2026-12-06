#pragma once

#include "physical_model.hpp"

#include <cmath>
#include <stdexcept>
#include <vector>

namespace controlcore::sim {

// Classical fourth-order Runge-Kutta with a caller-supplied fixed step.
// Scratch vectors are reused across steps; the model owns the equations.
class Rk4Integrator {
public:
    void step(const PhysicalModel& model, double time_s, double step_s,
              const State& state, const Inputs& inputs, State& next) {
        if (!(step_s > 0.0) || !std::isfinite(step_s)) {
            throw std::invalid_argument("RK4 step must be finite and positive");
        }
        const std::size_t n = state.size();
        if (next.size() != n) {
            next.resize(n);
        }
        resize_scratch(n);

        model.derivative(time_s, state, inputs, k1_);
        ensure_size(k1_, n);

        for (std::size_t i = 0; i < n; ++i) {
            tmp_[i] = state[i] + 0.5 * step_s * k1_[i];
        }
        model.derivative(time_s + 0.5 * step_s, tmp_, inputs, k2_);
        ensure_size(k2_, n);

        for (std::size_t i = 0; i < n; ++i) {
            tmp_[i] = state[i] + 0.5 * step_s * k2_[i];
        }
        model.derivative(time_s + 0.5 * step_s, tmp_, inputs, k3_);
        ensure_size(k3_, n);

        for (std::size_t i = 0; i < n; ++i) {
            tmp_[i] = state[i] + step_s * k3_[i];
        }
        model.derivative(time_s + step_s, tmp_, inputs, k4_);
        ensure_size(k4_, n);

        for (std::size_t i = 0; i < n; ++i) {
            next[i] = state[i] + (step_s / 6.0) *
                                     (k1_[i] + 2.0 * k2_[i] + 2.0 * k3_[i] + k4_[i]);
        }
    }

private:
    static void ensure_size(const State& vector, std::size_t expected) {
        if (vector.size() != expected) {
            throw std::logic_error("model derivative() changed the state size");
        }
    }

    void resize_scratch(std::size_t n) {
        if (k1_.size() != n) {
            k1_.assign(n, 0.0);
            k2_.assign(n, 0.0);
            k3_.assign(n, 0.0);
            k4_.assign(n, 0.0);
            tmp_.assign(n, 0.0);
        }
    }

    State k1_, k2_, k3_, k4_, tmp_;
};

}  // namespace controlcore::sim
