#pragma once

#include "controlcore/communication/link.hpp"
#include "controlcore/communication/message.hpp"
#include "controlcore/config/manager.hpp"
#include "controlcore/core/kernel.hpp"
#include "controlcore/diagnostics/task.hpp"
#include "controlcore/integration/control_task.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::communication {

struct CommunicationConfig {
    LinkConfig link{};
    TimeNs publish_period_ns = 100'000'000;
    bool stop_on_loss = true;
    std::size_t outbox_capacity = 64;

    void validate() const {
        link.validate();
        if (publish_period_ns <= 0 || outbox_capacity == 0) {
            throw std::invalid_argument(
                "invalid communication task configuration");
        }
    }
};

struct IngestResult {
    MessageStatus status = MessageStatus::Invalid;
    bool delivered = false;
    state::CommandOutcome command{};
    config::ChangeOutcome configuration{};
    bool alarm_acknowledged = false;
};

// B19 composition over B13-B18. It translates application messages into the
// existing B16 command arbiter, B17 configuration manager and B18 diagnostics
// contracts; it does not implement a second arbiter, validator or alarm store.
// Protections remain entirely inside B15 and do not depend on this task.
class CommunicationTask {
public:
    CommunicationTask(integration::ControlTask& control,
                      diagnostics::DiagnosticsTask* diagnostics = nullptr,
                      config::ConfigurationManager* configuration = nullptr,
                      CommunicationConfig config = {})
        : control_(control),
          diagnostics_(diagnostics),
          configuration_(configuration),
          config_(std::move(config)),
          link_(config_.link) {
        config_.validate();
        last_history_count_ = control_.commands().history_count();
    }

