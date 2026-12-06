#pragma once

#include "parameters.hpp"

#include <utility>
#include <vector>

namespace controlcore::peripherals {

// Peripheral/bus faults are physical emulation conditions. Detection and
// protective responses remain B12/B15 responsibilities.
enum class PeripheralFaultType {
    UartFraming,
    UartParity,
    UartOverrun,
    UartDisconnected,
    UartCollision,
    SpiBusy,
    SpiModeMismatch,
    SpiChipSelect,
    SpiOverrun,
    I2cNack,
    I2cBusy,
    I2cTimeout,
    GpioStuckHigh,
    GpioStuckLow,
    GpioShort,
    AdcOverrange,
    AdcOverrun,
    PwmFault,
    EncoderGlitch,
    WatchdogTimeout
};

struct FaultWindow {
    PeripheralFaultType type = PeripheralFaultType::UartFraming;
    double start_s = 0.0;
    double duration_s = 0.0;  // <= 0 means permanent
    double magnitude = 0.0;

    [[nodiscard]] bool active_at(double time_s) const noexcept {
        if (time_s < start_s) return false;
        if (duration_s <= 0.0) return true;
        return time_s < start_s + duration_s;
    }

    void validate() const {
        require_nonnegative(start_s, "peripheral fault start");
        require_nonnegative(duration_s, "peripheral fault duration");
        require_finite(magnitude, "peripheral fault magnitude");
    }
};

class FaultSchedule {
public:
    FaultSchedule() = default;
    explicit FaultSchedule(std::vector<FaultWindow> windows)
        : windows_(std::move(windows)) {
        for (const FaultWindow& window : windows_) window.validate();
    }

    [[nodiscard]] bool active(PeripheralFaultType type, double time_s,
                              double* magnitude = nullptr) const noexcept {
        for (const FaultWindow& window : windows_) {
            if (window.type == type && window.active_at(time_s)) {
                if (magnitude != nullptr) *magnitude = window.magnitude;
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] bool any_active(double time_s) const noexcept {
        for (const FaultWindow& window : windows_) {
            if (window.active_at(time_s)) return true;
        }
        return false;
    }

private:
    std::vector<FaultWindow> windows_;
};

}  // namespace controlcore::peripherals
