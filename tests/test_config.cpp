#include "controlcore/api/postgres_configuration_repository.hpp"
#include "controlcore/config/audit.hpp"
#include "controlcore/config/central.hpp"
#include "controlcore/config/configuration.hpp"
#include "controlcore/config/manager.hpp"
#include "controlcore/config/storage.hpp"
#include "controlcore/integration/configuration_task.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace config = controlcore::config;
namespace state = controlcore::state;
namespace integration = controlcore::integration;
namespace motion = controlcore::motion;
namespace protection = controlcore::protection;
namespace hal = controlcore::hal;
namespace drivers = controlcore::drivers;
namespace api = controlcore::api;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase {
    std::string name;
    std::function<void()> fn;
};
std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}
struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                          \
    void name();                                                            \
    static Registrar registrar_##name(#name, name);                         \
    void name()

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

constexpr config::TimeNs kSecond = 1'000'000'000LL;

config::Configuration base_configuration(std::uint64_t version = 1,
                                         config::TimeNs created = 0) {
    config::Configuration configuration =
        config::Configuration::defaults(version, created);
    return configuration;
}

config::Actor actor(config::Role role, std::string identity = "user",
                    config::TimeNs expires = std::numeric_limits<config::TimeNs>::max()) {
    config::Actor result;
    result.identity = std::move(identity);
    result.role = role;
    result.session_expires_ns = expires;
    return result;
}

class FakeTarget final : public config::RuntimeConfigurationTarget {
public:
    [[nodiscard]] state::State state() const override { return current_state; }
    bool apply(const config::Configuration& configuration) override {
        ++apply_count;
        if (!apply_ok) return false;
        applied = configuration;
        return true;
    }
    bool verify(const config::Configuration& configuration) override {
        if (!verify_ok) return false;
        return configuration.sha256() == applied.sha256();
    }
    void set_configuration_valid(bool value) override { valid = value; }

    state::State current_state = state::State::Disabled;
    bool apply_ok = true;
    bool verify_ok = true;
    bool valid = false;
    int apply_count = 0;
    config::Configuration applied;
};

class FakeSession final : public api::PostgresSession {
public:
    [[nodiscard]] bool ping() override { return ping_ok; }
    bool begin() override { return begin_ok; }
    bool execute(const std::string& sql,
                 const std::vector<std::string>& parameters) override {
        sql_log.push_back(sql);
        last_parameters = parameters;
        return execute_ok;
    }
    bool commit() override {
        ++commits;
        return commit_ok;
    }
    void rollback() override { ++rollbacks; }
    bool query_latest_configuration(std::string& payload) override {
        payload = latest;
        return !latest.empty();
    }

    bool ping_ok = true;
    bool begin_ok = true;
    bool execute_ok = true;
    bool commit_ok = true;
    int commits = 0;
    int rollbacks = 0;
    std::string latest;
    std::vector<std::string> sql_log;
    std::vector<std::string> last_parameters;
};

// Minimal HAL doubles for the B13-B16 integration test.
class FakePwm final : public drivers::PwmOutput {
public:
    drivers::DriverError set_duty_permille(std::uint16_t duty) override {
        duty_permille = duty;
        return drivers::DriverError::None;
    }
    drivers::DriverError set_enabled(bool value) override {
        enabled = value;
        return drivers::DriverError::None;
    }
    [[nodiscard]] drivers::DriverError status() const override {
        return drivers::DriverError::None;
    }
    std::uint16_t duty_permille = 500;
    bool enabled = false;
};

class FakeLine final : public drivers::DigitalLine {
public:
    explicit FakeLine(bool initial) : value(initial) {}
    drivers::DriverError write(bool high) override {
        value = high;
        return drivers::DriverError::None;
    }
    drivers::DriverError read(bool& high) override {
        high = value;
        return drivers::DriverError::None;
    }
    bool value;
};

class FakeActuation final : public hal::Actuation {
public:
    FakeActuation() : enable(false), fault(false) {}
    drivers::PwmOutput& pwm() override { return pwm_output; }
    drivers::DigitalLine& enable_line() override { return enable; }
    drivers::DigitalLine& fault_line() override { return fault; }
    FakePwm pwm_output;
    FakeLine enable;
    FakeLine fault;
};