    void tick(TimeNs now_ns) {
        link_.tick(now_ns);
        if (link_.take_loss_event()) {
            transport_loss(now_ns, "application");
        }
        if (link_.take_recovery_event()) {
            transport_recovery(now_ns, "application");
        }

        const state::State current = control_.state_machine().state();
        if (current != state::State::Enabled &&
            current != state::State::Running) {
            remote_control_active_ = false;
        }

        process_command_outcomes(now_ns);

        if (link_.state() != LinkState::Up) return;
        if (now_ns - last_heartbeat_ns_ >= config_.link.heartbeat_ns) {
            last_heartbeat_ns_ = now_ns;
            Message heartbeat;
            heartbeat.kind = MessageKind::Heartbeat;
            heartbeat.correlation = "heartbeat";
            enqueue(std::move(heartbeat), now_ns);
        }
        if (now_ns - last_publish_ns_ >= config_.publish_period_ns) {
            last_publish_ns_ = now_ns;
            publish_snapshot(now_ns);
        }
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "communication", config_.publish_period_ns, 0, priority,
            [this](hal::TimeNs now_ns) { tick(now_ns); });
    }

    [[nodiscard]] IngestResult ingest(const Message& message, TimeNs now_ns) {
        IngestResult result;
        result.status = link_.receive(message, now_ns);
        if (result.status != MessageStatus::Accepted) return result;

        switch (message.kind) {
            case MessageKind::Heartbeat:
                result.delivered = true;
                return result;
            case MessageKind::ResyncRequest: {
                link_.mark_synchronized();
                publish_snapshot(now_ns);
                Message response;
                response.kind = MessageKind::ResyncResponse;
                response.correlation =
                    message.correlation.empty() ? "resync"
                                                : message.correlation;
                enqueue(std::move(response), now_ns);
                result.delivered = true;
                return result;
            }
            case MessageKind::Command:
                return ingest_command(message, now_ns, result);
            case MessageKind::ConfigurationChange:
                return ingest_configuration(message, now_ns, result);
            case MessageKind::Acknowledge:
                return ingest_alarm_acknowledgement(message, now_ns, result);
            case MessageKind::State:
            case MessageKind::Measurements:
            case MessageKind::Configuration:
            case MessageKind::Diagnostics:
            case MessageKind::Alarm:
            case MessageKind::ResyncResponse:
                result.status = MessageStatus::Unsupported;
                return result;
        }
        result.status = MessageStatus::Unsupported;
        return result;
    }

    // Used by the approved Modbus register profile. Modbus has no application
    // frame sequence, so the adapter supplies a monotonic command sequence and
    // B16 remains the only command validator.
    state::CommandOutcome submit_remote_command(state::CommandType type,
                                                double reference_rpm,
                                                std::uint32_t sequence,
                                                TimeNs now_ns) {
        state::Command command;
        command.type = type;
        command.source = state::CommandSource::Remote;
        command.authorized = session_.control_authorized(now_ns);
        command.sequence = sequence;
        command.timestamp_ns = now_ns;
        command.reference_rpm = reference_rpm;
        command.reference_valid = std::isfinite(reference_rpm);
        last_remote_sequence_ = std::max(last_remote_sequence_, sequence);
        return control_.submit_command(command, now_ns);
    }

    void set_session(config::Actor actor) { session_.set(std::move(actor)); }
    void clear_session() noexcept { session_.clear(); }
    [[nodiscard]] const RemoteSession& session() const noexcept {
        return session_;
    }

    void request_reconnect(TimeNs now_ns) { link_.request_reconnect(now_ns); }

    // Transport-independent loss handling. Both the application link and the
    // Modbus activity monitor call this path; protections never do.
    void transport_loss(TimeNs now_ns, const std::string& channel) {
        ++transport_losses_;
        const bool was_remote_controlled = remote_control_active_;
        remote_control_active_ = false;
        link_.invalidate_synchronization();

        const std::string correlation = "communication-loss:" + channel;
        if (diagnostics_ != nullptr) {
            (void)diagnostics_->alarms().activate(
                "communication_loss", protection::Severity::Warning,
                diagnostics::EventSource::Core, correlation, now_ns);
        }

        if (!config_.stop_on_loss || !was_remote_controlled) return;
        const state::State current = control_.state_machine().state();
        if (current != state::State::Enabled &&
            current != state::State::Running) {
            return;
        }
        state::Command stop;
        stop.type = state::CommandType::Stop;
        stop.source = state::CommandSource::Remote;
        stop.authorized = true;
        stop.sequence = next_loss_sequence();
        stop.timestamp_ns = now_ns;
        (void)control_.submit_command(stop, now_ns);
    }

    // Explicit application-link loss. Modbus keeps its own activity monitor
    // and calls transport_loss() directly.
    void application_link_loss(TimeNs now_ns) {
        const bool was_up = link_.state() != LinkState::Down;
        link_.force_down(now_ns);
        if (was_up) transport_loss(now_ns, "application");
    }

    void transport_recovery(TimeNs now_ns, const std::string& channel) {
        (void)channel;
        if (diagnostics_ == nullptr) return;
        diagnostics::Event event;
        event.timestamp_ns = now_ns;
        event.type = diagnostics::EventType::Recovery;
        event.severity = protection::Severity::Info;
        event.source = diagnostics::EventSource::Core;
        event.state = diagnostics::EventState::Resolved;
        event.code = "communication_recovered";
        event.cause = "link recovered; resynchronization required";
        event.context = "channel=" + channel;
        event.correlation = "communication-recovery:" + channel;
        (void)diagnostics_->log().append(std::move(event));
        (void)diagnostics_->alarms().resolve_code(
            "communication_loss", now_ns, "link recovered");
    }

    [[nodiscard]] std::vector<Message> drain_outbound() {
        std::vector<Message> result;
        result.reserve(outbox_.size());
        while (!outbox_.empty()) {
            result.push_back(std::move(outbox_.front()));
            outbox_.pop_front();
        }
        return result;
    }

    [[nodiscard]] const integration::MeasurementSnapshot& measurements()
        const noexcept {
        return control_.measurements();
    }
    [[nodiscard]] const protection::ProtectionOutput& status() const noexcept {
        return control_.status();
    }
    [[nodiscard]] state::State state() const noexcept {
        return control_.state_machine().state();
    }
    [[nodiscard]] const LinkSupervisor& link() const noexcept { return link_; }
    [[nodiscard]] bool synchronized() const noexcept {
        return link_.synchronized();
    }
    [[nodiscard]] bool remote_control_active() const noexcept {
        return remote_control_active_;
    }
    [[nodiscard]] std::size_t outbox_size() const noexcept {
        return outbox_.size();
    }
    [[nodiscard]] std::uint64_t dropped_outbound() const noexcept {
        return dropped_outbound_;
    }
    [[nodiscard]] std::uint64_t transport_losses() const noexcept {
        return transport_losses_;
    }
    [[nodiscard]] const CommunicationConfig& config() const noexcept {
        return config_;
    }

