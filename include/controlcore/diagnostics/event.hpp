#pragma once

#include "controlcore/config/access.hpp"
#include "controlcore/crypto/sha256.hpp"
#include "controlcore/protection/limits.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::diagnostics {

using TimeNs = std::int64_t;
using protection::Severity;

inline constexpr TimeNs kOperationalRetentionNs =
    90LL * 24LL * 60LL * 60LL * 1'000'000'000LL;
inline constexpr TimeNs kFaultRetentionNs =
    365LL * 24LL * 60LL * 60LL * 1'000'000'000LL;

enum class EventType : std::uint8_t {
    StateTransition,
    Command,
    Protection,
    Fault,
    AlarmActivation,
    AlarmAcknowledged,
    AlarmResolved,
    Configuration,
    SelfTest,
    Recovery
};

enum class EventSource : std::uint8_t {
    Core,
    StateMachine,
    CommandArbiter,
    Protection,
    Configuration,
    Diagnostics
};

enum class EventState : std::uint8_t {
    Active,
    Acknowledged,
    Resolved,
    Recorded
};

struct Event {
    std::uint64_t id = 0;
    TimeNs timestamp_ns = 0;
    EventType type = EventType::SelfTest;
    Severity severity = Severity::Info;
    EventSource source = EventSource::Core;
    EventState state = EventState::Recorded;
    std::string code;
    std::string cause;
    std::string context;
    std::string correlation;
    std::string previous_hash;
    std::string entry_hash;
};

[[nodiscard]] inline std::string event_genesis_hash() {
    return crypto::sha256_hex(std::string("CONTROLCORE-EVENT-GENESIS"));
}

inline void event_field(std::ostringstream& out, const std::string& value) {
    out << value.size() << ':' << value << ';';
}

[[nodiscard]] inline std::string event_entry_hash(const Event& event) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << event.id << ';' << event.timestamp_ns << ';'
        << static_cast<int>(event.type) << ';'
        << static_cast<int>(event.severity) << ';'
        << static_cast<int>(event.source) << ';'
        << static_cast<int>(event.state) << ';';
    event_field(out, event.code);
    event_field(out, event.cause);
    event_field(out, event.context);
    event_field(out, event.correlation);
    event_field(out, event.previous_hash);
    return crypto::sha256_hex(out.str());
}

[[nodiscard]] inline bool verify_event_chain(
    const std::vector<Event>& events,
    const std::string& anchor_hash = event_genesis_hash(),
    std::uint64_t anchor_id = 0) {
    std::string previous = anchor_hash;
    std::uint64_t expected_id = anchor_id + 1;
    for (const Event& event : events) {
        if (event.id != expected_id) return false;
        if (event.previous_hash != previous) return false;
        if (event_entry_hash(event) != event.entry_hash) return false;
        previous = event.entry_hash;
        ++expected_id;
    }
    return true;
}

[[nodiscard]] inline bool retains_for_year(EventType type) noexcept {
    switch (type) {
        case EventType::Protection:
        case EventType::Fault:
        case EventType::AlarmActivation:
        case EventType::AlarmAcknowledged:
        case EventType::AlarmResolved:
        case EventType::Recovery:
            return true;
        case EventType::StateTransition:
        case EventType::Command:
        case EventType::Configuration:
        case EventType::SelfTest:
            return false;
    }
    return false;
}

[[nodiscard]] inline TimeNs retention_ns(EventType type) noexcept {
    return retains_for_year(type) ? kFaultRetentionNs
                                  : kOperationalRetentionNs;
}

struct EventQuery {
    bool authorized = false;
    std::vector<Event> events;
};

// Append-only, hash-chained diagnostic log. Operational records are retained
// for 90 days and faults, protections, alarms and recovery for one year.
class EventLog {
public:
    [[nodiscard]] Event append(Event event) {
        event.id = last_id_ + 1;
        event.previous_hash = last_hash_;
        event.entry_hash = event_entry_hash(event);
        last_id_ = event.id;
        last_hash_ = event.entry_hash;
        events_.push_back(std::move(event));
        return events_.back();
    }

    [[nodiscard]] bool verify_integrity() const {
        return verify_event_chain(events_, anchor_hash_, anchor_id_);
    }

    [[nodiscard]] std::size_t purge_expired(TimeNs now_ns) {
        std::size_t removed = 0;
        while (!events_.empty() &&
               events_.front().timestamp_ns <
                   now_ns - retention_ns(events_.front().type)) {
            anchor_hash_ = events_.front().entry_hash;
            anchor_id_ = events_.front().id;
            events_.erase(events_.begin());
            ++removed;
        }
        return removed;
    }

    [[nodiscard]] EventQuery query(
        const controlcore::config::Actor& actor, TimeNs now_ns,
        TimeNs from_ns = std::numeric_limits<TimeNs>::min(),
        TimeNs to_ns = std::numeric_limits<TimeNs>::max(),
        const std::string& correlation = {}, std::size_t limit = 0) const {
        EventQuery result;
        result.authorized =
            controlcore::config::can_read_audit(actor, now_ns);
        if (!result.authorized) return result;
        for (const Event& event : events_) {
            if (event.timestamp_ns < from_ns || event.timestamp_ns > to_ns) {
                continue;
            }
            if (!correlation.empty() && event.correlation != correlation) {
                continue;
            }
            result.events.push_back(event);
        }
        std::stable_sort(result.events.begin(), result.events.end(),
                         [](const Event& a, const Event& b) {
                             if (a.timestamp_ns != b.timestamp_ns) {
                                 return a.timestamp_ns < b.timestamp_ns;
                             }
                             return a.id < b.id;
                         });
        if (limit != 0 && result.events.size() > limit) {
            result.events.resize(limit);
        }
        return result;
    }

    [[nodiscard]] const std::vector<Event>& events() const noexcept {
        return events_;
    }
    [[nodiscard]] std::size_t size() const noexcept { return events_.size(); }
    [[nodiscard]] std::uint64_t last_id() const noexcept { return last_id_; }
    [[nodiscard]] std::string last_hash() const { return last_hash_; }
    [[nodiscard]] const std::string& anchor_hash() const noexcept {
        return anchor_hash_;
    }
    [[nodiscard]] std::uint64_t anchor_id() const noexcept { return anchor_id_; }

private:
    std::vector<Event> events_;
    std::string anchor_hash_ = event_genesis_hash();
    std::string last_hash_ = event_genesis_hash();
    std::uint64_t anchor_id_ = 0;
    std::uint64_t last_id_ = 0;
};

}  // namespace controlcore::diagnostics
