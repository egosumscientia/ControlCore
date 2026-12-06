#pragma once

#include "controlcore/power/common/leg.hpp"
#include "controlcore/power/common/parameters.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace controlcore::power {

// Physical fault representation only. Detection thresholds and protective
// responses are B12/B15 responsibilities.
enum class FaultType {
    OpenSwitch,
    ShortedSwitch,
    OpenDiode,
    PhaseLoss,
    BranchShort,
    PowerLoss
};

struct FaultSpec {
    FaultType type = FaultType::OpenSwitch;
    int target = 0;          // switch or phase index
    double start_s = 0.0;    // s
    double duration_s = 0.0; // s, <= 0 means permanent
    double magnitude = 0.0;  // ohm for BranchShort

    [[nodiscard]] bool active_at(double time_s) const noexcept {
        if (time_s < start_s) return false;
        if (duration_s <= 0.0) return true;
        return time_s < start_s + duration_s;
    }

    void validate() const {
        require_nonnegative(start_s, "fault start");
        require_nonnegative(duration_s, "fault duration");
        require_condition(target >= 0, "fault target must be non-negative");
        if (type == FaultType::OpenSwitch ||
            type == FaultType::ShortedSwitch ||
            type == FaultType::OpenDiode) {
            require_condition(target < 32, "switch/diode fault target range");
        }
        if (type == FaultType::PhaseLoss ||
            type == FaultType::BranchShort) {
            require_condition(target < 8, "phase fault target range");
        }
        if (type == FaultType::BranchShort) {
            require_positive(magnitude, "branch short resistance");
        }
    }
};

struct FaultState {
    std::uint32_t open_switches = 0;
    std::uint32_t shorted_switches = 0;
    std::uint32_t open_diodes = 0;
    std::uint32_t phase_loss_mask = 0;
    int branch_short_phase = -1;
    double branch_short_resistance = 0.01;  // ohm
    bool power_loss = false;

    [[nodiscard]] bool phase_lost(int phase) const noexcept {
        return (phase_loss_mask & (1u << static_cast<unsigned>(phase))) != 0u;
    }

    // leg_index identifies one half-bridge: 0 = upper/lower pair 0, 1 = pair 1,
    // and so on. Bit 2*leg_index is the upper switch, bit 2*leg_index+1 the
    // lower switch.
    [[nodiscard]] LegFaultState leg(int leg_index) const noexcept {
        const unsigned high = static_cast<unsigned>(leg_index * 2);
        const unsigned low = high + 1;
        LegFaultState result;
        result.open_high_switch =
            (open_switches & (1u << high)) != 0u;
        result.open_low_switch =
            (open_switches & (1u << low)) != 0u;
        result.shorted_high_switch =
            (shorted_switches & (1u << high)) != 0u;
        result.shorted_low_switch =
            (shorted_switches & (1u << low)) != 0u;
        result.open_high_diode =
            (open_diodes & (1u << high)) != 0u;
        result.open_low_diode =
            (open_diodes & (1u << low)) != 0u;
        return result;
    }
};

class FaultSchedule {
public:
    FaultSchedule() = default;
    explicit FaultSchedule(std::vector<FaultSpec> specs)
        : specs_(std::move(specs)) {
        for (const FaultSpec& spec : specs_) spec.validate();
    }

    [[nodiscard]] const std::vector<FaultSpec>& specs() const noexcept {
        return specs_;
    }

    [[nodiscard]] FaultState state_at(double time_s) const {
        FaultState state;
        for (const FaultSpec& spec : specs_) {
            if (!spec.active_at(time_s)) continue;
            switch (spec.type) {
                case FaultType::OpenSwitch:
                    state.open_switches |=
                        1u << static_cast<unsigned>(spec.target);
                    break;
                case FaultType::ShortedSwitch:
                    state.shorted_switches |=
                        1u << static_cast<unsigned>(spec.target);
                    break;
                case FaultType::OpenDiode:
                    state.open_diodes |=
                        1u << static_cast<unsigned>(spec.target);
                    break;
                case FaultType::PhaseLoss:
                    state.phase_loss_mask |=
                        1u << static_cast<unsigned>(spec.target);
                    break;
                case FaultType::BranchShort:
                    if (state.branch_short_phase < 0) {
                        state.branch_short_phase = spec.target;
                        state.branch_short_resistance =
                            spec.magnitude > 0.0 ? spec.magnitude : 0.01;
                    }
                    break;
                case FaultType::PowerLoss:
                    state.power_loss = true;
                    break;
            }
        }
        return state;
    }

private:
    std::vector<FaultSpec> specs_;
};

}  // namespace controlcore::power
