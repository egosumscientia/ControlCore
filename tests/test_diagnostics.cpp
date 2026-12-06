#include "controlcore/diagnostics/task.hpp"
#include "controlcore/integration/configuration_task.hpp"
#include "controlcore/scenarios/library.hpp"
#include "support/control_rig.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace diagnostics = controlcore::diagnostics;
namespace config = controlcore::config;
namespace integration = controlcore::integration;
namespace scenarios = controlcore::scenarios;
namespace state = controlcore::state;

namespace {

using controlcore_test::ControlRig;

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

config::Actor actor(config::Role role, std::string identity = "operator") {
    config::Actor result;
    result.identity = std::move(identity);
    result.role = role;
    result.session_expires_ns = std::numeric_limits<config::TimeNs>::max();
    return result;
}

diagnostics::Event event(diagnostics::EventType type, diagnostics::TimeNs now,
                         const std::string& code,
                         const std::string& correlation = {}) {
    diagnostics::Event result;
    result.timestamp_ns = now;
    result.type = type;
    result.severity = diagnostics::retains_for_year(type)
                          ? diagnostics::Severity::Trip
                          : diagnostics::Severity::Info;
    result.source = diagnostics::EventSource::Diagnostics;
    result.state = diagnostics::EventState::Recorded;
    result.code = code;
    result.cause = "test";
    result.context = "test";
    result.correlation = correlation.empty() ? "test" : correlation;
    return result;
}

bool has_type(const diagnostics::EventLog& log,
              diagnostics::EventType type) {
    for (const diagnostics::Event& item : log.events()) {
        if (item.type == type) return true;
    }
    return false;
}

}  // namespace

TEST(event_integrity_retention_access_and_chronology) {
    diagnostics::EventLog log;
    const auto first = log.append(event(diagnostics::EventType::StateTransition,
                                        0, "state", "state-1"));
    const auto second = log.append(event(
        diagnostics::EventType::Command,
        diagnostics::kOperationalRetentionNs + 1, "command", "command-1"));
    const auto third = log.append(event(
        diagnostics::EventType::Protection,
        diagnostics::kOperationalRetentionNs + 2, "overcurrent",
        "protection-1"));
    CHECK(first.id == 1);
    CHECK(third.id == 3);
    CHECK(log.verify_integrity());
    CHECK(diagnostics::retention_ns(diagnostics::EventType::Command) ==
          diagnostics::kOperationalRetentionNs);
    CHECK(diagnostics::retention_ns(diagnostics::EventType::Fault) ==
          diagnostics::kFaultRetentionNs);

    const diagnostics::TimeNs now =
        diagnostics::kOperationalRetentionNs + 3;
    CHECK(log.purge_expired(now) == 1);
    CHECK(log.size() == 2);
    CHECK(log.anchor_id() == 1);
    CHECK(log.verify_integrity());

    CHECK(!log.query(actor(config::Role::Operator), now).authorized);
    const diagnostics::EventQuery query =
        log.query(actor(config::Role::Technician), now);
    CHECK(query.authorized);
    CHECK(query.events.size() == 2);
    CHECK(query.events.front().timestamp_ns <=
          query.events.back().timestamp_ns);
    const diagnostics::EventQuery correlated =
        log.query(actor(config::Role::Technician), now,
                  std::numeric_limits<diagnostics::TimeNs>::min(),
                  std::numeric_limits<diagnostics::TimeNs>::max(),
                  "protection-1");
    CHECK(correlated.events.size() == 1);
    CHECK(correlated.events.front().code == "overcurrent");

    std::vector<diagnostics::Event> tampered = log.events();
    tampered.front().code = "forged";
    CHECK(!diagnostics::verify_event_chain(tampered, log.anchor_hash(),
                                           log.anchor_id()));
}

TEST(alarm_acknowledgment_never_clears_protection) {
    ControlRig rig;
    rig.task.boot(0, true, true);
    rig.step(2);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    (void)rig.submit(state::CommandType::Start, 2, 500.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Running);

    diagnostics::DiagnosticsTask diagnostics(rig.task);
    diagnostics.tick(rig.now);
    rig.analog.current = 10.1;
    rig.step(7);
    CHECK(rig.task.status().latched);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    diagnostics.tick(rig.now);

    CHECK(diagnostics.alarms().active_count() >= 1);
    const diagnostics::Alarm* alarm =
        &diagnostics.alarms().alarms().front();
    const std::string alarm_id = alarm->id;
    CHECK(alarm->state == diagnostics::AlarmState::Active);
    CHECK(diagnostics.acknowledge_alarm(alarm_id,
                                        actor(config::Role::Technician),
                                        rig.now));

    alarm = diagnostics.alarms().find(alarm_id);
    CHECK(alarm != nullptr);
    CHECK(alarm->state == diagnostics::AlarmState::Acknowledged);
    CHECK(rig.task.status().latched);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(!rig.actuation.pwm_output.enabled);
    CHECK(has_type(diagnostics.log(),
                   diagnostics::EventType::AlarmAcknowledged));
    CHECK(has_type(diagnostics.log(), diagnostics::EventType::Fault));

    rig.analog.current = 2.0;
    rig.step(500);
    CHECK(rig.task.status().reset_available);
    CHECK(rig.task.status().latched);
    (void)rig.submit(state::CommandType::Reset, 3);
    rig.step(2);
    CHECK(!rig.task.status().latched);
    diagnostics.tick(rig.now);
    alarm = diagnostics.alarms().find(alarm_id);
    CHECK(alarm != nullptr);
    CHECK(alarm->state == diagnostics::AlarmState::Resolved);
    CHECK(has_type(diagnostics.log(),
                   diagnostics::EventType::AlarmResolved));
    CHECK(diagnostics.log().verify_integrity());
}