class FakeAnalog final : public hal::AnalogInput {
public:
    drivers::DriverError start_conversion(int) override {
        return drivers::DriverError::None;
    }
    drivers::DriverError read(int channel, hal::AnalogSample& sample) override {
        sample = hal::AnalogSample{};
        sample.valid = true;
        switch (channel) {
            case 0: sample.voltage = 24.0; break;
            case 1: sample.voltage = 2.0; break;
            case 2: sample.voltage = 25.0; break;
            case 3: sample.voltage = 35.0; break;
            default: sample.valid = false; break;
        }
        return drivers::DriverError::None;
    }
};

class FakeEncoder final : public hal::EncoderInput {
public:
    drivers::DriverError read(hal::EncoderSample& sample) override {
        sample = hal::EncoderSample{};
        sample.count = count;
        sample.delta = count - last_count;
        last_count = count;
        sample.direction = sample.delta > 0 ? 1 : (sample.delta < 0 ? -1 : 0);
        sample.valid = true;
        return drivers::DriverError::None;
    }
    void advance(double dt_s) {
        time_s += dt_s;
        count = static_cast<std::int32_t>(
            std::llround(20.0 / 60.0 * 4000.0 * time_s));
    }
    double time_s = 0.0;
    std::int32_t count = 0;
    std::int32_t last_count = 0;
};

integration::SupervisionSensorConfig sensor_config() {
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;
    return sensors;
}

protection::SensorHealthConfig health_config() {
    protection::SensorHealthConfig health;
    health.enable_current_coherence = false;
    return health;
}

struct ControlRig {
    ControlRig()
        : task(encoder, actuation, analog, motion::SpeedLoopConfig{},
               motion::MtConfig{}, {}, sensor_config(), health_config(), {},
               1'000'000) {}

    void step(int milliseconds) {
        for (int i = 0; i < milliseconds; ++i) {
            encoder.advance(0.001);
            now += 1'000'000;
            (void)task.update(now);
        }
    }

    state::CommandOutcome submit(state::CommandType type,
                                 std::uint32_t sequence,
                                 double reference_rpm = 0.0) {
        state::Command command;
        command.type = type;
        command.source = state::CommandSource::Local;
        command.authorized = true;
        command.sequence = sequence;
        command.timestamp_ns = now;
        command.reference_rpm = reference_rpm;
        return task.submit_command(command, now);
    }

    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    integration::ControlTask task;
    state::TimeNs now = 0;
};

config::ChangeRequest change_request(config::ParameterId parameter,
                                     double value, config::Role role,
                                     state::State current_state,
                                     config::TimeNs now,
                                     bool operational = false) {
    config::ChangeRequest request;
    request.actor = actor(role);
    request.reason = "engineering change";
    request.authorization_id = "AUTH-1";
    request.authorized = true;
    request.operational_authorization = operational;
    request.updates.push_back({parameter, value});
    request.current_state = current_state;
    request.now_ns = now;
    return request;
}

// Seeds a valid version-1 configuration and loads it into the manager.
struct ManagerRig {
    ManagerRig(bool seed = true, bool use_target = true) {
        if (seed) {
            const auto commit = store.commit(base_configuration());
            (void)commit;
        }
        if (use_target) target = std::make_unique<FakeTarget>();
        manager = std::make_unique<config::ConfigurationManager>(
            store, audit, central, target.get());
    }

    config::MemoryNvStorage storage;
    config::DualSlotStore store{storage};
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    std::unique_ptr<FakeTarget> target;
    std::unique_ptr<config::ConfigurationManager> manager;
};

}  // namespace

TEST(configuration_roundtrip_and_integrity) {
    config::Configuration configuration = base_configuration(7, 123);
    CHECK(configuration.validate().valid());
    CHECK(configuration.version() == 7);
    CHECK(std::abs(configuration.value(config::ParameterId::SpeedKp) - 0.015) <
          1e-12);
    const std::string frame = configuration.frame();
    CHECK(frame.find("CCCFG1") != std::string::npos);
    config::Configuration parsed;
    std::string error;
    CHECK(config::Configuration::parse_frame(frame, parsed, error));
    CHECK(parsed.version() == 7);
    CHECK(parsed.created_ns() == 123);
    CHECK(parsed.same_values(configuration));
    CHECK(parsed.sha256() == configuration.sha256());

    std::string tampered = frame;
    const std::size_t position = tampered.find("speed_kp=");
    CHECK(position != std::string::npos);
    tampered[position + 9] = tampered[position + 9] == '0' ? '1' : '0';
    CHECK(!config::Configuration::parse_frame(tampered, parsed, error));
    CHECK(error == "sha256 mismatch");
}

