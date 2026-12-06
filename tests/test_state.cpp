#include "controlcore/integration/control_task.hpp"
#include "controlcore/state/command.hpp"
#include "controlcore/state/state_machine.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace state = controlcore::state;
namespace integration = controlcore::integration;
namespace motion = controlcore::motion;
namespace protection = controlcore::protection;
namespace hal = controlcore::hal;
namespace drivers = controlcore::drivers;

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

#define CHECK_NEAR(actual, expected, tolerance)                             \
    do {                                                                    \
        ++g_checks;                                                         \
        const double a_ = (actual);                                         \
        const double e_ = (expected);                                       \
        if (std::abs(a_ - e_) > (tolerance)) {                              \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_          \
                      << ", expected " << e_ << " +/- " << (tolerance)      \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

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
        if (stuck_low && high) return drivers::DriverError::None;
        if (stuck_high && !high) return drivers::DriverError::None;
        value = high;
        return drivers::DriverError::None;
    }
    drivers::DriverError read(bool& high) override {
        if (fail_read) return drivers::DriverError::IoError;
        high = stuck_high ? true : (stuck_low ? false : value);
        return drivers::DriverError::None;
    }
    bool value;
    bool stuck_low = false;
    bool stuck_high = false;
    bool fail_read = false;
};

class FakeActuation final : public hal::Actuation {
public:
    explicit FakeActuation(bool enable_initial)
        : enable(enable_initial), fault(false) {}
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
            case 0: sample.voltage = bus; break;
            case 1: sample.voltage = current; break;
            case 2: sample.voltage = motor_temperature; break;
            case 3: sample.voltage = power_temperature; break;
            default: sample.valid = false; break;
        }
        sample.raw = static_cast<std::uint32_t>(
            static_cast<std::int32_t>(std::llround(sample.voltage * 1000.0)));
        return drivers::DriverError::None;
    }
    double bus = 24.0;
    double current = 2.0;
    double motor_temperature = 25.0;
    double power_temperature = 35.0;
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
            std::llround(speed_rpm / 60.0 * 4000.0 * time_s));
    }
    double speed_rpm = 20.0;
    double time_s = 0.0;
    std::int32_t count = 0;
    std::int32_t last_count = 0;
};

class ControlRig {
public:
    ControlRig(bool enable_initial = false, bool stuck_low = false,
               bool stuck_high = false)
        : actuation(enable_initial), task(encoder, actuation, analog,
                                          motion::SpeedLoopConfig{},
                                          motion::MtConfig{}, {}, sensors(),
                                          health_config(), {}, 1'000'000) {
        actuation.enable.stuck_low = stuck_low;
        actuation.enable.stuck_high = stuck_high;
        task.boot(0, true, true);
    }

    static integration::SupervisionSensorConfig sensors() {
        integration::SupervisionSensorConfig config;
        config.bus_voltage_channel = 0;
        config.current_channel = 1;
        config.motor_temperature_channel = 2;
        config.power_temperature_channel = 3;
        return config;
    }

    static protection::SensorHealthConfig health_config() {
        protection::SensorHealthConfig config;
        // The fake plant keeps current constant; the model-based freeze check
        // is exercised separately in the B15 diagnostics tests.
        config.enable_current_coherence = false;
        return config;
    }

    void step(int milliseconds, double speed_rpm = 20.0) {
        encoder.speed_rpm = speed_rpm;
        for (int i = 0; i < milliseconds; ++i) {
            encoder.advance(0.001);
            now += 1'000'000;
            (void)task.update(now);
        }
    }

    state::Command command(state::CommandType type, std::uint32_t sequence,
                           bool authorized = true,
                           double reference_rpm = 0.0) {
        state::Command cmd;
        cmd.type = type;
        cmd.source = state::CommandSource::Local;
        cmd.authorized = authorized;
        cmd.sequence = sequence;
        cmd.timestamp_ns = now;
        cmd.reference_rpm = reference_rpm;
        return cmd;
    }

    state::CommandOutcome submit(state::CommandType type,
                                 std::uint32_t sequence,
                                 bool authorized = true,
                                 double reference_rpm = 0.0) {
        return task.submit_command(
            command(type, sequence, authorized, reference_rpm), now);
    }

    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    integration::ControlTask task;
    state::TimeNs now = 0;
};

}  // namespace

