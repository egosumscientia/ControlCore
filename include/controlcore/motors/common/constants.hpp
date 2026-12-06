#pragma once

namespace controlcore::motors {

inline constexpr double kPi = 3.141592653589793238462643383279502884;
inline constexpr double kTwoPi = 2.0 * kPi;
inline constexpr double kRadPerSecondToRpm = 60.0 / kTwoPi;
inline constexpr double kRpmToRadPerSecond = kTwoPi / 60.0;
inline constexpr double kKelvinOffset = 273.15;

}  // namespace controlcore::motors
