#include "controlcore/communication/modbus_map.hpp"
#include "controlcore/communication/task.hpp"
#include "controlcore/config/audit.hpp"
#include "controlcore/config/central.hpp"
#include "controlcore/config/manager.hpp"
#include "controlcore/config/storage.hpp"
#include "controlcore/diagnostics/task.hpp"
#include "controlcore/scenarios/communication.hpp"
#include "support/control_rig.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace communication = controlcore::communication;
namespace config = controlcore::config;
namespace diagnostics = controlcore::diagnostics;
namespace state = controlcore::state;
namespace integration = controlcore::integration;
namespace scenarios = controlcore::scenarios;
namespace hal = controlcore::hal;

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

config::Actor actor(config::Role role, std::string identity = "remote") {
    config::Actor result;
    result.identity = std::move(identity);
    result.role = role;
    result.session_expires_ns = std::numeric_limits<config::TimeNs>::max();
    return result;
}

communication::Message sealed(communication::Message message) {
    communication::seal_message(message);
    return message;
}

class ManualClock final : public hal::Clock {
public:
    [[nodiscard]] hal::TimeNs now_ns() const override { return value; }
    hal::TimeNs value = 0;
};

struct CommRig {
    CommRig(config::ConfigurationManager* manager = nullptr,
            communication::CommunicationConfig config = {})
        : communication_task(control.task, &diagnostics, manager,
                             std::move(config)) {}

    void boot() {
        control.task.boot(0, true, true);
        control.step(10);
        diagnostics.tick(control.now);
    }

    void step(int milliseconds) { control.step(milliseconds); }

    void tick() {
        communication_task.tick(control.now);
        diagnostics.tick(control.now);
    }

    void connect() {
        communication_task.request_reconnect(control.now);
        send(communication::MessageKind::Heartbeat, 1);
        send(communication::MessageKind::ResyncRequest, 2);
        tick();
        control.step(1);
    }

    communication::IngestResult send(communication::MessageKind kind,
                                     std::uint32_t frame_sequence,
                                     std::uint32_t command_sequence = 0,
                                     state::CommandType command =
                                         state::CommandType::Enable,
                                     double reference = 0.0,
                                     communication::TimeNs timestamp = -1) {
        communication::Message message;
        message.kind = kind;
        message.frame_sequence = frame_sequence;
        message.timestamp_ns =
            timestamp < 0 ? control.now : timestamp;
        message.command_sequence = command_sequence;
        message.command = command;
        message.reference_rpm = reference;
        message.correlation = "frame-" + std::to_string(frame_sequence);
        communication::seal_message(message);
        const communication::IngestResult result =
            communication_task.ingest(message, control.now);
        tick();
        return result;
    }

    communication::IngestResult command(std::uint32_t frame_sequence,
                                        std::uint32_t command_sequence,
                                        state::CommandType type,
                                        double reference = 0.0,
                                        communication::TimeNs timestamp = -1) {
        return send(communication::MessageKind::Command, frame_sequence,
                    command_sequence, type, reference, timestamp);
    }

    void quiet_step(int milliseconds) {
        for (int i = 0; i < milliseconds; ++i) {
            control.encoder.advance(0.001);
            control.now += 1'000'000;
            (void)control.task.update(control.now);
            communication_task.tick(control.now);
            diagnostics.tick(control.now);
        }
    }

    ControlRig control;
    diagnostics::DiagnosticsTask diagnostics{control.task};
    communication::CommunicationTask communication_task;
};

}  // namespace

TEST(message_integrity_detects_tampering) {
    communication::Message message;
    message.kind = communication::MessageKind::Measurements;
    message.frame_sequence = 1;
    message.timestamp_ns = 10;
    message.speed_rpm = 100.0;
    communication::seal_message(message);
    CHECK(communication::verify_message(message));
    message.speed_rpm = 101.0;
    CHECK(!communication::verify_message(message));
    message.integrity.clear();
    CHECK(!communication::verify_message(message));
}