TEST(state_machine_allowed_and_prohibited_transitions) {
    state::StateMachine machine;
    machine.boot(0);
    CHECK(machine.state() == state::State::Boot);
    CHECK(machine.self_test(1, true, true));
    CHECK(machine.state() == state::State::Disabled);

    state::SafetyView safety;
    machine.update(2, safety);
    CHECK(machine.state() == state::State::Ready);
    CHECK(!machine.start(3, safety, true));

    CHECK(!machine.enable(3, safety, false));
    CHECK(machine.state() == state::State::Ready);
    CHECK(machine.enable(4, safety, true));
    CHECK(machine.state() == state::State::Enabled);
    CHECK(!machine.enable(5, safety, true));
    CHECK(machine.start(6, safety, true));
    CHECK(machine.state() == state::State::Running);
    CHECK(machine.stop(7));
    CHECK(machine.state() == state::State::Stopping);
    safety.stop_confirmed = true;
    safety.stop_requested = false;
    machine.update(8, safety);
    CHECK(machine.state() == state::State::Ready);

    CHECK(machine.disable(9));
    CHECK(machine.state() == state::State::Disabled);
    CHECK(!machine.stop(10));

    machine.update(11, safety);
    CHECK(machine.state() == state::State::Ready);
    CHECK(machine.enable(12, safety, true));
    CHECK(machine.start(13, safety, true));
    CHECK(machine.disable(14));
    CHECK(machine.state() == state::State::Stopping);
    safety.stop_confirmed = true;
    safety.stop_requested = false;
    machine.update(15, safety);
    CHECK(machine.state() == state::State::Disabled);

    state::StateMachine failed;
    failed.boot(0);
    CHECK(!failed.self_test(1, true, false));
    CHECK(failed.state() == state::State::Fault);

    state::SafetyView fault_safety;
    machine.update(20, fault_safety);
    CHECK(machine.state() == state::State::Ready);
    fault_safety.protections_clear = false;
    machine.update(21, fault_safety);
    CHECK(machine.state() == state::State::Fault);
    CHECK(!machine.reset(22, false, true));
    CHECK(machine.reset(23, true, true));
    CHECK(machine.state() == state::State::Recovery);
    fault_safety.protections_clear = true;
    machine.update(24, fault_safety);
    CHECK(machine.state() == state::State::Disabled);
}

TEST(state_machine_conditions_are_individually_required) {
    state::StateMachine machine;
    machine.boot(0);
    machine.self_test(1, true, true);
    state::SafetyView safety;
    machine.update(2, safety);
    CHECK(machine.state() == state::State::Ready);

    state::SafetyView bad = safety;
    bad.configuration_valid = false;
    CHECK(!machine.enable(3, bad, true));
    bad = safety;
    bad.supervision_valid = false;
    CHECK(!machine.enable(3, bad, true));
    bad = safety;
    bad.protections_clear = false;
    CHECK(!machine.enable(3, bad, true));
    bad = safety;
    bad.chain_verified = false;
    CHECK(!machine.enable(3, bad, true));
    bad = safety;
    bad.no_discrepancy = false;
    CHECK(!machine.enable(3, bad, true));
    CHECK(machine.enable(4, safety, true));
}

