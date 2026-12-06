#pragma once

#include "controlcore/motors/common/constants.hpp"
#include "controlcore/motors/common/parameter_source.hpp"
#include "controlcore/motors/common/validation.hpp"
#include "controlcore/sim/time.hpp"

#include <cstdint>
#include <limits>

namespace controlcore::peripherals {

using ParameterSource = motors::ParameterSource;
using ParameterMetadata = motors::ParameterMetadata;
using TimeNs = sim::TimeNs;

using motors::require_condition;
using motors::require_finite;
using motors::require_positive;
using motors::require_nonnegative;

inline constexpr std::uint64_t kInfiniteHz =
    std::numeric_limits<std::uint64_t>::max();

}  // namespace controlcore::peripherals