TEST(link_requires_controlled_reconnect_and_resynchronization) {
    communication::LinkConfig config;
    config.auto_reconnect = false;
    communication::LinkSupervisor link(config);
    const communication::Message heartbeat = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 1;
        return message;
    }());
    CHECK(link.receive(heartbeat, 0) == communication::MessageStatus::NotReady);
    link.request_reconnect(0);
    CHECK(link.receive(heartbeat, 0) == communication::MessageStatus::Accepted);
    CHECK(link.state() == communication::LinkState::Up);
    CHECK(!link.synchronized());
    link.mark_synchronized();
    CHECK(link.synchronized());
}

TEST(link_rejects_invalid_duplicate_out_of_sequence_and_stale) {
    communication::LinkConfig config;
    config.auto_reconnect = false;
    communication::LinkSupervisor link(config);
    link.request_reconnect(0);
    CHECK(link.receive(sealed([] {
              communication::Message message;
              message.kind = communication::MessageKind::Heartbeat;
              message.frame_sequence = 1;
              return message;
          }()),
          0) == communication::MessageStatus::Accepted);

    communication::Message invalid = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 2;
        return message;
    }());
    invalid.speed_rpm += 1.0;
    CHECK(link.receive(invalid, 100) == communication::MessageStatus::Invalid);

    const communication::Message duplicate = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 1;
        return message;
    }());
    CHECK(link.receive(duplicate, 100) ==
          communication::MessageStatus::Duplicate);

    const communication::Message third = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 3;
        return message;
    }());
    CHECK(link.receive(third, 100) == communication::MessageStatus::Accepted);

    const communication::Message second = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 2;
        return message;
    }());
    CHECK(link.receive(second, 100) ==
          communication::MessageStatus::OutOfSequence);

    const communication::Message stale = sealed([] {
        communication::Message message;
        message.kind = communication::MessageKind::Heartbeat;
        message.frame_sequence = 4;
        return message;
    }());
    CHECK(link.receive(stale, 300'000'000) ==
          communication::MessageStatus::Stale);

    CHECK(link.invalid_count() == 1);
    CHECK(link.duplicate_count() == 1);
    CHECK(link.out_of_sequence_count() == 1);
    CHECK(link.stale_count() == 1);
}

TEST(link_detects_loss_and_limits_automatic_reconnect_attempts) {
    communication::LinkConfig config;
    config.heartbeat_ns = 10'000'000;
    config.stale_timeout_ns = 50'000'000;
    config.reconnect_delay_ns = 10'000'000;
    config.reconnect_attempt_timeout_ns = 20'000'000;
    config.max_reconnect_attempts = 2;
    communication::LinkSupervisor link(config);
    link.request_reconnect(0);
    CHECK(link.receive(sealed([] {
              communication::Message message;
              message.kind = communication::MessageKind::Heartbeat;
              message.frame_sequence = 1;
              return message;
          }()),
          0) == communication::MessageStatus::Accepted);

    link.tick(60'000'000);
    CHECK(link.state() == communication::LinkState::Down);
    CHECK(link.take_loss_event());
    CHECK(link.loss_count() == 1);
    link.tick(70'000'000);
    CHECK(link.state() == communication::LinkState::Connecting);
    link.tick(95'000'000);
    CHECK(link.state() == communication::LinkState::Down);
    link.tick(105'000'000);
    CHECK(link.state() == communication::LinkState::Connecting);
    link.tick(130'000'000);
    CHECK(link.state() == communication::LinkState::Down);
    link.tick(200'000'000);
    CHECK(link.state() == communication::LinkState::Down);
    link.request_reconnect(210'000'000);
    CHECK(link.state() == communication::LinkState::Connecting);
}

