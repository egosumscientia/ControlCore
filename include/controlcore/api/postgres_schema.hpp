#pragma once

namespace controlcore::api {

// Explicit deployment baseline verified in B18. The schema carries its own
// migration version so B17/B18 can be applied idempotently.
inline constexpr const char* kPostgresServerVersion = "18.7";
inline constexpr int kPostgresSchemaVersion = 2;

[[nodiscard]] inline const char* postgres_schema_sql() noexcept {
    return R"SQL(
CREATE TABLE IF NOT EXISTS schema_migration (
    version integer PRIMARY KEY,
    applied_at timestamptz NOT NULL DEFAULT now()
);
INSERT INTO schema_migration (version) VALUES (1)
    ON CONFLICT (version) DO NOTHING;
INSERT INTO schema_migration (version) VALUES (2)
    ON CONFLICT (version) DO NOTHING;

CREATE TABLE IF NOT EXISTS config_version (
    version bigint PRIMARY KEY,
    schema_version integer NOT NULL,
    created_ns bigint NOT NULL,
    sha256 char(64) NOT NULL,
    payload text NOT NULL,
    recorded_at timestamptz NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS config_audit (
    sequence bigint PRIMARY KEY,
    kind smallint NOT NULL,
    occurred_ns bigint NOT NULL,
    change_id bigint NOT NULL,
    actor text NOT NULL,
    role smallint NOT NULL,
    authorization_id text NOT NULL,
    reason text NOT NULL,
    parameter text NOT NULL,
    criticality smallint NOT NULL,
    has_values boolean NOT NULL,
    previous_value double precision NOT NULL,
    new_value double precision NOT NULL,
    previous_version bigint NOT NULL,
    new_version bigint NOT NULL,
    config_sha256 char(64) NOT NULL,
    validation smallint NOT NULL,
    application smallint NOT NULL,
    result smallint NOT NULL,
    rejection text NOT NULL,
    previous_hash char(64) NOT NULL,
    entry_hash char(64) NOT NULL,
    recorded_at timestamptz NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS config_audit_time_idx
    ON config_audit (occurred_ns);

CREATE TABLE IF NOT EXISTS event_log (
    id bigint PRIMARY KEY,
    occurred_ns bigint NOT NULL,
    type smallint NOT NULL,
    severity smallint NOT NULL,
    source smallint NOT NULL,
    state smallint NOT NULL,
    code text NOT NULL,
    cause text NOT NULL,
    context text NOT NULL,
    correlation text NOT NULL,
    previous_hash char(64) NOT NULL,
    entry_hash char(64) NOT NULL,
    recorded_at timestamptz NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS event_log_time_idx ON event_log (occurred_ns);
CREATE INDEX IF NOT EXISTS event_log_correlation_idx
    ON event_log (correlation);

CREATE TABLE IF NOT EXISTS alarm_state (
    id text PRIMARY KEY,
    code text NOT NULL,
    severity smallint NOT NULL,
    source smallint NOT NULL,
    state smallint NOT NULL,
    activated_ns bigint NOT NULL,
    acknowledged_ns bigint NOT NULL,
    resolved_ns bigint NOT NULL,
    correlation text NOT NULL,
    updated_ns bigint NOT NULL
);

CREATE TABLE IF NOT EXISTS test_run (
    id bigserial PRIMARY KEY,
    started_ns bigint NOT NULL,
    finished_ns bigint NOT NULL,
    scenario text NOT NULL,
    configuration_sha256 char(64) NOT NULL,
    result text NOT NULL,
    evidence_sha256 char(64) NOT NULL
);

CREATE OR REPLACE FUNCTION controlcore_reject_append_only()
RETURNS trigger AS $$
BEGIN
    RAISE EXCEPTION '% is append-only', TG_TABLE_NAME;
END;
$$ LANGUAGE plpgsql;

DROP TRIGGER IF EXISTS config_audit_append_only ON config_audit;
CREATE TRIGGER config_audit_append_only
    BEFORE UPDATE OR DELETE ON config_audit
    FOR EACH ROW EXECUTE FUNCTION controlcore_reject_append_only();

DROP TRIGGER IF EXISTS event_log_append_only ON event_log;
CREATE TRIGGER event_log_append_only
    BEFORE UPDATE OR DELETE ON event_log
    FOR EACH ROW EXECUTE FUNCTION controlcore_reject_append_only();
)SQL";
}

}  // namespace controlcore::api