TEST(configuration_validation_rejects_ranges_and_cross_fields) {
    config::Configuration configuration = base_configuration();
    configuration.set(config::ParameterId::OcPreventiveA, 9.0);
    const config::ValidationResult crossed = configuration.validate();
    CHECK(!crossed.valid());
    CHECK(crossed.count() >= 1);

    configuration = base_configuration();
    configuration.set(config::ParameterId::SpeedKp, 2.0);
    const config::ValidationResult range = configuration.validate();
    CHECK(!range.valid());

    configuration = base_configuration();
    configuration.set(config::ParameterId::MotorWarningC, 120.0);
    CHECK(!configuration.validate().valid());

    configuration = base_configuration();
    configuration.set(config::ParameterId::FilterCutoffHz, 600.0);
    CHECK(!configuration.validate().valid());
}

TEST(dual_slot_commits_and_recovers_last_valid_configuration) {
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    const auto first = store.commit(base_configuration(1, 0));
    CHECK(first.success);
    CHECK(first.slot == config::Slot::A);

    config::Configuration second = base_configuration(2, 10);
    second.set(config::ParameterId::OcPreventiveA, 6.0);
    const auto committed = store.commit(second);
    CHECK(committed.success);
    CHECK(committed.slot == config::Slot::B);
    config::LoadResult loaded = store.load();
    CHECK(loaded.valid);
    CHECK(loaded.slot == config::Slot::B);
    CHECK(loaded.configuration.version() == 2);
    CHECK(!loaded.recovered);

    std::string error;
    CHECK(storage.read(config::Slot::B, error));
    std::string garbage = error;
    garbage[10] = 'X';
    CHECK(storage.write(config::Slot::B, garbage));
    loaded = store.load();
    CHECK(loaded.valid);
    CHECK(loaded.slot == config::Slot::A);
    CHECK(loaded.recovered);
    CHECK(loaded.configuration.version() == 1);
}

TEST(interrupted_write_preserves_previous_slot) {
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    CHECK(store.commit(base_configuration(1, 0)).success);

    config::Configuration second = base_configuration(2, 1);
    second.set(config::ParameterId::OcTimedA, 8.0);
    storage.next_failure = config::MemoryNvStorage::FailureMode::PartialWrite;
    const auto failed = store.commit(second);
    CHECK(!failed.success);

    const config::LoadResult loaded = store.load();
    CHECK(loaded.valid);
    CHECK(loaded.slot == config::Slot::A);
    CHECK(loaded.configuration.version() == 1);
    CHECK(loaded.recovered);

    config::MemoryNvStorage empty_storage;
    config::DualSlotStore empty_store(empty_storage);
    CHECK(empty_store.commit(base_configuration(1, 0)).success);
    empty_storage.next_failure = config::MemoryNvStorage::FailureMode::RefuseWrite;
    CHECK(!empty_store.commit(base_configuration(2, 1)).success);
    CHECK(empty_store.load().configuration.version() == 1);

    CHECK(storage.write(config::Slot::A, "garbage"));
    CHECK(storage.write(config::Slot::B, "garbage"));
    const config::LoadResult invalid = empty_store.load();
    (void)invalid;
    const config::LoadResult both = store.load();
    CHECK(!both.valid);
    CHECK(both.recovered);
}

TEST(load_applies_the_persisted_configuration_to_runtime) {
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    config::Configuration stored_configuration = base_configuration(4, 0);
    stored_configuration.set(config::ParameterId::OcPreventiveA, 6.0);
    CHECK(store.commit(stored_configuration).success);

    FakeTarget target;
    config::ConfigurationManager manager(store, audit, central, &target);
    const config::LoadOutcome loaded = manager.load(kSecond);
    CHECK(loaded.valid);
    CHECK(loaded.version == 4);
    CHECK(target.valid);
    CHECK(target.applied.value(config::ParameterId::OcPreventiveA) == 6.0);

    FakeTarget failing;
    failing.apply_ok = false;
    config::ConfigurationManager broken(store, audit, central, &failing);
    const config::LoadOutcome rejected = broken.load(2 * kSecond);
    CHECK(!rejected.valid);
    CHECK(!failing.valid);
    CHECK(!broken.configuration_valid());
}

