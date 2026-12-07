#pragma once

#include "controlcore/config/manager.hpp"
#include "controlcore/crypto/sha256.hpp"
#include "controlcore/diagnostics/alarm.hpp"
#include "controlcore/protection/limits.hpp"
#include "controlcore/state/command.hpp"

#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace controlcore::communication {

using TimeNs = std::int64_t;

// Transport-independent application messages. A transport (for example the
// approved Modbus RTU register profile) maps its own framing and integrity to
// this contract. The frame sequence supervises the link; command_sequence is
// the B16 business sequence and is never re-interpreted here.
enum class MessageKind : std::uint8_t {
    Heartbeat,
    Command,
    State,
    Measurements,
    Configuration,
    ConfigurationChange,
    Diagnostics,
    Alarm,
    Acknowledge,
    ResyncRequest,
    ResyncResponse
};

enum class MessageStatus : std::uint8_t {
    Accepted,
    Delivered,
    Invalid,
    Unauthorized,
    Duplicate,
    OutOfSequence,
    Stale,
    NotReady,
    Unsupported,
    Overflow,
    Rejected
};

enum class LinkState : std::uint8_t { Down, Connecting, Up };

[[nodiscard]] inline const char* message_kind_name(MessageKind kind) noexcept {
    switch (kind) {
        case MessageKind::Heartbeat: return "heartbeat";
        case MessageKind::Command: return "command";
        case MessageKind::State: return "state";
        case MessageKind::Measurements: return "measurements";
        case MessageKind::Configuration: return "configuration";
        case MessageKind::ConfigurationChange: return "configuration_change";
        case MessageKind::Diagnostics: return "diagnostics";
        case MessageKind::Alarm: return "alarm";
        case MessageKind::Acknowledge: return "acknowledge";
        case MessageKind::ResyncRequest: return "resync_request";
        case MessageKind::ResyncResponse: return "resync_response";
    }
    return "invalid";
}

[[nodiscard]] inline const char* message_status_name(MessageStatus status) noexcept {
    switch (status) {
        case MessageStatus::Accepted: return "accepted";
        case MessageStatus::Delivered: return "delivered";
        case MessageStatus::Invalid: return "invalid";
        case MessageStatus::Unauthorized: return "unauthorized";
        case MessageStatus::Duplicate: return "duplicate";
        case MessageStatus::OutOfSequence: return "out_of_sequence";
        case MessageStatus::Stale: return "stale";
        case MessageStatus::NotReady: return "not_ready";
        case MessageStatus::Unsupported: return "unsupported";
        case MessageStatus::Overflow: return "overflow";
        case MessageStatus::Rejected: return "rejected";
    }
    return "invalid";
}

// Commands, configuration changes and alarm acknowledgments are critical
// functions: they are inhibited when the link is not synchronized. Telemetry
// is non-critical and is marked stale rather than acted upon.
[[nodiscard]] inline bool is_critical(MessageKind kind) noexcept {
    return kind == MessageKind::Command ||
           kind == MessageKind::ConfigurationChange ||
           kind == MessageKind::Alarm ||
           kind == MessageKind::Acknowledge ||
           kind == MessageKind::ResyncRequest;
}

struct Message {
    MessageKind kind = MessageKind::Heartbeat;
    std::uint32_t frame_sequence = 0;
    TimeNs timestamp_ns = 0;
    std::string correlation;

    state::CommandType command = state::CommandType::Enable;
    std::uint32_t command_sequence = 0;
    double reference_rpm = 0.0;

    state::State device_state = state::State::Boot;
    bool protections_clear = true;
    bool supervision_valid = true;
    bool enable_permitted = true;
    bool configuration_valid = true;
    bool chain_verified = true;
    bool latched = false;

    double speed_rpm = 0.0;
    double measured_reference_rpm = 0.0;
    double current_a = 0.0;
    double bus_voltage_v = 0.0;
    double motor_temperature_c = 0.0;
    double power_temperature_c = 0.0;
    double duty = 0.0;

