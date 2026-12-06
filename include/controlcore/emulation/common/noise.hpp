#pragma once

#include "parameters.hpp"

#include <cmath>
#include <cstdint>

namespace controlcore::emulation {

// Smooth, seed-dependent perturbation. It is a deterministic reference signal,
// not a random measurement model: identical time and seed give identical value.
[[nodiscard]] inline double deterministic_noise(double time_s, double amplitude,
                                                double frequency_hz,
                                                std::uint64_t seed) noexcept {
    if (amplitude == 0.0) return 0.0;
    const double frequency = frequency_hz > 0.0 ? frequency_hz : 1.0;
    const double phase =
        kTwoPi * static_cast<double>(seed % 360u) / 360.0;
    return amplitude *
           (0.6 * std::sin(kTwoPi * frequency * time_s + phase) +
            0.3 * std::sin(kTwoPi * 2.7 * frequency * time_s + 1.3 * phase) +
            0.1 * std::sin(kTwoPi * 6.1 * frequency * time_s + 2.1 * phase));
}

}  // namespace controlcore::emulation