TEST(command_validation_stages_and_rejections) {
    state::CommandArbiter arbiter;
    const auto success = [](const state::Command&) {
        state::ExecutionResult result;
        result.executed = true;
        result.verified = true;
        return result;
    };

    state::Command enable;
    enable.type = state::CommandType::Enable;
    enable.authorized = true;
    enable.sequence = 1;
    enable.timestamp_ns = 0;
    const state::CommandOutcome submitted = arbiter.submit(enable, 0);
    CHECK(submitted.received);
    CHECK(submitted.validated);
    CHECK(!submitted.accepted);
    state::CommandOutcome executed;
    CHECK(arbiter.process_next(0, success, executed));
    CHECK(executed.accepted);
    CHECK(executed.executed);
    CHECK(executed.verified);
    CHECK(executed.reason == state::RejectionReason::None);

    state::Command duplicate = enable;
    CHECK(arbiter.submit(duplicate, 1).reason ==
          state::RejectionReason::Duplicate);

    state::Command unauthorized = enable;
    unauthorized.sequence = 2;
    unauthorized.authorized = false;
    CHECK(arbiter.submit(unauthorized, 1).reason ==
          state::RejectionReason::Unauthorized);

    state::Command obsolete = enable;
    obsolete.sequence = 3;
    obsolete.timestamp_ns = -200'000'000;
    CHECK(arbiter.submit(obsolete, 1).reason ==
          state::RejectionReason::Obsolete);

    state::Command bad_reference;
    bad_reference.type = state::CommandType::Start;
    bad_reference.authorized = true;
    bad_reference.sequence = 4;
    bad_reference.reference_rpm = 4000.0;
    CHECK(arbiter.submit(bad_reference, 1).reason ==
          state::RejectionReason::InvalidFormat);

    state::Command zero_sequence = enable;
    zero_sequence.sequence = 0;
    CHECK(arbiter.submit(zero_sequence, 1).reason ==
          state::RejectionReason::InvalidFormat);

    state::Command future = enable;
    future.sequence = 5;
    future.timestamp_ns = 2;
    CHECK(arbiter.submit(future, 1).reason ==
          state::RejectionReason::InvalidFormat);

    state::Command out_of_sequence = enable;
    out_of_sequence.sequence = 1;
    CHECK(arbiter.submit(out_of_sequence, 2).reason ==
          state::RejectionReason::Duplicate);
    out_of_sequence.sequence = 0;
    CHECK(arbiter.submit(out_of_sequence, 2).reason ==
          state::RejectionReason::InvalidFormat);

    state::Command failure;
    failure.type = state::CommandType::Enable;
    failure.authorized = true;
    failure.sequence = 6;
    (void)arbiter.submit(failure, 3);
    state::CommandOutcome failed;
    const auto failure_executor = [](const state::Command&) {
        state::ExecutionResult result;
        result.reason = state::RejectionReason::SafetyBlocked;
        return result;
    };
    CHECK(arbiter.process_next(3, failure_executor, failed));
    CHECK(failed.accepted);
    CHECK(!failed.executed);
    CHECK(failed.reason == state::RejectionReason::SafetyBlocked);

    state::CommandArbiter sequence_arbiter;
    state::Command high = enable;
    high.sequence = 10;
    high.timestamp_ns = 0;
    CHECK(sequence_arbiter.submit(high, 0).validated);
    state::Command low = enable;
    low.sequence = 9;
    CHECK(sequence_arbiter.submit(low, 1).reason ==
          state::RejectionReason::OutOfSequence);

    state::CommandArbiter obsolete_arbiter;
    state::Command queued = enable;
    queued.sequence = 1;
    queued.timestamp_ns = 0;
    CHECK(obsolete_arbiter.submit(queued, 0).validated);
    state::CommandOutcome obsolete_outcome;
    CHECK(obsolete_arbiter.process_next(101'000'000, success,
                                        obsolete_outcome));
    CHECK(obsolete_outcome.reason == state::RejectionReason::Obsolete);
    CHECK(!obsolete_outcome.executed);
}

TEST(command_arbitration_rejects_conflicts) {
    state::CommandArbiter arbiter;
    state::Command stop;
    stop.type = state::CommandType::Stop;
    stop.authorized = true;
    stop.sequence = 1;
    (void)arbiter.submit(stop, 0);
    state::Command start;
    start.type = state::CommandType::Start;
    start.authorized = true;
    start.sequence = 2;
    start.reference_rpm = 500.0;
    (void)arbiter.submit(start, 0);

    state::CommandOutcome outcome;
    const auto success = [](const state::Command&) {
        state::ExecutionResult result;
        result.executed = true;
        result.verified = true;
        return result;
    };
    CHECK(arbiter.process_next(1, success, outcome));
    CHECK(outcome.type == state::CommandType::Stop);
    CHECK(outcome.accepted);
    bool conflict = false;
    for (std::size_t i = 0; i < arbiter.history_count(); ++i) {
        const auto& entry =
            arbiter.history()[i % state::CommandArbiter::kHistory];
        if (entry.reason == state::RejectionReason::Conflict) conflict = true;
    }
    CHECK(conflict);
    CHECK(arbiter.pending_count() == 0);
}

TEST(command_queue_limit) {
    state::CommandArbiter arbiter;
    for (std::uint32_t i = 1; i <= 8; ++i) {
        state::Command command;
        command.type = state::CommandType::Enable;
        command.authorized = true;
        command.sequence = i;
        CHECK(arbiter.submit(command, 0).validated);
    }
    state::Command extra;
    extra.type = state::CommandType::Enable;
    extra.authorized = true;
    extra.sequence = 9;
    CHECK(arbiter.submit(extra, 0).reason ==
          state::RejectionReason::QueueFull);
}

