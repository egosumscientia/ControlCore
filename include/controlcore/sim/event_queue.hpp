#pragma once

#include "time.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::sim {

class SimulationEngine;

using EventId = std::uint64_t;
using EventAction = std::function<void(SimulationEngine&)>;

// One-shot events. Deterministic order is (time, priority, insertion sequence);
// lower priority values are dispatched first. Events scheduled while an event
// is being dispatched run at the next simulation boundary.
class EventQueue {
public:
    EventId schedule(TimeNs time_ns, int priority, EventAction action) {
        if (!action) {
            throw std::invalid_argument("event action must not be empty");
        }
        const EventId id = next_id_++;
        events_.push_back(Event{time_ns, priority, next_sequence_++, id,
                                std::move(action)});
        return id;
    }

    void process_due(TimeNs now_ns, SimulationEngine& engine) {
        std::vector<Event> due;
        std::vector<Event> remaining;
        due.reserve(events_.size());
        remaining.reserve(events_.size());
        for (auto& event : events_) {
            if (event.time_ns <= now_ns) {
                due.push_back(std::move(event));
            } else {
                remaining.push_back(std::move(event));
            }
        }
        events_.swap(remaining);

        std::sort(due.begin(), due.end(), [](const Event& a, const Event& b) {
            if (a.time_ns != b.time_ns) return a.time_ns < b.time_ns;
            if (a.priority != b.priority) return a.priority < b.priority;
            return a.sequence < b.sequence;
        });
        for (auto& event : due) {
            event.action(engine);
        }
    }

    void clear() {
        events_.clear();
        next_id_ = 1;
        next_sequence_ = 0;
    }

    [[nodiscard]] bool empty() const noexcept { return events_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return events_.size(); }

private:
    struct Event {
        TimeNs time_ns;
        int priority;
        std::uint64_t sequence;
        EventId id;
        EventAction action;
    };

    std::vector<Event> events_;
    EventId next_id_ = 1;
    std::uint64_t next_sequence_ = 0;
};

}  // namespace controlcore::sim
