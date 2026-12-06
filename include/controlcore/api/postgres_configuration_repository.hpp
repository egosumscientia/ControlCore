#pragma once

#include "controlcore/config/central.hpp"

#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace controlcore::api {

// API-owned PostgreSQL session. The production API supplies a libpq/psycopg
// implementation; the core never includes or links a database client.
class PostgresSession {
public:
    virtual ~PostgresSession() = default;
    [[nodiscard]] virtual bool ping() = 0;
    virtual bool begin() = 0;
    virtual bool execute(const std::string& sql,
                         const std::vector<std::string>& parameters) = 0;
    virtual bool commit() = 0;
    virtual void rollback() = 0;
    virtual bool query_latest_configuration(std::string& payload) = 0;
};

// P-B35-19 repository. Configuration mirrors and audit rows are written in a
// single transaction; a failed transaction leaves the controller slots as the
// authority. The degraded policy is enforced by ConfigurationManager.
class PostgresConfigurationRepository final
    : public config::CentralPersistence {
public:
    explicit PostgresConfigurationRepository(PostgresSession& session)
        : session_(session) {}

    [[nodiscard]] bool available() override { return session_.ping(); }

    bool persist_change(const config::Configuration& configuration,
                        const std::vector<config::AuditRecord>& audit) override {
        if (!session_.begin()) return false;
        const std::vector<std::string> config_parameters{
            std::to_string(configuration.version()),
            std::to_string(configuration.schema_version()),
            std::to_string(configuration.created_ns()),
            configuration.sha256(), configuration.payload()};
        bool ok = session_.execute(kInsertConfiguration, config_parameters);
        for (std::size_t i = 0; ok && i < audit.size(); ++i) {
            ok = session_.execute(kInsertAudit, audit_parameters(audit[i]));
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

    bool append_audit(const config::AuditRecord& record) override {
        if (!session_.begin()) return false;
        if (!session_.execute(kInsertAudit, audit_parameters(record))) {
            session_.rollback();
            return false;
        }
        if (!session_.commit()) {
            session_.rollback();
            return false;
        }
        return true;
    }

    bool load_latest(config::Configuration& output) override {
        std::string payload;
        if (!session_.query_latest_configuration(payload)) return false;
        const std::string frame =
            payload + "sha256=" + crypto::sha256_hex(payload) + "\n";
        std::string error;
        return config::Configuration::parse_frame(frame, output, error);
    }

    [[nodiscard]] static const char* schema_sql() noexcept { return kSchema; }

private:
    static std::string number(double value) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(17) << value;
        return out.str();
    }

    static std::vector<std::string> audit_parameters(
        const config::AuditRecord& record) {
        return {std::to_string(record.sequence),
                std::to_string(static_cast<int>(record.kind)),
                std::to_string(record.timestamp_ns),
                std::to_string(record.change_id),
                record.actor,
                std::to_string(static_cast<int>(record.role)),
                record.authorization_id,
                record.reason,
                record.parameter,
                std::to_string(static_cast<int>(record.criticality)),
                record.has_values ? "true" : "false",
                number(record.previous_value),
                number(record.new_value),
                std::to_string(record.previous_version),
                std::to_string(record.new_version),
                record.configuration_hash,
                std::to_string(static_cast<int>(record.validation)),
                std::to_string(static_cast<int>(record.application)),
                std::to_string(static_cast<int>(record.result)),
                record.rejection,
                record.previous_hash,
                record.entry_hash};
    }

    static constexpr const char* kInsertConfiguration =
        "INSERT INTO config_version "
        "(version, schema_version, created_ns, sha256, payload) "
        "VALUES ($1::bigint, $2::integer, $3::bigint, $4::char(64), "
        "$5::text) ON CONFLICT (version) DO NOTHING";

    static constexpr const char* kInsertAudit =
        "INSERT INTO config_audit "
        "(sequence, kind, occurred_ns, change_id, actor, role, "
        "authorization_id, reason, parameter, criticality, has_values, "
        "previous_value, new_value, previous_version, new_version, "
        "config_sha256, validation, application, result, rejection, "
        "previous_hash, entry_hash) VALUES "
        "($1::bigint, $2::smallint, $3::bigint, $4::bigint, $5::text, "
        "$6::smallint, $7::text, $8::text, $9::text, $10::smallint, "
        "$11::boolean, $12::double precision, $13::double precision, "
        "$14::bigint, $15::bigint, $16::char(64), $17::smallint, "
        "$18::smallint, $19::smallint, $20::text, $21::char(64), "
        "$22::char(64))";

    static constexpr const char* kSchema =
        "CREATE TABLE IF NOT EXISTS schema_migration ("
        " version integer PRIMARY KEY,"
        " applied_at timestamptz NOT NULL DEFAULT now());"
        "INSERT INTO schema_migration (version) VALUES (1)"
        " ON CONFLICT (version) DO NOTHING;"
        "CREATE TABLE IF NOT EXISTS config_version ("
        " version bigint PRIMARY KEY,"
        " schema_version integer NOT NULL,"
        " created_ns bigint NOT NULL,"
        " sha256 char(64) NOT NULL,"
        " payload text NOT NULL,"
        " recorded_at timestamptz NOT NULL DEFAULT now());"
        "CREATE TABLE IF NOT EXISTS config_audit ("
        " sequence bigint PRIMARY KEY,"
        " kind smallint NOT NULL,"
        " occurred_ns bigint NOT NULL,"
        " change_id bigint NOT NULL,"
        " actor text NOT NULL,"
        " role smallint NOT NULL,"
        " authorization_id text NOT NULL,"
        " reason text NOT NULL,"
        " parameter text NOT NULL,"
        " criticality smallint NOT NULL,"
        " has_values boolean NOT NULL,"
        " previous_value double precision NOT NULL,"
        " new_value double precision NOT NULL,"
        " previous_version bigint NOT NULL,"
        " new_version bigint NOT NULL,"
        " config_sha256 char(64) NOT NULL,"
        " validation smallint NOT NULL,"
        " application smallint NOT NULL,"
        " result smallint NOT NULL,"
        " rejection text NOT NULL,"
        " previous_hash char(64) NOT NULL,"
        " entry_hash char(64) NOT NULL,"
        " recorded_at timestamptz NOT NULL DEFAULT now());"
        "CREATE INDEX IF NOT EXISTS config_audit_time_idx"
        " ON config_audit (occurred_ns);"
        "CREATE TABLE IF NOT EXISTS event_log ("
        " id bigserial PRIMARY KEY,"
        " occurred_ns bigint NOT NULL,"
        " severity smallint NOT NULL,"
        " kind text NOT NULL,"
        " source text NOT NULL,"
        " code text NOT NULL,"
        " context text NOT NULL,"
        " correlation text NOT NULL);"
        "CREATE TABLE IF NOT EXISTS test_run ("
        " id bigserial PRIMARY KEY,"
        " started_ns bigint NOT NULL,"
        " finished_ns bigint NOT NULL,"
        " scenario text NOT NULL,"
        " configuration_sha256 char(64) NOT NULL,"
        " result text NOT NULL,"
        " evidence_sha256 char(64) NOT NULL);"
        "CREATE OR REPLACE FUNCTION controlcore_reject_audit_mutation()"
        " RETURNS trigger AS $$ BEGIN"
        " RAISE EXCEPTION 'config_audit is append-only';"
        " END; $$ LANGUAGE plpgsql;"
        "DROP TRIGGER IF EXISTS config_audit_append_only ON config_audit;"
        "CREATE TRIGGER config_audit_append_only"
        " BEFORE UPDATE OR DELETE ON config_audit"
        " FOR EACH ROW EXECUTE FUNCTION"
        " controlcore_reject_audit_mutation();";

    PostgresSession& session_;
};

}  // namespace controlcore::api
