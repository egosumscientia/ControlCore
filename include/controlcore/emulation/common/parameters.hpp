#pragma once

#include "controlcore/motors/common/constants.hpp"
#include "controlcore/motors/common/parameter_source.hpp"
#include "controlcore/motors/common/validation.hpp"

#include <limits>

namespace controlcore::emulation {

using ParameterSource = motors::ParameterSource;
using ParameterMetadata = motors::ParameterMetadata;

using motors::require_condition;
using motors::require_finite;
using motors::require_positive;
using motors::require_nonnegative;
using motors::require_size;

using motors::kPi;
using motors::kTwoPi;

inline constexpr double kInfinite = std::numeric_limits<double>::infinity();

[[nodiscard]] inline double sign_of(double value) noexcept {
    return value > 0.0 ? 1.0 : (value < 0.0 ? -1.0 : 0.0);
}

}  // namespace controlcore::emulation
