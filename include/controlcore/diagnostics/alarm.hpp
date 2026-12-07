#pragma once

#include "controlcore/config/access.hpp"
#include "controlcore/diagnostics/event.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace controlcore::diagnostics {

enum class AlarmState : std::uint8_t { Active, Acknowledged, Resolved };

struct Alarm {
    std::string id;
    std::string code;
    Severity severity = Severity::Warning;
    EventSource source = EventSource::Protection;
    AlarmState state = AlarmState::Active;
    TimeNs activated_ns = 0;
    TimeNs acknowledged_ns = 0;
    TimeNs resolved_ns = 0;
    std::string correlation;
};

[[nodiscard]] inline bool is_active(const Alarm& alarm) noexcept {
    return alarm.state != AlarmState::Resolved;
}

// Alarm lifecycle. Acknowledgment is a diagnostic/operator action only: this
// class has no access to protection, enablement or state-machine controls, so
// it cannot clear a B15 latch or re-enable power.
class AlarmManager {
public:
    explicit AlarmManager(EventLog& log) : log_(log) {}

    [[nodiscard]] const Alarm* activate(
        const std::string& code, Severity severity, EventSource source,
        const std::string& correlation, TimeNs now_ns,
        const std::string& cause = "activation") {
        for (const Alarm& alarm : alarms_) {
            if (alarm.code == code && alarm.correlation == correlation &&
                is_active(alarm)) {
                return &alarm;
            }
        }
        Alarm alarm;
        alarm.id = "alarm-" + std::to_string(next_id_++);
        alarm.code = code;
        alarm.severity = severity;
        alarm.source = source;
        alarm.state = AlarmState::Active;
        alarm.activated_ns = now_ns;
        alarm.correlation = correlation;
        alarms_.push_back(alarm);
        ++revision_;

        Event event;
        event.timestamp_ns = now_ns;
        event.type = EventType::AlarmActivation;
        event.severity = severity;
        event.source = source;
        event.state = EventState::Active;
        event.code = code;
        event.cause = cause;
        event.context = "alarm=" + alarm.id;
        event.correlation = correlation;
        (void)log_.append(std::move(event));
        return &alarms_.back();
    }

    bool acknowledge(const std::string& id,
                     const controlcore::config::Actor& actor,
                     TimeNs now_ns) {
        if (!actor.authenticated(now_ns)) return false;
        Alarm* alarm = find(id);
        if (alarm == nullptr || alarm->state != AlarmState::Active) {
            return false;
        }
        alarm->state = AlarmState::Acknowledged;
        alarm->acknowledged_ns = now_ns;
        ++revision_;

        Event event;
        event.timestamp_ns = now_ns;
        event.type = EventType::AlarmAcknowledged;
        event.severity = alarm->severity;
        event.source = alarm->source;
        event.state = EventState::Acknowledged;
        event.code = alarm->code;
        event.cause = "operator acknowledgment";
        event.context = "alarm=" + alarm->id + ";actor=" + actor.identity;
        event.correlation = alarm->correlation;
        (void)log_.append(std::move(event));
        return true;
    }

    bool resolve(const std::string& id, TimeNs now_ns,
                 const std::string& cause = "condition cleared") {
        Alarm* alarm = find(id);
        if (alarm == nullptr || alarm->state == AlarmState::Resolved) {
            return false;
        }
        alarm->state = AlarmState::Resolved;
        alarm->resolved_ns = now_ns;
        ++revision_;
        Event event;
        event.timestamp_ns = now_ns;
        event.type = EventType::AlarmResolved;
        event.severity = alarm->severity;
        event.source = alarm->source;
        event.state = EventState::Resolved;
        event.code = alarm->code;
        event.cause = cause;
        event.context = "alarm=" + alarm->id;
        event.correlation = alarm->correlation;
        (void)log_.append(std::move(event));
        return true;
    }

    [[nodiscard]] std::size_t resolve_code(const std::string& code,
                                           TimeNs now_ns,
                                           const std::string& cause =
                                               "condition cleared") {
        std::size_t count = 0;
        for (Alarm& alarm : alarms_) {
            if (alarm.code == code && is_active(alarm)) {
                (void)resolve(alarm.id, now_ns, cause);
                ++count;
            }
        }
        return count;
    }

    [[nodiscard]] Alarm* find(const std::string& id) {
        for (Alarm& alarm : alarms_) {
            if (alarm.id == id) return &alarm;
        }
        return nullptr;
    }
    [[nodiscard]] const Alarm* find(const std::string& id) const {
        for (const Alarm& alarm : alarms_) {
            if (alarm.id == id) return &alarm;
        }
        return nullptr;
    }
    [[nodiscard]] const std::vector<Alarm>& alarms() const noexcept {
        return alarms_;
    }
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_; }
    [[nodiscard]] std::size_t active_count() const noexcept {
        std::size_t count = 0;
        for (const Alarm& alarm : alarms_) {
            if (is_active(alarm)) ++count;
        }
        return count;
    }

private:
    EventLog& log_;
    std::vector<Alarm> alarms_;
    std::uint64_t next_id_ = 1;
    std::uint64_t revision_ = 0;
};

}  // namespace controlcore::diagnostics
