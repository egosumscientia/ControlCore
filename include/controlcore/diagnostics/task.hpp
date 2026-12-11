#pragma once

#include "controlcore/config/manager.hpp"
#include "controlcore/diagnostics/alarm.hpp"
#include "controlcore/diagnostics/persistence.hpp"
#include "controlcore/integration/control_task.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::diagnostics {

[[nodiscard]] inline const char* state_name(state::State value) noexcept {
    switch (value) {
        case state::State::Boot: return "BOOT";
        case state::State::SelfTest: return "SELF_TEST";
        case state::State::Disabled: return "DISABLED";
        case state::State::Ready: return "READY";
        case state::State::Enabled: return "ENABLED";
        case state::State::Running: return "RUNNING";
        case state::State::Stopping: return "STOPPING";
        case state::State::Fault: return "FAULT";
        case state::State::Recovery: return "RECOVERY";
    }
    return "UNKNOWN";
}

[[nodiscard]] inline const char* transition_cause_name(
    state::TransitionCause value) noexcept {
    switch (value) {
        case state::TransitionCause::PowerOn: return "PowerOn";
        case state::TransitionCause::SelfTestPassed: return "SelfTestPassed";
        case state::TransitionCause::SelfTestFailed: return "SelfTestFailed";
        case state::TransitionCause::ConditionsVerified:
            return "ConditionsVerified";
        case state::TransitionCause::ConditionsLost: return "ConditionsLost";
        case state::TransitionCause::EnableCommand: return "EnableCommand";
        case state::TransitionCause::StartCommand: return "StartCommand";
        case state::TransitionCause::StopCommand: return "StopCommand";
        case state::TransitionCause::DisableCommand: return "DisableCommand";
        case state::TransitionCause::ProtectionFault: return "ProtectionFault";
        case state::TransitionCause::ChainFault: return "ChainFault";
        case state::TransitionCause::StopConfirmed: return "StopConfirmed";
        case state::TransitionCause::ResetCommand: return "ResetCommand";
        case state::TransitionCause::RecoveryComplete: return "RecoveryComplete";
    }
    return "Unknown";
}

[[nodiscard]] inline const char* command_type_name(
    state::CommandType value) noexcept {
    switch (value) {
        case state::CommandType::Enable: return "Enable";
        case state::CommandType::Start: return "Start";
        case state::CommandType::Stop: return "Stop";
        case state::CommandType::Disable: return "Disable";
        case state::CommandType::Reset: return "Reset";
    }
    return "Unknown";
}

[[nodiscard]] inline const char* command_rejection_name(
    state::RejectionReason value) noexcept {
    switch (value) {
        case state::RejectionReason::None: return "";
        case state::RejectionReason::InvalidFormat: return "InvalidFormat";
        case state::RejectionReason::Unauthorized: return "Unauthorized";
        case state::RejectionReason::Duplicate: return "Duplicate";
        case state::RejectionReason::Obsolete: return "Obsolete";
        case state::RejectionReason::OutOfSequence: return "OutOfSequence";
        case state::RejectionReason::Conflict: return "Conflict";
        case state::RejectionReason::InvalidState: return "InvalidState";
        case state::RejectionReason::SafetyBlocked: return "SafetyBlocked";
        case state::RejectionReason::QueueFull: return "QueueFull";
        case state::RejectionReason::ExecutionFailed: return "ExecutionFailed";
        case state::RejectionReason::VerificationFailed:
            return "VerificationFailed";
    }
    return "Unknown";
}

[[nodiscard]] inline const char* protection_name(
    protection::ProtectionId value) noexcept {
    switch (value) {
        case protection::ProtectionId::None: return "none";
        case protection::ProtectionId::OvercurrentPreventive:
            return "overcurrent_preventive";
        case protection::ProtectionId::OvercurrentTimed:
            return "overcurrent_timed";
        case protection::ProtectionId::OvercurrentInstantaneous:
            return "overcurrent_instantaneous";
        case protection::ProtectionId::Overvoltage: return "overvoltage";
        case protection::ProtectionId::Undervoltage: return "undervoltage";
        case protection::ProtectionId::MotorOvertemperatureWarning:
            return "motor_overtemperature_warning";
        case protection::ProtectionId::MotorOvertemperatureStop:
            return "motor_overtemperature_stop";
        case protection::ProtectionId::PowerOvertemperatureWarning:
            return "power_overtemperature_warning";
        case protection::ProtectionId::PowerOvertemperatureStop:
            return "power_overtemperature_stop";
        case protection::ProtectionId::MotorTemperatureInvalid:
            return "motor_temperature_invalid";
        case protection::ProtectionId::PowerTemperatureInvalid:
            return "power_temperature_invalid";
        case protection::ProtectionId::Stall: return "stall";
        case protection::ProtectionId::LoadLoss: return "load_loss";
        case protection::ProtectionId::Acceleration: return "acceleration";
        case protection::ProtectionId::Reversal: return "reversal";
        case protection::ProtectionId::FeedbackLoss: return "feedback_loss";
        case protection::ProtectionId::PowerLoss: return "power_loss";
        case protection::ProtectionId::SensorInvalid: return "sensor_invalid";
        case protection::ProtectionId::InternalFault: return "internal_fault";
        case protection::ProtectionId::EnableReadback: return "enable_readback";
        case protection::ProtectionId::StopNotConfirmed:
            return "stop_not_confirmed";
        case protection::ProtectionId::StartupFault: return "startup_fault";
        case protection::ProtectionId::Count: return "count";
    }
    return "unknown";
}

