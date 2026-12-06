#pragma once

#include "controlcore/drivers/common/transport.hpp"
#include "controlcore/motion/envelope.hpp"

#include <cmath>
#include <stdexcept>

namespace controlcore::motion {

enum class BrakingMode { None, Freewheel, Dynamic, Regenerative };

struct BrakingOptions {
    bool absorber_available = false;
    bool dynamic_available = true;
    bool regenerative_requested = false;
};

struct BrakingDecision {
    BrakingMode mode = BrakingMode::None;
    drivers::DriverError status = drivers::DriverError::None;
    bool requires_current_limit = false;
};

// Selects the approved braking strategy. Regenerative braking is only allowed
// with an energy absorber; without it the request is rejected with UNSUPPORTED
// and freewheel remains. This is a motion policy, not a B15 protection.
class BrakingPolicy {
public:
    explicit BrakingPolicy(EnvelopeParameters envelope)
        : envelope_(envelope) {}

    [[nodiscard]] BrakingDecision decide(double speed_rpm,
                                         double signed_duty,
                                         BrakingOptions options) const {
        BrakingDecision decision;
        const bool braking =
            (speed_rpm > 0.0 && signed_duty < 0.0) ||
            (speed_rpm < 0.0 && signed_duty > 0.0);
        if (!braking) return decision;

        if (options.regenerative_requested) {
            if (!options.absorber_available) {
                decision.mode = BrakingMode::Freewheel;
                decision.status = drivers::DriverError::Unsupported;
                return decision;
            }
            decision.mode = BrakingMode::Regenerative;
            return decision;
        }
        if (options.dynamic_available) {
            const double omega = speed_rpm / kRadToRpm;
            const double current =
                (signed_duty * envelope_.parameters().bus_voltage -
                 envelope_.parameters().back_emf_constant * omega) /
                envelope_.parameters().armature_resistance;
            decision.mode = BrakingMode::Dynamic;
            decision.requires_current_limit =
                std::abs(current) > envelope_.parameters().current_limit;
            return decision;
        }
        decision.mode = BrakingMode::Freewheel;
        return decision;
    }

private:
    MotionEnvelope envelope_;
};

}  // namespace controlcore::motion
