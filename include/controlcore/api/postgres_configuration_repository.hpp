#pragma once

#include "controlcore/api/postgres_schema.hpp"
#include "controlcore/api/postgres_session.hpp"
#include "controlcore/config/central.hpp"

#include <cstdint>
#include <iomanip>
#include <locale>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

namespace controlcore::api {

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

    [[nodiscard]] static const char* schema_sql() noexcept {
        return postgres_schema_sql();
    }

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

    PostgresSession& session_;
};

}  // namespace controlcore::api