TEST(communication_task_forwards_commands_and_confirmations_to_b16) {
    CommRig rig;
    rig.boot();
    CHECK(rig.control.task.state_machine().state() == state::State::Ready);
    rig.communication_task.set_session(actor(config::Role::Operator));
    rig.connect();
    CHECK(rig.communication_task.synchronized());

    const communication::IngestResult enable = rig.command(
        3, 1, state::CommandType::Enable);
    CHECK(enable.status == communication::MessageStatus::Delivered);
    rig.step(1);
    CHECK(rig.control.task.state_machine().state() == state::State::Enabled);

    const communication::IngestResult start =
        rig.command(4, 2, state::CommandType::Start, 500.0);
    CHECK(start.status == communication::MessageStatus::Delivered);
    rig.step(2);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
    rig.tick();

    bool acknowledged = false;
    for (const communication::Message& message :
         rig.communication_task.drain_outbound()) {
        if (message.kind == communication::MessageKind::Acknowledge &&
            message.command_sequence == 2) {
            acknowledged = message.acknowledged_accepted &&
                           message.acknowledged_executed &&
                           message.acknowledged_verified;
        }
    }
    CHECK(acknowledged);

    const communication::IngestResult duplicate =
        rig.command(5, 2, state::CommandType::Start, 500.0);
    CHECK(duplicate.command.reason == state::RejectionReason::Duplicate);
    const communication::IngestResult sequence =
        rig.command(6, 1, state::CommandType::Stop);
    CHECK(sequence.command.reason == state::RejectionReason::OutOfSequence);
    rig.step(150);
    const communication::IngestResult obsolete = rig.command(
        7, 3, state::CommandType::Stop, 0.0,
        rig.control.now - 150'000'000);
    CHECK(obsolete.command.reason == state::RejectionReason::Obsolete);
}

TEST(communication_task_gates_commands_on_session_and_resync) {
    CommRig rig;
    rig.boot();
    rig.connect();
    const communication::IngestResult unauthorized =
        rig.command(3, 1, state::CommandType::Enable);
    CHECK(!unauthorized.command.validated);
    CHECK(unauthorized.command.reason ==
          state::RejectionReason::Unauthorized);

    rig.communication_task.set_session(actor(config::Role::Operator));
    rig.communication_task.request_reconnect(rig.control.now);
    // Force a new loss/reconnect cycle so synchronization is invalidated.
    rig.quiet_step(250);
    rig.communication_task.request_reconnect(rig.control.now);
    rig.send(communication::MessageKind::Heartbeat, 4);
    CHECK(rig.communication_task.link().state() ==
          communication::LinkState::Up);
    CHECK(!rig.communication_task.synchronized());
    CHECK(rig.command(5, 2, state::CommandType::Enable).status ==
          communication::MessageStatus::NotReady);
    rig.send(communication::MessageKind::ResyncRequest, 6);
    CHECK(rig.communication_task.synchronized());
    CHECK(rig.command(7, 3, state::CommandType::Enable).status ==
          communication::MessageStatus::Delivered);
}

TEST(loss_stops_remote_controlled_motion_without_automatic_resumption) {
    CommRig rig;
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Operator));
    rig.connect();
    rig.command(3, 1, state::CommandType::Enable);
    rig.step(1);
    rig.command(4, 2, state::CommandType::Start, 500.0);
    rig.step(2);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
    CHECK(rig.communication_task.remote_control_active());

    rig.quiet_step(250);
    CHECK(rig.communication_task.transport_losses() >= 1);
    CHECK(!rig.communication_task.remote_control_active());
    CHECK(rig.control.task.state_machine().state() != state::State::Running);
    CHECK(rig.control.task.state_machine().state() != state::State::Enabled);

    rig.quiet_step(400);
    CHECK(rig.control.task.state_machine().state() != state::State::Running);
    CHECK(rig.control.task.state_machine().state() != state::State::Enabled);
}

TEST(loss_does_not_stop_local_operation_or_duplicate_protection) {
    CommRig rig;
    rig.boot();
    rig.connect();
    rig.control.submit(state::CommandType::Enable, 1);
    rig.step(1);
    rig.control.submit(state::CommandType::Start, 2, 500.0);
    rig.step(2);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
    CHECK(!rig.communication_task.remote_control_active());

    rig.quiet_step(250);
    CHECK(rig.communication_task.transport_losses() >= 1);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
}

TEST(alarm_acknowledgement_is_forwarded_to_b18) {
    CommRig rig;
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Operator));
    rig.connect();
    const diagnostics::Alarm* alarm = rig.diagnostics.alarms().activate(
        "test_alarm", diagnostics::Severity::Warning,
        diagnostics::EventSource::Core, "alarm-correlation", rig.control.now);
    CHECK(alarm != nullptr);
    const std::string id = alarm->id;

    communication::Message message;
    message.kind = communication::MessageKind::Acknowledge;
    message.frame_sequence = 3;
    message.timestamp_ns = rig.control.now;
    message.alarm_id = id;
    communication::seal_message(message);
    const communication::IngestResult result =
        rig.communication_task.ingest(message, rig.control.now);
    CHECK(result.alarm_acknowledged);
    const diagnostics::Alarm* updated = rig.diagnostics.alarms().find(id);
    CHECK(updated != nullptr &&
          updated->state == diagnostics::AlarmState::Acknowledged);
}