[[nodiscard]] inline const char* fault_code_name(
    protection::FaultCode value) noexcept {
    switch (value) {
        case protection::FaultCode::None: return "none";
        case protection::FaultCode::Encoder: return "encoder";
        case protection::FaultCode::Noise: return "noise";
        case protection::FaultCode::Undervoltage: return "undervoltage";
        case protection::FaultCode::Overvoltage: return "overvoltage";
        case protection::FaultCode::Overcurrent: return "overcurrent";
        case protection::FaultCode::ShortCircuit: return "short_circuit";
        case protection::FaultCode::OpenCircuit: return "open_circuit";
        case protection::FaultCode::Stall: return "stall";
        case protection::FaultCode::LoadLoss: return "load_loss";
        case protection::FaultCode::Timeout: return "timeout";
        case protection::FaultCode::Corruption: return "corruption";
        case protection::FaultCode::PowerLoss: return "power_loss";
        case protection::FaultCode::Overtemperature: return "overtemperature";
        case protection::FaultCode::SensorInvalid: return "sensor_invalid";
    }
    return "unknown";
}

// B18 composition over B13–B17. Diagnostics reads snapshots and never writes
// enablement, protection reset or state transitions. Alarm acknowledgment is
// strictly observational.
class DiagnosticsTask {
public:
    DiagnosticsTask(integration::ControlTask& task,
                    config::ConfigurationManager* configuration = nullptr,
                    DiagnosticsPersistence* persistence = nullptr,
                    hal::TimeNs period_ns = 100'000'000)
        : task_(task),
          configuration_(configuration),
          persistence_(persistence),
          log_(),
          alarms_(log_),
          period_ns_(period_ns) {}

    void tick(hal::TimeNs now_ns) {
        if (!initialized_) {
            last_transition_count_ =
                task_.state_machine().transitions_count();
            last_command_count_ = task_.commands().history_count();
            if (configuration_ != nullptr) {
                last_configuration_version_ =
                    configuration_->configuration().version();
                last_configuration_valid_ = configuration_->configuration_valid();
                last_degraded_ = configuration_->degraded();
            }
            initialized_ = true;
            append_state(task_.state_machine().last_transition());
        }

        process_transitions();
        process_commands();
        process_protection(now_ns);
        process_configuration(now_ns);
        (void)sync(now_ns);
    }

    bool sync(hal::TimeNs now_ns) {
        if (persistence_ == nullptr || !persistence_->available()) {
            return false;
        }
        bool ok = true;
        if (synced_events_ > log_.size()) synced_events_ = log_.size();
        if (synced_events_ < log_.size()) {
            const std::vector<Event> pending(
                log_.events().begin() + static_cast<std::ptrdiff_t>(synced_events_),
                log_.events().end());
            if (persistence_->append_events(pending)) {
                synced_events_ = log_.size();
            } else {
                ok = false;
            }
        }
        if (alarms_.revision() != synced_alarm_revision_) {
            if (persistence_->upsert_alarms(alarms_.alarms())) {
                synced_alarm_revision_ = alarms_.revision();
            } else {
                ok = false;
            }
        }
        last_sync_ns_ = now_ns;
        return ok;
    }

    void record_self_test(bool passed, hal::TimeNs now_ns,
                          const std::string& context = {}) {
        Event event;
        event.timestamp_ns = now_ns;
        event.type = EventType::SelfTest;
        event.severity = passed ? Severity::Info : Severity::Critical;
        event.source = EventSource::Diagnostics;
        event.state = EventState::Recorded;
        event.code = passed ? "self_test_passed" : "self_test_failed";
        event.cause = passed ? "diagnostic completed" : "diagnostic failed";
        event.context = context;
        event.correlation = "self-test";
        (void)log_.append(std::move(event));
    }