TEST(no_configuration_blocks_validity_and_commissioning_restores_it) {
    ManagerRig rig(false);
    const config::LoadOutcome empty = rig.manager->load(0);
    CHECK(!empty.valid);
    CHECK(!rig.manager->configuration_valid());
    CHECK(!rig.target->valid);
    CHECK(rig.audit.size() == 1);
    CHECK(rig.audit.verify_integrity());

    config::ChangeRequest request;
    request.actor = actor(config::Role::Admin);
    request.reason = "controlled re-provisioning";
    request.authorization_id = "AUTH-COMMISSION";
    request.authorized = true;
    request.current_state = state::State::Disabled;
    request.now_ns = kSecond;
    config::Configuration proposed = base_configuration();
    proposed.set(config::ParameterId::OcPreventiveA, 6.0);
    const config::ChangeOutcome commissioned =
        rig.manager->commission(proposed, request);
    CHECK(commissioned.accepted());
    CHECK(commissioned.version == 1);
    CHECK(rig.manager->configuration_valid());
    CHECK(rig.target->valid);
    CHECK(rig.store.load().configuration.version() == 1);
    CHECK(rig.central.configuration_frames().size() == 1);
    CHECK(rig.audit.verify_integrity());
}

TEST(authorized_change_is_applied_persisted_and_audited) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);
    const config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::OcPreventiveA, 6.0,
                       config::Role::Admin, state::State::Disabled, kSecond));
    CHECK(outcome.accepted());
    CHECK(outcome.version == 2);
    CHECK(outcome.audit_entries == 1);
    CHECK(rig.target->valid);
    CHECK(rig.target->applied.value(config::ParameterId::OcPreventiveA) == 6.0);
    const config::LoadResult stored = rig.store.load();
    CHECK(stored.valid);
    CHECK(stored.configuration.version() == 2);
    CHECK(stored.configuration.value(config::ParameterId::OcPreventiveA) == 6.0);
    CHECK(rig.central.configuration_frames().size() == 1);
    CHECK(rig.central.audit_records().size() == 1);
    CHECK(rig.audit.size() == 1);
    CHECK(rig.audit.records().back().result == config::AuditResult::Accepted);
    CHECK(rig.audit.records().back().application ==
          config::ApplicationState::Verified);
    CHECK(rig.audit.verify_integrity());
}

TEST(criticality_state_matrix_restricts_changes) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);

    rig.target->current_state = state::State::Ready;
    config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::OcPreventiveA, 6.0,
                       config::Role::Admin, state::State::Ready, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::StateNotAllowed);

    rig.target->current_state = state::State::Enabled;
    outcome = rig.manager->change(
        change_request(config::ParameterId::MaxReferenceRpm, 2500.0,
                       config::Role::Technician, state::State::Enabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::StateNotAllowed);

    rig.target->current_state = state::State::Running;
    outcome = rig.manager->change(
        change_request(config::ParameterId::SpeedKp, 0.02,
                       config::Role::Technician, state::State::Running, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::StateNotAllowed);

    outcome = rig.manager->change(change_request(
        config::ParameterId::SpeedKp, 0.02, config::Role::Technician,
        state::State::Running, kSecond, true));
    CHECK(outcome.accepted());
    CHECK(rig.target->applied.value(config::ParameterId::SpeedKp) == 0.02);
}

TEST(role_authorization_and_session_checks) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);

    config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::SpeedKp, 0.02,
                       config::Role::Operator, state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::UnauthorizedRole);

    outcome = rig.manager->change(change_request(
        config::ParameterId::OcPreventiveA, 6.0, config::Role::Technician,
        state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::UnauthorizedRole);

    config::ChangeRequest expired = change_request(
        config::ParameterId::SpeedKp, 0.02, config::Role::Technician,
        state::State::Disabled, kSecond);
    expired.actor.session_expires_ns = kSecond - 1;
    outcome = rig.manager->change(expired);
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::UnauthorizedActor);

    config::ChangeRequest no_reason = change_request(
        config::ParameterId::SpeedKp, 0.02, config::Role::Technician,
        state::State::Disabled, kSecond);
    no_reason.reason.clear();
    outcome = rig.manager->change(no_reason);
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::MissingReason);

    config::ChangeRequest no_authorization = change_request(
        config::ParameterId::SpeedKp, 0.02, config::Role::Technician,
        state::State::Disabled, kSecond);
    no_authorization.authorized = false;
    outcome = rig.manager->change(no_authorization);
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::MissingAuthorization);

    outcome = rig.manager->change(
        change_request(config::ParameterId::SpeedKp, 0.02,
                       config::Role::Technician, state::State::Disabled, kSecond));
    CHECK(outcome.accepted());
    CHECK(rig.audit.verify_integrity());
}

