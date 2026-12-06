#pragma once

#include <cstdint>

namespace controlcore::sim {

// Integer nanoseconds. All scheduling and time arithmetic is integral so the
// virtual clock cannot accumulate floating-point drift.
using TimeNs = std::int64_t;

inline constexpr TimeNs kNanosecondsPerSecond = 1'000'000'000LL;
inline constexpr TimeNs kDefaultStepNs = 100'000LL;  // 100 us

[[nodiscard]] inline constexpr double to_seconds(TimeNs time_ns) noexcept {
    return static_cast<double>(time_ns) * 1.0e-9;
}

[[nodiscard]] inline constexpr bool is_aligned(TimeNs value, TimeNs step) noexcept {
    return step > 0 && value % step == 0;
}

}  // namespace controlcore::sim