TEST(configuration_change_is_forwarded_to_b17_without_duplication) {
    config::MemoryNvStorage storage;
    config::DualSlotStore store{storage};
    CHECK(store.commit(config::Configuration::defaults(1, 0)).success);
    config::AuditLog audit;
    config::MemoryCentralPersistence central;
    config::ConfigurationManager manager(store, audit, central);
    CHECK(manager.load(0).valid);

    CommRig rig(&manager);
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Technician));
    rig.connect();

    communication::Message request;
    request.kind = communication::MessageKind::ConfigurationChange;
    request.frame_sequence = 3;
    request.timestamp_ns = rig.control.now;
    request.reason = "remote tuning";
    request.authorization_id = "AUTH-REMOTE-1";
    request.updates.push_back({config::ParameterId::SpeedKp, 0.02});
    communication::seal_message(request);
    const communication::IngestResult result =
        rig.communication_task.ingest(request, rig.control.now);
    CHECK(result.status == communication::MessageStatus::Delivered);
    CHECK(result.configuration.accepted());
    CHECK(std::abs(manager.configuration().value(config::ParameterId::SpeedKp) -
                   0.02) < 1e-12);

    rig.communication_task.set_session(actor(config::Role::Operator));
    communication::Message unauthorized = request;
    unauthorized.frame_sequence = 4;
    communication::seal_message(unauthorized);
    CHECK(rig.communication_task.ingest(unauthorized, rig.control.now).status ==
          communication::MessageStatus::Unauthorized);
}

TEST(outbound_exchange_is_sealed_and_covers_all_categories) {
    CommRig rig;
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Operator));
    rig.connect();
    rig.quiet_step(120);

    const std::vector<communication::Message> outbox =
        rig.communication_task.drain_outbound();
    bool heartbeat = false;
    bool state_message = false;
    bool measurements = false;
    bool configuration_message = false;
    bool diagnostics_message = false;
    bool resync = false;
    for (const communication::Message& message : outbox) {
        CHECK(communication::verify_message(message));
        heartbeat = heartbeat ||
                    message.kind == communication::MessageKind::Heartbeat;
        state_message = state_message ||
                        message.kind == communication::MessageKind::State;
        measurements =
            measurements ||
            message.kind == communication::MessageKind::Measurements;
        configuration_message =
            configuration_message ||
            message.kind == communication::MessageKind::Configuration;
        diagnostics_message =
            diagnostics_message ||
            message.kind == communication::MessageKind::Diagnostics;
        resync = resync ||
                 message.kind == communication::MessageKind::ResyncResponse;
    }
    CHECK(heartbeat);
    CHECK(state_message);
    CHECK(measurements);
    CHECK(configuration_message);
    CHECK(diagnostics_message);
    CHECK(resync);
}

TEST(modbus_map_reads_telemetry_and_forwards_commands) {
    CommRig rig;
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Operator));
    ManualClock clock;
    clock.value = rig.control.now;
    communication::ModbusRegisterAdapter adapter(rig.communication_task, clock);

    std::uint16_t value = 0;
    CHECK(adapter.read_input(0, value));
    CHECK(value == static_cast<std::uint16_t>(state::State::Ready));
    CHECK(adapter.read_input(5, value));
    CHECK(value == 2400);
    CHECK(adapter.read_input(6, value));
    CHECK(value == 250);

    std::uint16_t reference = 500;
    CHECK(adapter.write_holding(1, reference));
    CHECK(adapter.write_holding(0, 1));
    rig.step(1);
    CHECK(rig.control.task.state_machine().state() == state::State::Enabled);
    CHECK(adapter.write_holding(0, 2));
    rig.step(2);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
    CHECK(adapter.read_input(0, value));
    CHECK(value == static_cast<std::uint16_t>(state::State::Running));
    CHECK(adapter.read_input(8, value));
    CHECK(value == 2);

    CHECK(!adapter.writable_holding(2));
    CHECK(!adapter.write_holding(2, 1000));
    CHECK(!adapter.write_holding(0, 99));
    CHECK(adapter.read_input(2, value));
    CHECK(value >= 18 && value <= 25);
}

