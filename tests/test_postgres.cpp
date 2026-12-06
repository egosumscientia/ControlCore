#include "controlcore/api/postgres_configuration_repository.hpp"
#include "controlcore/api/postgres_diagnostics_repository.hpp"
#include "controlcore/api/postgres_schema.hpp"
#include "support/libpq_session.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace config = controlcore::config;
namespace diagnostics = controlcore::diagnostics;
namespace api = controlcore::api;
using controlcore_test::LibpqSession;

namespace {

int g_failures = 0;
int g_checks = 0;

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

std::string scalar(LibpqSession& session, const std::string& sql) {
    std::vector<std::vector<std::string>> rows;
    if (!session.query(sql, rows) || rows.empty() || rows.front().empty()) {
        return {};
    }
    return rows.front().front();
}

diagnostics::Event make_event(diagnostics::EventType type,
                              diagnostics::TimeNs now,
                              const std::string& code,
                              const std::string& correlation) {
    diagnostics::Event event;
    event.timestamp_ns = now;
    event.type = type;
    event.severity = diagnostics::retention_ns(type) ==
                             diagnostics::kFaultRetentionNs
                         ? diagnostics::Severity::Trip
                         : diagnostics::Severity::Info;
    event.source = diagnostics::EventSource::Diagnostics;
    event.state = diagnostics::EventState::Recorded;
    event.code = code;
    event.cause = "test";
    event.context = "postgres integration";
    event.correlation = correlation;
    return event;
}

}  // namespace

int main() {
    const char* uri = std::getenv("CONTROLCORE_PG_URI");
    if (uri == nullptr) {
        std::cerr << "CONTROLCORE_PG_URI is required\n";
        return EXIT_FAILURE;
    }
    LibpqSession session(uri);
    CHECK(session.connected());
    CHECK(session.ping());
    CHECK(session.schema(api::postgres_schema_sql()));

    const std::string server_version = scalar(
        session, "SELECT current_setting('server_version')");
    CHECK(!server_version.empty());
    CHECK(server_version.rfind("18.", 0) == 0);
    CHECK(api::kPostgresSchemaVersion == 2);
    CHECK(api::kPostgresServerVersion == std::string("18.7"));

    std::vector<std::vector<std::string>> rows;
    CHECK(session.query(
        "SELECT version FROM schema_migration ORDER BY version", rows));
    CHECK(rows.size() == 2);
    if (rows.size() == 2) {
        CHECK(rows[0][0] == "1");
        CHECK(rows[1][0] == "2");
    }

    // B17: configuration and audit in one transaction.
    config::Configuration configuration =
        config::Configuration::defaults(1, 10);
    config::AuditLog audit_log;
    config::AuditRecord raw;
    raw.timestamp_ns = 10;
    raw.actor = "engineer";
    raw.role = config::Role::Admin;
    raw.authorization_id = "AUTH-1";
    raw.reason = "integration";
    raw.parameter = "speed_kp";
    raw.criticality = config::Criticality::Safety;
    raw.has_values = true;
    raw.previous_value = 0.015;
    raw.new_value = 0.02;
    raw.previous_version = 0;
    raw.new_version = 1;
    raw.configuration_hash = configuration.sha256();
    raw.validation = config::ValidationState::Passed;
    raw.application = config::ApplicationState::Verified;
    raw.result = config::AuditResult::Accepted;
    const std::vector<config::AuditRecord> prepared_audit =
        audit_log.prepare({raw});

    api::PostgresConfigurationRepository repository(session);
    CHECK(repository.available());
    CHECK(repository.persist_change(configuration, prepared_audit));
    CHECK(scalar(session, "SELECT count(*) FROM config_version") == "1");
    CHECK(scalar(session, "SELECT count(*) FROM config_audit") == "1");
    config::Configuration loaded;
    CHECK(repository.load_latest(loaded));
    CHECK(loaded.sha256() == configuration.sha256());

    config::Configuration second = configuration;
    second.set_version(2);
    CHECK(!repository.persist_change(second, prepared_audit));
    CHECK(scalar(session, "SELECT count(*) FROM config_version") == "1");

    CHECK(!session.execute(
        "UPDATE config_audit SET reason='forged'", {}));
    CHECK(!session.execute("DELETE FROM config_audit", {}));
    CHECK(scalar(session, "SELECT reason FROM config_audit") == "integration");

    // B18: append-only events and mutable alarm state.
    diagnostics::EventLog events;
    (void)events.append(make_event(diagnostics::EventType::StateTransition,
                                   100, "state_transition", "state-1"));
    (void)events.append(make_event(diagnostics::EventType::Protection, 110,
                                   "overcurrent", "protection-1"));
    (void)events.append(make_event(diagnostics::EventType::AlarmActivation,
                                   120, "overcurrent", "protection-1"));
    api::PostgresDiagnosticsRepository diagnostics_repository(session);
    CHECK(diagnostics_repository.available());
    CHECK(diagnostics_repository.append_events(events.events()));
    CHECK(scalar(session, "SELECT count(*) FROM event_log") == "3");
    CHECK(diagnostics_repository.append_events(events.events()));
    CHECK(scalar(session, "SELECT count(*) FROM event_log") == "3");
    CHECK(!session.execute("UPDATE event_log SET code='forged'", {}));
    CHECK(!session.execute("DELETE FROM event_log", {}));

    diagnostics::AlarmManager alarms(events);
    const diagnostics::Alarm* alarm = alarms.activate(
        "overcurrent", diagnostics::Severity::Trip,
        diagnostics::EventSource::Protection, "protection-1", 130);
    CHECK(alarm != nullptr);
    const std::string alarm_id = alarm->id;
    config::Actor technician;
    technician.identity = "technician";
    technician.role = config::Role::Technician;
    technician.session_expires_ns = 10'000'000'000LL;
    CHECK(alarms.acknowledge(alarm_id, technician, 140));
    CHECK(alarms.resolve(alarm_id, 150));
    CHECK(diagnostics_repository.upsert_alarms(alarms.alarms()));
    CHECK(scalar(session, "SELECT state FROM alarm_state WHERE id='" +
                              alarm_id + "'") == "2");
    CHECK(scalar(session, "SELECT acknowledged_ns FROM alarm_state WHERE id='" +
                              alarm_id + "'") == "140");
    CHECK(scalar(session, "SELECT resolved_ns FROM alarm_state WHERE id='" +
                              alarm_id + "'") == "150");

    // Unavailability, local retention and reconnection replay.
    session.disconnect();
    CHECK(!diagnostics_repository.available());
    (void)events.append(make_event(diagnostics::EventType::Recovery, 160,
                                   "recovered", "protection-1"));
    CHECK(!diagnostics_repository.append_events(events.events()));
    CHECK(session.reconnect());
    CHECK(diagnostics_repository.available());
    CHECK(diagnostics_repository.append_events(events.events()));
    CHECK(scalar(session, "SELECT count(*) FROM event_log") ==
          std::to_string(events.size()));

    std::cout << "postgres " << server_version << ": " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
