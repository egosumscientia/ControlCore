#pragma once

#include "controlcore/api/postgres_session.hpp"
#include "controlcore/api/postgres_schema.hpp"
#include "controlcore/diagnostics/persistence.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace controlcore::api {

// API-owned B18 persistence. Events are append-only and replay-safe by id;
// alarm state is upserted so acknowledgment and resolution survive reconnects.
class PostgresDiagnosticsRepository final
    : public diagnostics::DiagnosticsPersistence {
public:
    explicit PostgresDiagnosticsRepository(PostgresSession& session)
        : session_(session) {}

    [[nodiscard]] bool available() override { return session_.ping(); }

    bool append_events(const std::vector<diagnostics::Event>& events) override {
        if (!session_.begin()) return false;
        bool ok = true;
        for (const diagnostics::Event& event : events) {
            ok = session_.execute(kInsertEvent, event_parameters(event));
            if (!ok) break;
        }
        if (!ok) {
            session_.rollback();
            return false;
        }
        if (!session_.commit()) {
            session_.rollback();
            return false;
        }
        return true;
    }

    bool upsert_alarms(const std::vector<diagnostics::Alarm>& alarms) override {
        if (!session_.begin()) return false;
        bool ok = true;
        for (const diagnostics::Alarm& alarm : alarms) {
            ok = session_.execute(kUpsertAlarm, alarm_parameters(alarm));
            if (!ok) break;
        }
        if (!ok) {
            session_.rollback();
            return false;
        }
        if (!session_.commit()) {
            session_.rollback();
            return false;
        }
        return true;
    }

    [[nodiscard]] static const char* schema_sql() noexcept {
        return postgres_schema_sql();
    }

private:
    static std::vector<std::string> event_parameters(
        const diagnostics::Event& event) {
        return {std::to_string(event.id),
                std::to_string(event.timestamp_ns),
                std::to_string(static_cast<int>(event.type)),
                std::to_string(static_cast<int>(event.severity)),
                std::to_string(static_cast<int>(event.source)),
                std::to_string(static_cast<int>(event.state)),
                event.code,
                event.cause,
                event.context,
                event.correlation,
                event.previous_hash,
                event.entry_hash};
    }

    static std::vector<std::string> alarm_parameters(
        const diagnostics::Alarm& alarm) {
        const diagnostics::TimeNs updated =
            alarm.resolved_ns != 0
                ? alarm.resolved_ns
                : (alarm.acknowledged_ns != 0 ? alarm.acknowledged_ns
                                              : alarm.activated_ns);
        return {alarm.id,
                alarm.code,
                std::to_string(static_cast<int>(alarm.severity)),
                std::to_string(static_cast<int>(alarm.source)),
                std::to_string(static_cast<int>(alarm.state)),
                std::to_string(alarm.activated_ns),
                std::to_string(alarm.acknowledged_ns),
                std::to_string(alarm.resolved_ns),
                alarm.correlation,
                std::to_string(updated)};
    }

    static constexpr const char* kInsertEvent =
        "INSERT INTO event_log "
        "(id, occurred_ns, type, severity, source, state, code, cause, "
        "context, correlation, previous_hash, entry_hash) VALUES "
        "($1::bigint, $2::bigint, $3::smallint, $4::smallint, $5::smallint, "
        "$6::smallint, $7::text, $8::text, $9::text, $10::text, "
        "$11::char(64), $12::char(64)) ON CONFLICT (id) DO NOTHING";

    static constexpr const char* kUpsertAlarm =
        "INSERT INTO alarm_state "
        "(id, code, severity, source, state, activated_ns, acknowledged_ns, "
        "resolved_ns, correlation, updated_ns) VALUES "
        "($1::text, $2::text, $3::smallint, $4::smallint, $5::smallint, "
        "$6::bigint, $7::bigint, $8::bigint, $9::text, $10::bigint) "
        "ON CONFLICT (id) DO UPDATE SET code=EXCLUDED.code, "
        "severity=EXCLUDED.severity, source=EXCLUDED.source, "
        "state=EXCLUDED.state, activated_ns=EXCLUDED.activated_ns, "
        "acknowledged_ns=EXCLUDED.acknowledged_ns, "
        "resolved_ns=EXCLUDED.resolved_ns, "
        "correlation=EXCLUDED.correlation, updated_ns=EXCLUDED.updated_ns";

    PostgresSession& session_;
};

}  // namespace controlcore::api
