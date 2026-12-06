#pragma once

#include "controlcore/diagnostics/alarm.hpp"

#include <cstddef>
#include <vector>

namespace controlcore::diagnostics {

// API-owned event/alarm persistence boundary. The core records locally and
// mirrors asynchronously; unavailability never blocks control or the local log.
class DiagnosticsPersistence {
public:
    virtual ~DiagnosticsPersistence() = default;
    [[nodiscard]] virtual bool available() = 0;
    virtual bool append_events(const std::vector<Event>& events) = 0;
    virtual bool upsert_alarms(const std::vector<Alarm>& alarms) = 0;
};

class MemoryDiagnosticsPersistence final : public DiagnosticsPersistence {
public:
    [[nodiscard]] bool available() override { return available_; }

    bool append_events(const std::vector<Event>& events) override {
        if (!available_ || fail_events) return false;
        for (const Event& event : events) {
            events_.push_back(event);
        }
        return true;
    }

    bool upsert_alarms(const std::vector<Alarm>& alarms) override {
        if (!available_ || fail_alarms) return false;
        alarms_ = alarms;
        return true;
    }

    [[nodiscard]] const std::vector<Event>& events() const noexcept {
        return events_;
    }
    [[nodiscard]] const std::vector<Alarm>& alarms() const noexcept {
        return alarms_;
    }

    bool available_ = true;
    bool fail_events = false;
    bool fail_alarms = false;

private:
    std::vector<Event> events_;
    std::vector<Alarm> alarms_;
};

}  // namespace controlcore::diagnostics
