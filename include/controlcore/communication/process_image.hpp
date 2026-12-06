#pragma once

#include <cstdint>

namespace controlcore::communication::process_image {

// Canonical process image shared by the platform controllers, the portable
// firmware scan and the PLC SCL port. Keeping a single definition prevents the
// firmware, PLC and virtual platform from drifting apart.
namespace registers {
inline constexpr std::uint16_t kCommandWord = 0;
inline constexpr std::uint16_t kSpeedReference = 1;
inline constexpr std::uint16_t kPositionReference = 2;
inline constexpr std::uint16_t kMode = 3;
inline constexpr std::uint16_t kHeartbeat = 4;
inline constexpr std::uint16_t kStateCode = 0;
inline constexpr std::uint16_t kSpeedActual = 1;
inline constexpr std::uint16_t kCurrentActual = 2;
inline constexpr std::uint16_t kPositionActual = 3;
inline constexpr std::uint16_t kFaultFlags = 4;
inline constexpr std::uint16_t kScanCount = 5;
inline constexpr std::uint16_t kWatchdogOk = 6;
}  // namespace registers

inline constexpr std::uint16_t kCommandEnable = 0x0001;
inline constexpr std::uint16_t kCommandStart = 0x0002;
inline constexpr std::uint16_t kCommandStop = 0x0004;
inline constexpr std::uint16_t kCommandReset = 0x0008;

// Output fault flags mirroring the virtual platform image.
inline constexpr std::uint16_t kFaultProtection = 0x0001;
inline constexpr std::uint16_t kFaultProtectionLatched = 0x0002;
inline constexpr std::uint16_t kFaultFamily = 0x0004;
inline constexpr std::uint16_t kFaultState = 0x0008;
inline constexpr std::uint16_t kFaultWatchdog = 0x0010;
inline constexpr std::uint16_t kFaultInput = 0x0020;
inline constexpr std::uint16_t kFaultPersistence = 0x0040;
inline constexpr std::uint16_t kFaultLink = 0x0080;

}  // namespace controlcore::communication::process_image
