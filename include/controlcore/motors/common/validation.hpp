#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace controlcore::motors {

inline void require_condition(bool condition, const std::string& message) {
    if (!condition) throw std::invalid_argument(message);
}

inline void require_finite(double value, const std::string& name) {
    require_condition(std::isfinite(value), name + " must be finite");
}

inline void require_positive(double value, const std::string& name) {
    require_finite(value, name);
    require_condition(value > 0.0, name + " must be positive");
}

inline void require_nonnegative(double value, const std::string& name) {
    require_finite(value, name);
    require_condition(value >= 0.0, name + " must be non-negative");
}

inline void require_size(std::size_t actual, std::size_t expected,
                         const std::string& name) {
    require_condition(actual == expected,
                      name + " has an unexpected number of elements");
}

}  // namespace controlcore::motors