    std::uint64_t configuration_version = 0;
    std::string configuration_hash;

    std::uint64_t event_id = 0;
    std::uint64_t event_count = 0;
    std::string event_hash;
    std::string alarm_id;
    std::string code;
    protection::Severity severity = protection::Severity::Info;
    diagnostics::AlarmState alarm_state = diagnostics::AlarmState::Active;

    std::uint32_t acked_frame_sequence = 0;
    bool acknowledged_accepted = false;
    bool acknowledged_executed = false;
    bool acknowledged_verified = false;
    state::RejectionReason rejection = state::RejectionReason::None;

    std::vector<config::ParameterUpdate> updates;
    std::string reason;
    std::string authorization_id;
    bool operational_authorization = false;

    std::string integrity;
};

namespace detail {

inline void append_field(std::ostringstream& out, const std::string& value) {
    out << value.size() << ':' << value << ';';
}

}  // namespace detail

// Canonical SHA-256 integrity. The digest covers every semantic field but the
// integrity string itself; a transport may add its own CRC on top.
namespace detail {

[[nodiscard]] inline std::string message_integrity_payload(
    const Message& message, int precision) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(precision);
    out << "CONTROLCORE-COMM;" << static_cast<int>(message.kind) << ';'
        << message.frame_sequence << ';' << message.timestamp_ns << ';';
    detail::append_field(out, message.correlation);
    out << static_cast<int>(message.command) << ';'
        << message.command_sequence << ';' << message.reference_rpm << ';'
        << static_cast<int>(message.device_state) << ';'
        << message.protections_clear << ';' << message.supervision_valid << ';'
        << message.enable_permitted << ';' << message.configuration_valid << ';'
        << message.chain_verified << ';' << message.latched << ';'
        << message.speed_rpm << ';' << message.measured_reference_rpm << ';'
        << message.current_a << ';' << message.bus_voltage_v << ';'
        << message.motor_temperature_c << ';'
        << message.power_temperature_c << ';' << message.duty << ';'
        << message.configuration_version << ';';
    detail::append_field(out, message.configuration_hash);
    out << message.event_id << ';' << message.event_count << ';';
    detail::append_field(out, message.event_hash);
    detail::append_field(out, message.alarm_id);
    detail::append_field(out, message.code);
    out << static_cast<int>(message.severity) << ';'
        << static_cast<int>(message.alarm_state) << ';'
        << message.acked_frame_sequence << ';'
        << message.acknowledged_accepted << ';'
        << message.acknowledged_executed << ';'
        << message.acknowledged_verified << ';'
        << static_cast<int>(message.rejection) << ';';
    out << message.updates.size() << ';';
    for (const config::ParameterUpdate& update : message.updates) {
        out << static_cast<int>(update.parameter) << ',' << update.value << ';';
    }
    detail::append_field(out, message.reason);
    detail::append_field(out, message.authorization_id);
    out << message.operational_authorization;
    return out.str();
}

}  // namespace detail

// Current canonical form: 17 significant digits (max_digits10 for double)
// guarantees distinct finite doubles serialize distinctly.
[[nodiscard]] inline std::string message_integrity(const Message& message) {
    return crypto::sha256_hex(
        detail::message_integrity_payload(message, 17));
}

// Historical v1 form (6 significant digits). Retained only so evidence sealed
// before the precision change remains verifiable; new messages never use it.
[[nodiscard]] inline std::string message_integrity_v1(const Message& message) {
    return crypto::sha256_hex(
        detail::message_integrity_payload(message, 6));
}

inline void seal_message(Message& message) {
    message.integrity = message_integrity(message);
}

[[nodiscard]] inline bool verify_message(const Message& message) {
    if (message.integrity.empty()) return false;
    return message.integrity == message_integrity(message) ||
           message.integrity == message_integrity_v1(message);
}

}  // namespace controlcore::communication