TEST(control_task_full_state_and_command_flow) {
    ControlRig rig;
    rig.step(2);
    CHECK(rig.task.state_machine().state() == state::State::Ready);

    const auto enable = rig.submit(state::CommandType::Enable, 1);
    CHECK(enable.validated);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Enabled);
    CHECK(rig.actuation.enable.value);
    CHECK(rig.task.last_command_outcome().accepted);
    CHECK(rig.task.last_command_outcome().executed);
    CHECK(rig.task.last_command_outcome().verified);

    (void)rig.submit(state::CommandType::Start, 2, true, 1000.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Running);

    (void)rig.submit(state::CommandType::Stop, 3);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Stopping);
    CHECK(!rig.actuation.enable.value);
    rig.step(250);
    CHECK(rig.task.state_machine().state() == state::State::Ready);

    (void)rig.submit(state::CommandType::Disable, 4);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Disabled);
    CHECK(!rig.actuation.enable.value);
}

TEST(control_task_does_not_confirm_stop_without_evidence) {
    ControlRig rig;
    rig.step(2);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    (void)rig.submit(state::CommandType::Start, 2, true, 500.0);
    rig.step(1);
    (void)rig.submit(state::CommandType::Stop, 3);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Stopping);
    rig.step(499, 100.0);
    CHECK(rig.task.state_machine().state() == state::State::Stopping);
    rig.step(2, 100.0);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(rig.task.status().stop_not_confirmed);
    CHECK(rig.task.status().trip);
}

TEST(control_task_rejects_reset_after_failed_self_test) {
    ControlRig rig;
    CHECK(!rig.task.boot(0, true, false));
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    (void)rig.submit(state::CommandType::Reset, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(rig.task.last_command_outcome().reason ==
          state::RejectionReason::SafetyBlocked);
}

TEST(control_task_rejects_commands_in_invalid_state) {
    ControlRig rig;
    rig.step(1);
    const auto start = rig.submit(state::CommandType::Start, 1, true, 500.0);
    CHECK(start.validated);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Disabled ||
          rig.task.state_machine().state() == state::State::Ready);
    CHECK(rig.task.last_command_outcome().reason ==
          state::RejectionReason::InvalidState);
}

TEST(control_task_detects_enable_stuck_low_and_recovers_conditionally) {
    ControlRig rig(false, true, false);
    rig.step(2);
    CHECK(rig.task.state_machine().state() == state::State::Ready);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Enabled);
    CHECK(!rig.actuation.enable.value);
    CHECK(!rig.task.last_command_outcome().verified);
    CHECK(rig.task.last_command_outcome().reason ==
          state::RejectionReason::VerificationFailed);
    rig.step(100);
    CHECK(rig.task.chain_fault());
    CHECK(rig.task.state_machine().state() == state::State::Fault);

    rig.actuation.enable.stuck_low = false;
    rig.actuation.enable.value = false;
    (void)rig.submit(state::CommandType::Reset, 2);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Recovery ||
          rig.task.state_machine().state() == state::State::Disabled);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Disabled);
    CHECK(!rig.actuation.enable.value);
    CHECK(rig.task.state_machine().state() != state::State::Enabled);
}

TEST(control_task_detects_enable_stuck_high) {
    ControlRig rig(true, false, true);
    rig.step(25);
    CHECK(rig.task.chain_fault());
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    (void)rig.submit(state::CommandType::Reset, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
}

TEST(protection_precedes_commands_and_reset_has_no_auto_restart) {
    ControlRig rig;
    rig.step(2);
    (void)rig.submit(state::CommandType::Enable, 1);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Enabled);
    (void)rig.submit(state::CommandType::Start, 2, true, 500.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Running);

    rig.analog.current = 10.1;
    rig.step(7);
    CHECK(rig.task.status().latched);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(!rig.actuation.enable.value);

    (void)rig.submit(state::CommandType::Start, 3, true, 500.0);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(rig.task.last_command_outcome().reason ==
          state::RejectionReason::InvalidState);

    (void)rig.submit(state::CommandType::Reset, 4);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Fault);
    CHECK(rig.task.status().latched);
    CHECK(rig.task.last_command_outcome().reason ==
          state::RejectionReason::SafetyBlocked);

    rig.analog.current = 2.0;
    rig.step(500);
    CHECK(rig.task.status().reset_available);
    (void)rig.submit(state::CommandType::Reset, 5);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Recovery ||
          rig.task.state_machine().state() == state::State::Disabled);
    rig.step(1);
    CHECK(rig.task.state_machine().state() == state::State::Disabled);
    CHECK(!rig.actuation.enable.value);
    CHECK(rig.task.state_machine().state() != state::State::Enabled);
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