TEST(repository_unavailability_blocks_changes_but_keeps_operation) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);
    rig.central.available_ = false;
    const config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::SpeedKp, 0.02,
                       config::Role::Technician, state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::RepositoryUnavailable);
    CHECK(rig.manager->configuration_valid());
    CHECK(rig.target->valid);
    CHECK(rig.store.load().configuration.version() == 1);
    CHECK(rig.audit.size() == 1);
    CHECK(rig.audit.records().back().result == config::AuditResult::Rejected);
    CHECK(rig.audit.verify_integrity());

    rig.central.available_ = true;
    rig.manager->refresh(kSecond);
    const config::ChangeOutcome retry = rig.manager->change(
        change_request(config::ParameterId::SpeedKp, 0.02,
                       config::Role::Technician, state::State::Disabled, kSecond));
    CHECK(retry.accepted());
}

TEST(application_or_verification_failure_rolls_back) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);
    rig.target->verify_ok = false;
    config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::OcPreventiveA, 6.0,
                       config::Role::Admin, state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::VerificationFailed);
    CHECK(rig.target->apply_count >= 2);
    CHECK(rig.store.load().configuration.version() == 1);
    CHECK(rig.manager->configuration_valid());
    CHECK(rig.audit.records().back().application ==
          config::ApplicationState::RolledBack);

    rig.target->verify_ok = true;
    rig.target->apply_ok = false;
    outcome = rig.manager->change(
        change_request(config::ParameterId::OcPreventiveA, 6.0,
                       config::Role::Admin, state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::ApplicationFailed);
    CHECK(rig.store.load().configuration.version() == 1);
}

TEST(storage_failure_rolls_back_runtime) {
    ManagerRig rig;
    CHECK(rig.manager->load(0).valid);
    rig.storage.next_failure =
        config::MemoryNvStorage::FailureMode::PartialWrite;
    const config::ChangeOutcome outcome = rig.manager->change(
        change_request(config::ParameterId::OcPreventiveA, 6.0,
                       config::Role::Admin, state::State::Disabled, kSecond));
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::StorageFailure);
    CHECK(rig.store.load().configuration.version() == 1);
    CHECK(rig.store.load().configuration.value(
              config::ParameterId::OcPreventiveA) == 5.5);
    CHECK(rig.manager->configuration_valid());
    CHECK(rig.target->valid);
}

TEST(audit_hash_chain_detects_tampering) {
    config::AuditLog log;
    for (int i = 0; i < 3; ++i) {
        config::AuditRecord record;
        record.timestamp_ns = i * kSecond;
        record.actor = "engineer";
        record.role = config::Role::Admin;
        record.parameter = "speed_kp";
        record.has_values = true;
        record.previous_value = 0.015;
        record.new_value = 0.016 + i * 0.001;
        record.result = config::AuditResult::Accepted;
        (void)log.append(record);
    }
    CHECK(log.size() == 3);
    CHECK(log.verify_integrity());
    CHECK(log.records().back().sequence == 3);

    std::vector<config::AuditRecord> tampered = log.records();
    tampered[1].new_value = 99.0;
    CHECK(!config::verify_audit_chain(tampered, log.anchor_hash(),
                                      log.anchor_sequence()));
}

TEST(audit_retention_and_role_controlled_access) {
    config::AuditLog log;
    config::AuditRecord old_record;
    old_record.timestamp_ns = 0;
    old_record.parameter = "old";
    old_record.result = config::AuditResult::Accepted;
    (void)log.append(old_record);
    config::AuditRecord new_record;
    new_record.timestamp_ns = 2 * config::kAuditRetentionNs;
    new_record.parameter = "new";
    new_record.result = config::AuditResult::Recorded;
    (void)log.append(new_record);

    CHECK(log.purge_expired(2 * config::kAuditRetentionNs) == 1);
    CHECK(log.size() == 1);
    CHECK(log.anchor_sequence() == 1);
    CHECK(log.verify_integrity());

    const config::TimeNs now = 2 * config::kAuditRetentionNs;
    CHECK(!log.query(actor(config::Role::Operator), now).authorized);
    const config::AuditQuery query = log.query(actor(config::Role::Technician), now);
    CHECK(query.authorized);
    CHECK(query.records.size() == 1);
    CHECK(query.records.front().parameter == "new");
}