TEST(modbus_map_requires_session_sync_and_rejects_configuration_registers) {
    CommRig rig;
    rig.boot();
    ManualClock clock;
    clock.value = rig.control.now;
    communication::ModbusRegisterAdapter adapter(rig.communication_task, clock);

    std::uint16_t value = 0;
    CHECK(adapter.read_input(0, value));
    CHECK(!adapter.write_holding(0, 1));  // no remote session

    rig.communication_task.set_session(actor(config::Role::Operator));
    clock.value += 300'000'000;
    adapter.tick(clock.value);
    CHECK(!adapter.monitor().synchronized());
    CHECK(!adapter.write_holding(0, 1));
    CHECK(adapter.read_input(0, value));
    CHECK(adapter.monitor().synchronized());
    CHECK(adapter.write_holding(0, 1));
    CHECK(!adapter.writable_holding(3));
    CHECK(!adapter.writable_holding(4));
}

TEST(modbus_activity_loss_triggers_safe_stop) {
    CommRig rig;
    rig.boot();
    rig.communication_task.set_session(actor(config::Role::Operator));
    ManualClock clock;
    clock.value = rig.control.now;
    communication::ModbusRegisterAdapter adapter(rig.communication_task, clock);

    std::uint16_t value = 0;
    CHECK(adapter.read_input(0, value));
    CHECK(adapter.write_holding(0, 1));
    rig.step(1);
    CHECK(adapter.write_holding(0, 2));
    rig.step(2);
    CHECK(rig.control.task.state_machine().state() == state::State::Running);
    rig.communication_task.tick(rig.control.now);
    CHECK(rig.communication_task.remote_control_active());

    for (int i = 0; i < 250; ++i) {
        rig.control.encoder.advance(0.001);
        rig.control.now += 1'000'000;
        clock.value = rig.control.now;
        (void)rig.control.task.update(rig.control.now);
        rig.communication_task.tick(rig.control.now);
        adapter.tick(rig.control.now);
    }
    CHECK(adapter.monitor().loss_count() >= 1);
    CHECK(rig.communication_task.transport_losses() >= 1);
    CHECK(!rig.communication_task.remote_control_active());
    CHECK(rig.control.task.state_machine().state() != state::State::Running);
}

TEST(b12_communication_scenarios_are_reused) {
    const scenarios::EvidenceRecord nominal =
        scenarios::run_communication_scenario(
            scenarios::comm_modbus_nominal());
    CHECK(nominal.passed);
    CHECK(!nominal.criteria.empty());
    const scenarios::EvidenceRecord persistent =
        scenarios::run_communication_scenario(
            scenarios::comm_uart_disconnect_persistent());
    CHECK(persistent.passed);
    const scenarios::EvidenceRecord transient =
        scenarios::run_communication_scenario(
            scenarios::comm_uart_disconnect_transient());
    CHECK(transient.passed);
    const scenarios::EvidenceRecord parity =
        scenarios::run_communication_scenario(
            scenarios::comm_uart_parity_transient());
    CHECK(parity.passed);
    const scenarios::EvidenceRecord framing =
        scenarios::run_communication_scenario(
            scenarios::comm_uart_framing_transient());
    CHECK(framing.passed);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: "
                      << error.what() << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ")
                  << test.name << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

TEST(message_integrity_uses_full_double_precision_and_accepts_v1) {
    communication::Message a;
    a.kind = communication::MessageKind::Measurements;
    a.speed_rpm = 1.2345671;
    communication::Message b = a;
    b.speed_rpm = 1.2345672;
    CHECK(communication::message_integrity(a) !=
          communication::message_integrity(b));
    communication::seal_message(a);
    CHECK(communication::verify_message(a));
    // Historical evidence sealed with the 6-digit form remains verifiable.
    a.integrity = communication::message_integrity_v1(a);
    CHECK(communication::verify_message(a));
    a.speed_rpm = 2.0;
    CHECK(!communication::verify_message(a));
}
