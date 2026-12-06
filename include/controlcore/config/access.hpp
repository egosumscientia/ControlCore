#pragma once

#include "controlcore/config/parameter.hpp"

#include <cstdint>
#include <limits>
#include <string>

namespace controlcore::config {

using TimeNs = std::int64_t;

// P-B35-15/16 roles. Roles are necessary but not sufficient: each change also
// requires an explicit authorization identifier and a reason.
enum class Role : std::uint8_t { None = 0, Operator = 1, Technician = 2, Admin = 3 };

struct Actor {
    std::string identity;
    Role role = Role::None;
    TimeNs session_expires_ns = std::numeric_limits<TimeNs>::max();

    [[nodiscard]] bool authenticated(TimeNs now_ns) const noexcept {
        return role != Role::None && !identity.empty() &&
               now_ns < session_expires_ns;
    }
};

[[nodiscard]] inline Role required_role(Criticality criticality) noexcept {
    switch (criticality) {
        case Criticality::Safety: return Role::Admin;
        case Criticality::Process: return Role::Technician;
        case Criticality::Tuning: return Role::Technician;
    }
    return Role::Admin;
}

[[nodiscard]] inline bool role_allows(Role actual, Role required) noexcept {
    return static_cast<std::uint8_t>(actual) >=
           static_cast<std::uint8_t>(required);
}

[[nodiscard]] inline bool can_read_audit(const Actor& actor,
                                         TimeNs now_ns) noexcept {
    return actor.authenticated(now_ns) &&
           role_allows(actor.role, Role::Technician);
}

[[nodiscard]] inline bool can_commission(const Actor& actor,
                                         TimeNs now_ns) noexcept {
    return actor.authenticated(now_ns) && role_allows(actor.role, Role::Admin);
}

}  // namespace controlcore::config