TEST(postgres_repository_uses_transactions_and_exposes_append_only_schema) {
    FakeSession session;
    api::PostgresConfigurationRepository repository(session);
    CHECK(repository.available());
    config::Configuration configuration = base_configuration();
    config::AuditRecord record;
    record.sequence = 1;
    record.actor = "engineer";
    record.entry_hash = config::audit_entry_hash(record);
    CHECK(repository.persist_change(configuration, {record}));
    CHECK(session.commits == 1);
    CHECK(session.rollbacks == 0);
    CHECK(session.sql_log.size() == 2);
    CHECK(session.sql_log.front().find("INSERT INTO config_version") !=
          std::string::npos);
    CHECK(session.sql_log.back().find("INSERT INTO config_audit") !=
          std::string::npos);
    CHECK(session.last_parameters.size() == 22);

    session.execute_ok = false;
    CHECK(!repository.persist_change(configuration, {record}));
    CHECK(session.rollbacks == 1);

    session.execute_ok = true;
    session.ping_ok = false;
    CHECK(!repository.available());

    session.ping_ok = true;
    session.latest = configuration.payload();
    config::Configuration loaded;
    CHECK(repository.load_latest(loaded));
    CHECK(loaded.version() == configuration.version());

    const std::string schema = api::PostgresConfigurationRepository::schema_sql();
    CHECK(schema.find("schema_migration") != std::string::npos);
    CHECK(schema.find("config_version") != std::string::npos);
    CHECK(schema.find("config_audit") != std::string::npos);
    CHECK(schema.find("event_log") != std::string::npos);
    CHECK(schema.find("test_run") != std::string::npos);
    CHECK(schema.find("append-only") != std::string::npos);
}

TEST(b13_b16_integration_gates_enable_and_applies_live_parameters) {
    ControlRig rig;
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    CHECK(store.commit(base_configuration()).success);
    integration::ControlTaskRuntimeTarget target(rig.task);
    config::ConfigurationManager manager(store, audit, central, &target);
    integration::ConfigurationTask configuration_task(manager, target);

    const config::LoadOutcome loaded = configuration_task.initialize(0);
    CHECK(loaded.valid);
    CHECK(rig.task.configuration_valid());
    rig.task.boot(0, manager.configuration_valid(), true);

    rig.step(2);
    CHECK(rig.task.state_machine().state() == state::State::Ready);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Enabled);
    (void)rig.submit(state::CommandType::Start, 2, 500.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Running);

    config::ChangeRequest request = change_request(
        config::ParameterId::OcPreventiveA, 6.0, config::Role::Admin,
        state::State::Running, rig.now);
    config::ChangeOutcome outcome = manager.change(request);
    CHECK(!outcome.accepted());
    CHECK(outcome.rejection == config::ChangeRejection::StateNotAllowed);
    CHECK(rig.task.thresholds().oc_preventive_a == 5.5);

    request = change_request(config::ParameterId::SpeedKp, 0.02,
                             config::Role::Technician, state::State::Running,
                             rig.now, true);
    outcome = manager.change(request);
    CHECK(outcome.accepted());
    CHECK(rig.task.loop_config().pi.kp == 0.02);
    CHECK(rig.task.configuration_valid());
    CHECK(audit.verify_integrity());
}

TEST(invalid_configuration_prevents_enable_through_b16) {
    ControlRig rig;
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    integration::ControlTaskRuntimeTarget target(rig.task);
    config::ConfigurationManager manager(store, audit, central, &target);
    integration::ConfigurationTask configuration_task(manager, target);

    const config::LoadOutcome loaded = configuration_task.initialize(0);
    CHECK(!loaded.valid);
    CHECK(!rig.task.configuration_valid());
    CHECK(!rig.task.boot(0, manager.configuration_valid(), true));
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(!rig.actuation.pwm_output.enabled);
}

int main() {
    for (const TestCase& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            ++g_failures;
            std::cerr << "Unhandled exception in " << test.name << ": "
                      << error.what() << "\n";
        }
        if (g_failures != before) {
            std::cerr << "FAILED: " << test.name << "\n";
        }
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
