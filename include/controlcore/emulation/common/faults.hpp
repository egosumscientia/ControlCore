#pragma once

#include "parameters.hpp"

#include <utility>
#include <vector>

namespace controlcore::emulation {

// Physical emulation faults only. Detection and protective responses belong to
// B12/B15 and are not implemented here.
enum class EmulationFaultType {
    SensorDisconnected,
    SensorStuck,
    SensorOutOfRange,
    SensorGainError,
    SensorOffsetError,
    SensorNoise,
    EncoderDisconnected,
    EncoderStuck,
    EncoderLossOfA,
    EncoderLossOfB,
    EncoderIndexMissing,
    LoadJam,
    LoadLossOfLoad,
    LoadStuck,
    LoadOpen,
    LoadShort,
    BrakeStuckEngaged,
    BrakeStuckReleased,
    BrakeCoilOpen,
    BrakeCoilShort,
    ActuatorStuck,
    ActuatorOpen,
    ActuatorShort,
    ActuatorDegraded
};

struct FaultWindow {
    EmulationFaultType type = EmulationFaultType::SensorDisconnected;
    double start_s = 0.0;
    double duration_s = 0.0;  // <= 0 means permanent
    double magnitude = 0.0;

    [[nodiscard]] bool active_at(double time_s) const noexcept {
        if (time_s < start_s) return false;
        if (duration_s <= 0.0) return true;
        return time_s < start_s + duration_s;
    }

    void validate() const {
        require_nonnegative(start_s, "fault start");
        require_nonnegative(duration_s, "fault duration");
        require_finite(magnitude, "fault magnitude");
    }
};

class FaultSchedule {
public:
    FaultSchedule() = default;
    explicit FaultSchedule(std::vector<FaultWindow> windows)
        : windows_(std::move(windows)) {
        for (const FaultWindow& window : windows_) window.validate();
    }

    [[nodiscard]] const std::vector<FaultWindow>& windows() const noexcept {
        return windows_;
    }

    [[nodiscard]] bool active(EmulationFaultType type, double time_s,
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

}  // namespace controlcore::emulation