TEST(diagnostics_integrates_b13_b17_and_survives_repository_loss) {
    ControlRig rig;
    config::MemoryNvStorage storage;
    config::DualSlotStore store(storage);
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    CHECK(store.commit(config::Configuration::defaults(1, 0)).success);
    integration::ControlTaskRuntimeTarget target(rig.task);
    config::ConfigurationManager manager(store, audit, central, &target);
    integration::ConfigurationTask configuration_task(manager, target);
    CHECK(configuration_task.initialize(0).valid);
    rig.task.boot(0, manager.configuration_valid(), true);

    diagnostics::MemoryDiagnosticsPersistence persistence;
    diagnostics::DiagnosticsTask diagnostics(rig.task, &manager, &persistence);
    diagnostics.tick(0);
    diagnostics.record_self_test(true, 0, "integration");
    CHECK(has_type(diagnostics.log(), diagnostics::EventType::SelfTest));

    rig.step(2);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    (void)rig.submit(state::CommandType::Start, 2, 500.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Running);

    config::ChangeRequest request;
    request.actor = actor(config::Role::Technician, "tuner");
    request.reason = "tuning";
    request.authorization_id = "AUTH-1";
    request.authorized = true;
    request.operational_authorization = true;
    request.updates.push_back({config::ParameterId::SpeedKp, 0.02});
    request.current_state = state::State::Running;
    request.now_ns = rig.now;
    CHECK(manager.change(request).accepted());
    diagnostics.tick(rig.now);
    CHECK(has_type(diagnostics.log(),
                   diagnostics::EventType::Configuration));
    CHECK(has_type(diagnostics.log(),
                   diagnostics::EventType::StateTransition));
    CHECK(has_type(diagnostics.log(), diagnostics::EventType::Command));
    CHECK(diagnostics.log().size() == persistence.events().size());
    CHECK(diagnostics.pending_events() == 0);

    rig.analog.current = 10.1;
    rig.step(7);
    diagnostics.tick(rig.now);
    CHECK(rig.task.status().latched);
    CHECK(has_type(diagnostics.log(), diagnostics::EventType::Protection));
    CHECK(diagnostics.alarms().active_count() >= 1);
    CHECK(persistence.alarms().size() == diagnostics.alarms().alarms().size());

    persistence.available_ = false;
    rig.analog.current = 2.0;
    rig.step(500);
    (void)rig.submit(state::CommandType::Reset, 3);
    rig.step(2);
    diagnostics.tick(rig.now);
    CHECK(diagnostics.pending_events() > 0);

    persistence.available_ = true;
    CHECK(diagnostics.sync(rig.now));
    CHECK(diagnostics.pending_events() == 0);
    CHECK(diagnostics.log().size() == persistence.events().size());
    CHECK(diagnostics.log().verify_integrity());
    const diagnostics::EventQuery query =
        diagnostics.log().query(actor(config::Role::Technician), rig.now);
    CHECK(query.authorized);
    CHECK(!query.events.empty());
    for (std::size_t i = 1; i < query.events.size(); ++i) {
        CHECK(query.events[i - 1].timestamp_ns <=
              query.events[i].timestamp_ns);
    }
}

TEST(b12_power_loss_scenario_class_feeds_diagnostics) {
    const scenarios::ScenarioSpec spec =
        scenarios::electrical_power_loss_persistent();
    CHECK(!spec.id.empty());
    CHECK(spec.id == "electrical_power_loss_persistent");
    CHECK(spec.faults.size() == 1);
    const auto* fault =
        std::get_if<controlcore::power::FaultSpec>(&spec.faults.front());
    CHECK(fault != nullptr);
    CHECK(fault != nullptr &&
          fault->type == controlcore::power::FaultType::PowerLoss);

    ControlRig rig;
    rig.task.boot(0, true, true);
    rig.step(2);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    (void)rig.submit(state::CommandType::Start, 2, 500.0);
    rig.step(1);
    diagnostics::DiagnosticsTask diagnostics(rig.task);
    diagnostics.tick(rig.now);

    rig.analog.bus = 18.0;
    rig.step(60);
    diagnostics.tick(rig.now);
    CHECK(rig.task.status().latched);
    bool found = false;
    for (const diagnostics::Alarm& alarm : diagnostics.alarms().alarms()) {
        if (alarm.code == "undervoltage") found = true;
    }
    CHECK(found);
    CHECK(has_type(diagnostics.log(), diagnostics::EventType::Protection));
    CHECK(diagnostics.log().verify_integrity());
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
