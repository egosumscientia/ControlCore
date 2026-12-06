#pragma once

#include "controlcore/motors/common/constants.hpp"
#include "controlcore/motors/common/parameter_source.hpp"
#include "controlcore/motors/common/validation.hpp"

#include <limits>

namespace controlcore::power {

// B8 reuses the provenance and validation vocabulary already approved for the
// B7 motor library. No second, divergent definition is introduced.
using ParameterSource = motors::ParameterSource;
using ParameterMetadata = motors::ParameterMetadata;
using motors::to_string;

using motors::require_condition;
using motors::require_finite;
using motors::require_positive;
using motors::require_nonnegative;
using motors::require_size;

using motors::kPi;
using motors::kTwoPi;

inline constexpr double kInfiniteCurrent = std::numeric_limits<double>::infinity();

// Positive, negative or zero. Avoids implementation-defined sign behaviour and
// keeps the sign convention explicit at every call site.
[[nodiscard]] inline double sign_of(double value) noexcept {
    return value > 0.0 ? 1.0 : (value < 0.0 ? -1.0 : 0.0);
}

}  // namespace controlcore::power