    bool acknowledge_alarm(const std::string& id,
                           const config::Actor& actor, hal::TimeNs now_ns) {
        const bool ok = alarms_.acknowledge(id, actor, now_ns);
        if (ok) (void)sync(now_ns);
        return ok;
    }

    bool resolve_alarm(const std::string& id, hal::TimeNs now_ns,
                       const std::string& cause = "condition cleared") {
        const bool ok = alarms_.resolve(id, now_ns, cause);
        if (ok) (void)sync(now_ns);
        return ok;
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "diagnostics", period_ns_, 0, priority,
            [this](hal::TimeNs now_ns) { tick(now_ns); });
    }

    [[nodiscard]] EventLog& log() noexcept { return log_; }
    [[nodiscard]] const EventLog& log() const noexcept { return log_; }
    [[nodiscard]] AlarmManager& alarms() noexcept { return alarms_; }
    [[nodiscard]] const AlarmManager& alarms() const noexcept {
        return alarms_;
    }
    [[nodiscard]] std::size_t pending_events() const noexcept {
        return log_.size() > synced_events_
                   ? log_.size() - synced_events_
                   : 0;
    }
    [[nodiscard]] hal::TimeNs period_ns() const noexcept { return period_ns_; }

private:
    void append_state(const state::Transition& transition) {
        Event event;
        event.timestamp_ns = transition.time_ns;
        event.type = EventType::StateTransition;
        event.severity = transition.to == state::State::Fault
                             ? Severity::Trip
                             : Severity::Info;
        event.source = EventSource::StateMachine;
        event.state = EventState::Recorded;
        event.code = "state_transition";
        event.cause = transition_cause_name(transition.cause);
        event.context = std::string("from=") + state_name(transition.from) +
                        ";to=" + state_name(transition.to);
        event.correlation = "state-" + std::to_string(transition.time_ns);
        (void)log_.append(std::move(event));
    }

    void process_transitions() {
        const std::size_t count = task_.state_machine().transitions_count();
        if (count - last_transition_count_ > state::StateMachine::kTransitionHistory) {
            last_transition_count_ =
                count - state::StateMachine::kTransitionHistory;
        }
        for (std::size_t i = last_transition_count_; i < count; ++i) {
            append_state(
                task_.state_machine().transitions()[i %
                                                     state::StateMachine::kTransitionHistory]);
        }
        last_transition_count_ = count;
    }

    void process_commands() {
        const std::size_t count = task_.commands().history_count();
        if (count - last_command_count_ > state::CommandArbiter::kHistory) {
            last_command_count_ = count - state::CommandArbiter::kHistory;
        }
        for (std::size_t i = last_command_count_; i < count; ++i) {
            const state::CommandOutcome& outcome =
                task_.commands().history()[i % state::CommandArbiter::kHistory];
            Event event;
            event.timestamp_ns = outcome.received_ns;
            event.type = EventType::Command;
            event.severity = outcome.accepted ? Severity::Info
                                              : Severity::Warning;
            event.source = EventSource::CommandArbiter;
            event.state = EventState::Recorded;
            event.code = command_type_name(outcome.type);
            event.cause = outcome.accepted ? "accepted"
                                           : command_rejection_name(outcome.reason);
            event.context = std::string("received=") +
                            std::to_string(outcome.received) +
                            ";validated=" + std::to_string(outcome.validated) +
                            ";accepted=" + std::to_string(outcome.accepted) +
                            ";executed=" + std::to_string(outcome.executed) +
                            ";verified=" + std::to_string(outcome.verified);
            event.correlation = "command-" + std::to_string(outcome.sequence);
            (void)log_.append(std::move(event));
        }
        last_command_count_ = count;
    }

    void process_protection(hal::TimeNs now_ns) {
        const protection::ProtectionOutput& status = task_.status();
        const std::string fault = fault_code_name(status.fault_code);
        const std::string protection_code =
            status.latched && status.latched_id != protection::ProtectionId::None
                ? protection_name(status.latched_id)
                : fault;

        if (status.latched &&
            (!last_latched_ || last_latched_id_ != status.latched_id)) {
            Event event;
            event.timestamp_ns = now_ns;
            event.type = EventType::Protection;
            event.severity = status.latched_id != protection::ProtectionId::None
                                 ? protection::severity_of(status.latched_id)
                                 : Severity::Trip;
            event.source = EventSource::Protection;
            event.state = EventState::Active;
            event.code = protection_code;
            event.cause = "protection latched";
            event.context = "fault=" + fault;
            event.correlation = "protection-" + protection_code + "-" +
                                std::to_string(now_ns);
            (void)log_.append(event);
            Event fault_event = event;
            fault_event.type = EventType::Fault;
            fault_event.cause = "fault latched";
            (void)log_.append(std::move(fault_event));
            last_latched_code_ = protection_code;
            last_latched_correlation_ = event.correlation;
            (void)alarms_.activate(protection_code, event.severity,
                                   EventSource::Protection,
                                   event.correlation, now_ns);
        } else if (!status.latched && last_latched_) {
            Event event;
            event.timestamp_ns = now_ns;
            event.type = EventType::Recovery;
            event.severity = Severity::Info;
            event.source = EventSource::Protection;
            event.state = EventState::Resolved;
            event.code = last_latched_code_;
            event.cause = "protection cleared";
            event.context = "fault=" + fault;
            event.correlation = last_latched_correlation_;
            (void)log_.append(event);
            (void)alarms_.resolve_code(last_latched_code_, now_ns,
                                       "protection cleared");
        }

        if (status.trip && !status.latched && !last_trip_) {
            Event event;
            event.timestamp_ns = now_ns;
            event.type = EventType::Protection;
            event.severity = Severity::Trip;
            event.source = EventSource::Protection;
            event.state = EventState::Active;
            event.code = fault;
            event.cause = "protection trip";
            event.context = "latched=false";
            event.correlation = "trip-" + fault + "-" + std::to_string(now_ns);
            (void)log_.append(event);
            last_trip_code_ = fault;
            (void)alarms_.activate(fault, Severity::Trip,
                                   EventSource::Protection, event.correlation,
                                   now_ns);
        } else if (!status.trip && last_trip_ && !status.latched) {
            (void)alarms_.resolve_code(last_trip_code_, now_ns,
                                       "trip cleared");
        }

        if (status.warning && !last_warning_) {
            Event event;
            event.timestamp_ns = now_ns;
            event.type = EventType::Protection;
            event.severity = Severity::Warning;
            event.source = EventSource::Protection;
            event.state = EventState::Active;
            event.code = "warning";
            event.cause = "protection warning";
            event.context = "fault=" + fault;
            event.correlation = "warning-" + std::to_string(now_ns);
            (void)log_.append(event);
            (void)alarms_.activate("warning", Severity::Warning,
                                   EventSource::Protection, event.correlation,
                                   now_ns);
        } else if (!status.warning && last_warning_) {
            (void)alarms_.resolve_code("warning", now_ns, "warning cleared");
        }

        last_latched_ = status.latched;
        last_latched_id_ = status.latched_id;
        last_trip_ = status.trip;
        last_warning_ = status.warning;
    }

    void process_configuration(hal::TimeNs now_ns) {
        if (configuration_ == nullptr) return;
        const std::uint64_t version =
            configuration_->configuration().version();
        const bool valid = configuration_->configuration_valid();
        const bool degraded = configuration_->degraded();
        if (version == last_configuration_version_ &&
            valid == last_configuration_valid_ && degraded == last_degraded_) {
            return;
        }
        Event event;
        event.timestamp_ns = now_ns;
        event.type = EventType::Configuration;
        event.severity = (valid && !degraded) ? Severity::Info
                                              : Severity::Warning;
        event.source = EventSource::Configuration;
        event.state = EventState::Recorded;
        event.code = "configuration";
        event.cause = !valid ? "invalid configuration"
                             : (degraded ? "degraded persistence"
                                         : "validated configuration");
        event.context = "version=" + std::to_string(version) +
                        ";valid=" + (valid ? "true" : "false") +
                        ";degraded=" + (degraded ? "true" : "false");
        event.correlation = "config-" + std::to_string(version);
        (void)log_.append(std::move(event));
        last_configuration_version_ = version;
        last_configuration_valid_ = valid;
        last_degraded_ = degraded;
    }

    integration::ControlTask& task_;
    config::ConfigurationManager* configuration_ = nullptr;
    DiagnosticsPersistence* persistence_ = nullptr;
    EventLog log_;
    AlarmManager alarms_;
    hal::TimeNs period_ns_;

    bool initialized_ = false;
    std::size_t last_transition_count_ = 0;
    std::size_t last_command_count_ = 0;
    bool last_latched_ = false;
    protection::ProtectionId last_latched_id_ =
        protection::ProtectionId::None;
    std::string last_latched_code_;
    std::string last_latched_correlation_;
    bool last_trip_ = false;
    std::string last_trip_code_;
    bool last_warning_ = false;
    std::uint64_t last_configuration_version_ = 0;
    bool last_configuration_valid_ = false;
    bool last_degraded_ = false;
    std::size_t synced_events_ = 0;
    std::uint64_t synced_alarm_revision_ = 0;
    hal::TimeNs last_sync_ns_ = 0;
};

}  // namespace controlcore::diagnostics