private:
    struct PendingAck {
        std::uint32_t command_sequence = 0;
        std::uint32_t frame_sequence = 0;
        std::string correlation;
    };

    IngestResult ingest_command(const Message& message, TimeNs now_ns,
                                IngestResult result) {
        if (!link_.synchronized()) {
            result.status = MessageStatus::NotReady;
            return result;
        }

        state::Command command;
        command.type = message.command;
        command.source = state::CommandSource::Remote;
        command.authorized = session_.control_authorized(now_ns);
        command.sequence = message.command_sequence;
        command.timestamp_ns = message.timestamp_ns;
        command.reference_rpm = message.reference_rpm;
        command.reference_valid = std::isfinite(message.reference_rpm);
        last_remote_sequence_ =
            std::max(last_remote_sequence_, message.command_sequence);

        pending_acks_.push_back(PendingAck{
            message.command_sequence, message.frame_sequence,
            message.correlation.empty()
                ? "command-" + std::to_string(message.command_sequence)
                : message.correlation});
        result.command = control_.submit_command(command, now_ns);
        result.delivered = result.command.validated;
        result.status = result.command.validated ? MessageStatus::Delivered
                                                 : MessageStatus::Rejected;
        if (!command.authorized) result.status = MessageStatus::Unauthorized;
        return result;
    }

    IngestResult ingest_configuration(const Message& message, TimeNs now_ns,
                                      IngestResult result) {
        if (!link_.synchronized()) {
            result.status = MessageStatus::NotReady;
            return result;
        }
        if (configuration_ == nullptr ||
            !session_.configuration_authorized(now_ns)) {
            result.status = MessageStatus::Unauthorized;
            return result;
        }
        config::ChangeRequest request;
        request.actor = session_.actor();
        request.reason = message.reason;
        request.authorization_id = message.authorization_id;
        request.authorized = !message.authorization_id.empty();
        request.operational_authorization =
            message.operational_authorization;
        request.updates = message.updates;
        request.current_state = control_.state_machine().state();
        request.now_ns = now_ns;
        result.configuration = configuration_->change(request);
        result.delivered = true;
        result.status = MessageStatus::Delivered;
        return result;
    }

    IngestResult ingest_alarm_acknowledgement(const Message& message,
                                              TimeNs now_ns,
                                              IngestResult result) {
        if (!link_.synchronized()) {
            result.status = MessageStatus::NotReady;
            return result;
        }
        if (diagnostics_ == nullptr ||
            !session_.control_authorized(now_ns)) {
            result.status = MessageStatus::Unauthorized;
            return result;
        }
        result.alarm_acknowledged = diagnostics_->acknowledge_alarm(
            message.alarm_id, session_.actor(), now_ns);
        result.delivered = result.alarm_acknowledged;
        result.status = result.alarm_acknowledged ? MessageStatus::Delivered
                                                  : MessageStatus::Rejected;
        return result;
    }

    void process_command_outcomes(TimeNs now_ns) {
        const std::size_t count = control_.commands().history_count();
        if (count - last_history_count_ > state::CommandArbiter::kHistory) {
            last_history_count_ = count - state::CommandArbiter::kHistory;
        }
        for (std::size_t i = last_history_count_; i < count; ++i) {
            const state::CommandOutcome& outcome =
                control_.commands().history()[
                    i % state::CommandArbiter::kHistory];
            if (outcome.source != state::CommandSource::Remote) continue;
            if (outcome.executed) {
                if (outcome.type == state::CommandType::Enable ||
                    outcome.type == state::CommandType::Start) {
                    remote_control_active_ = true;
                } else if (outcome.type == state::CommandType::Stop ||
                           outcome.type == state::CommandType::Disable ||
                           outcome.type == state::CommandType::Reset) {
                    remote_control_active_ = false;
                }
            }

            PendingAck pending;
            bool found = false;
            for (auto it = pending_acks_.begin(); it != pending_acks_.end();
                 ++it) {
                if (it->command_sequence == outcome.sequence) {
                    pending = *it;
                    pending_acks_.erase(it);
                    found = true;
                    break;
                }
            }

            Message ack;
            ack.kind = MessageKind::Acknowledge;
            ack.correlation = found
                                  ? pending.correlation
                                  : "command-" + std::to_string(outcome.sequence);
            ack.acked_frame_sequence = found ? pending.frame_sequence : 0;
            ack.command = outcome.type;
            ack.command_sequence = outcome.sequence;
            ack.acknowledged_accepted = outcome.accepted;
            ack.acknowledged_executed = outcome.executed;
            ack.acknowledged_verified = outcome.verified;
            ack.rejection = outcome.reason;
            if (link_.state() == LinkState::Up) {
                enqueue(std::move(ack), now_ns);
            }
        }
        last_history_count_ = count;
    }

    void publish_snapshot(TimeNs now_ns) {
        const state::State current = control_.state_machine().state();
        const protection::ProtectionOutput& status = control_.status();
        const integration::MeasurementSnapshot& measurement =
            control_.measurements();

        Message state_message;
        state_message.kind = MessageKind::State;
        state_message.correlation = "state-" + std::to_string(now_ns);
        state_message.device_state = current;
        state_message.protections_clear =
            !status.trip && !status.latched;
        state_message.supervision_valid = status.supervision_valid;
        state_message.enable_permitted = status.power_enable_permitted;
        state_message.configuration_valid = control_.configuration_valid();
        state_message.chain_verified = control_.chain_verified();
        state_message.latched = status.latched;
        state_message.code = diagnostics::state_name(current);
        enqueue(std::move(state_message), now_ns);

        Message measurements;
        measurements.kind = MessageKind::Measurements;
        measurements.correlation = "measurements-" + std::to_string(now_ns);
        measurements.speed_rpm = measurement.speed_rpm;
        measurements.measured_reference_rpm = measurement.reference_rpm;
        measurements.current_a = measurement.current_a;
        measurements.bus_voltage_v = measurement.bus_voltage_v;
        measurements.motor_temperature_c = measurement.motor_temperature_c;
        measurements.power_temperature_c = measurement.power_temperature_c;
        measurements.duty = measurement.duty;
        enqueue(std::move(measurements), now_ns);

        Message configuration;
        configuration.kind = MessageKind::Configuration;
        configuration.correlation = "configuration-" + std::to_string(now_ns);
        configuration.configuration_valid = control_.configuration_valid();
        if (configuration_ != nullptr) {
            configuration.configuration_version =
                configuration_->configuration().version();
            configuration.configuration_hash =
                configuration_->configuration().sha256();
        }
        enqueue(std::move(configuration), now_ns);

        Message diagnostics_message;
        diagnostics_message.kind = MessageKind::Diagnostics;
        diagnostics_message.correlation =
            "diagnostics-" + std::to_string(now_ns);
        if (diagnostics_ != nullptr) {
            diagnostics_message.event_id = diagnostics_->log().last_id();
            diagnostics_message.event_count = diagnostics_->log().size();
            diagnostics_message.event_hash = diagnostics_->log().last_hash();
        }
        enqueue(std::move(diagnostics_message), now_ns);

        if (diagnostics_ != nullptr) {
            for (const diagnostics::Alarm& alarm :
                 diagnostics_->alarms().alarms()) {
                if (!diagnostics::is_active(alarm)) continue;
                Message message;
                message.kind = MessageKind::Alarm;
                message.correlation = alarm.correlation;
                message.alarm_id = alarm.id;
                message.code = alarm.code;
                message.severity = alarm.severity;
                message.alarm_state = alarm.state;
                enqueue(std::move(message), now_ns);
            }
        }
    }

    void enqueue(Message message, TimeNs now_ns) {
        message.timestamp_ns = now_ns;
        message.frame_sequence = ++next_frame_sequence_;
        seal_message(message);
        if (outbox_.size() >= config_.outbox_capacity) {
            ++dropped_outbound_;
            return;
        }
        outbox_.push_back(std::move(message));
    }

    [[nodiscard]] std::uint32_t next_loss_sequence() noexcept {
        loss_stop_sequence_ =
            std::max(loss_stop_sequence_, last_remote_sequence_) + 1;
        if (loss_stop_sequence_ == 0) loss_stop_sequence_ = 1;
        last_remote_sequence_ = loss_stop_sequence_;
        return loss_stop_sequence_;
    }

    integration::ControlTask& control_;
    diagnostics::DiagnosticsTask* diagnostics_;
    config::ConfigurationManager* configuration_;
    CommunicationConfig config_;
    LinkSupervisor link_;
    RemoteSession session_;
    std::deque<Message> outbox_;
    std::vector<PendingAck> pending_acks_;
    std::uint32_t next_frame_sequence_ = 0;
    std::uint32_t last_remote_sequence_ = 0;
    std::uint32_t loss_stop_sequence_ = 0;
    std::size_t last_history_count_ = 0;
    bool remote_control_active_ = false;
    TimeNs last_heartbeat_ns_ = 0;
    TimeNs last_publish_ns_ = 0;
    std::uint64_t dropped_outbound_ = 0;
    std::uint64_t transport_losses_ = 0;
};

}  // namespace controlcore::communication
