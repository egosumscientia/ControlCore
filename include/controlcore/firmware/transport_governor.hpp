#pragma once

#include <cstdint>
#include <stdexcept>

namespace controlcore::firmware {

// Link supervision shared by the ESP32/PLC firmware scan and the virtual
// platform. It owns the single rule that decides when the process image has
// gone stale: activity is refreshed by a changed command, speed reference or
// heartbeat, and an active axis whose link expires requests a safe stop.
// A latched fault is cleared only by a new command word; the axis is never
// restarted implicitly.
class TransportGovernor {
public:
    explicit TransportGovernor(std::int64_t watchdog_ns)
        : watchdog_ns_(watchdog_ns) {
        if (watchdog_ns_ <= 0) {
            throw std::invalid_argument("watchdog interval must be positive");
        }
    }

    struct Observation {
        std::int64_t now_ns = 0;
        std::uint16_t command = 0;
        std::uint16_t speed_reference = 0;
        std::uint16_t heartbeat = 0;
    };

    struct Decision {
        bool watchdog_ok = true;
        bool stop_requested = false;
    };

    // Records the incoming process image and returns true when the command
    // word changed (the only event that clears a latched watchdog).
    bool observe(const Observation& observation) {
        last_now_ns_ = observation.now_ns;
        bool command_changed = false;
        if (observation.command != last_command_) {
            last_command_ = observation.command;
            command_changed = true;
            activity_ns_ = observation.now_ns;
            has_activity_ = true;
            fault_ = false;
        }
        if (observation.speed_reference != last_speed_) {
            last_speed_ = observation.speed_reference;
            activity_ns_ = observation.now_ns;
            has_activity_ = true;
        }
        if (observation.heartbeat != last_heartbeat_) {
            last_heartbeat_ = observation.heartbeat;
            activity_ns_ = observation.now_ns;
            has_activity_ = true;
        }
        return command_changed;
    }

    // Transport-level keepalive (a valid Modbus/OPC UA/PROFINET request).
    // It refreshes liveness but does not clear a latched fault.
    void mark_activity(std::int64_t now_ns) {
        last_now_ns_ = now_ns;
        activity_ns_ = now_ns;
        has_activity_ = true;
    }

    // `axis_active` is true when the drive can move. Expiry stops evaluating.
    Decision evaluate(bool axis_active, std::int64_t now_ns) {
        last_now_ns_ = now_ns;
        if (fault_) {
            return Decision{false, false};
        }
        if (!axis_active) {
            return Decision{true, false};
        }
        if (has_activity_ && now_ns - activity_ns_ > watchdog_ns_) {
            fault_ = true;
            return Decision{false, true};
        }
        return Decision{true, false};
    }

    [[nodiscard]] bool fault() const noexcept { return fault_; }
    [[nodiscard]] std::int64_t watchdog_ns() const noexcept {
        return watchdog_ns_;
    }
    [[nodiscard]] std::int64_t last_now_ns() const noexcept {
        return last_now_ns_;
    }

private:
    std::int64_t watchdog_ns_;
    std::int64_t last_now_ns_ = 0;
    std::int64_t activity_ns_ = 0;
    std::uint16_t last_command_ = 0;
    std::uint16_t last_speed_ = 0;
    std::uint16_t last_heartbeat_ = 0;
    bool has_activity_ = false;
    bool fault_ = false;
};

}  // namespace controlcore::firmware
