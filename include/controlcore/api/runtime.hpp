#pragma once

#include "controlcore/api/family_runtime.hpp"
#include "controlcore/communication/task.hpp"
#include "controlcore/config/audit.hpp"
#include "controlcore/config/central.hpp"
#include "controlcore/config/manager.hpp"
#include "controlcore/config/storage.hpp"
#include "controlcore/diagnostics/task.hpp"
#include "controlcore/integration/configuration_task.hpp"
#include "controlcore/integration/control_task.hpp"
#include "controlcore/sequence/sfc_runtime.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::api {

// B20 laboratory runtime. It composes the approved B13-B19 contracts over a
// deterministic virtual bench. It adds no control, protection, configuration,
// diagnostic or communication logic: the API only observes and submits
// requests to those modules.
class Runtime {
public:
    Runtime() {
        const config::DualSlotStore::CommitResult commit =
            store_.commit(config::Configuration::defaults(1, 0));
        if (!commit.success) {
            throw std::runtime_error("unable to seed configuration");
        }
        const config::LoadOutcome load = configuration_task_.initialize(0);
        if (!load.valid) {
            throw std::runtime_error("unable to load configuration");
        }
        if (!family_.configure(manager_.configuration())) {
            throw std::runtime_error("unable to apply family configuration");
        }
        control_.boot(0, manager_.configuration_valid(), true);
        advance_ms(20);
        set_communication_available(true);
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> families()
        const {
        return family_.families();
    }

    [[nodiscard]] std::map<std::string, std::string> family_snapshot() const {
        return family_.snapshot();
    }

    // Family/variant selection is a B17 change: it is validated, authorized,
    // audited, persisted and applied through the composite target.
    std::map<std::string, std::string> family_select(
        const std::string& family, const std::string& variant,
        const std::string& identity, int role, const std::string& reason,
        const std::string& authorization_id) {
        const int family_value = family_code(family);
        const int variant_value = variant_code_of(variant);
        if (family_value < 0 || variant_value < 0) {
            throw std::invalid_argument("unknown family/variant");
        }
        config::ChangeRequest request;
        request.actor = make_actor(identity, role);
        request.reason = reason;
        request.authorization_id = authorization_id;
        request.authorized = !authorization_id.empty();
        request.current_state = control_.state_machine().state();
        request.now_ns = now_ns_;
        request.updates.push_back(
            {config::ParameterId::FamilyMotor, static_cast<double>(family_value)});
        request.updates.push_back(
            {config::ParameterId::FamilyVariant,
             static_cast<double>(variant_value)});
        const config::ChangeOutcome outcome = configuration_task_.submit(request);
        std::map<std::string, std::string> result;
        result["accepted"] = outcome.accepted() ? "true" : "false";
        result["rejection"] = config::rejection_name(outcome.rejection);
        if (outcome.accepted()) {
            advance_ms(1);
            result = family_.snapshot();
            result["accepted"] = "true";
            result["version"] = std::to_string(outcome.version);
            result["hash"] = outcome.configuration_hash;
        }
        return result;
    }

    [[nodiscard]] std::map<std::string, std::string> family_command(
        const std::string& type, double reference_rpm) {
        return family_.command(type, reference_rpm);
    }

    void family_advance_ms(int milliseconds) {
        family_.advance_ms(milliseconds);
    }

    void family_set_speed(double rpm) { family_.set_speed_reference(rpm); }
    void family_set_position(double position_rad) {
        family_.set_position_reference(position_rad);
    }
    void family_set_torque(double torque_nm) {
        family_.set_torque_reference(torque_nm);
    }
    void family_inject_fault(const std::string& fault, bool active) {
        family_.inject_fault(fault, active);
    }
    void family_clear_faults() { family_.clear_faults(); }
    [[nodiscard]] std::vector<std::map<std::string, std::string>>
    family_events() const {
        return family_.events();
    }
    [[nodiscard]] std::vector<std::map<std::string, std::string>>
    family_alarms() const {
        return family_.alarms();
    }
    bool family_acknowledge_alarm(const std::string& id,
                                  const std::string& identity, int role) {
        return family_.acknowledge_alarm(id, identity, role);
    }

    // Restores a previously persisted B17 frame (for example from PostgreSQL)
    // into the local dual-slot store and applies it with verification.
    bool import_configuration(const std::string& frame) {
        config::Configuration parsed;
        std::string error;
        if (!config::Configuration::parse_frame(frame, parsed, error)) {
            throw std::invalid_argument(error);
        }
        const config::DualSlotStore::CommitResult commit = store_.commit(parsed);
        if (!commit.success) return false;
        const config::LoadOutcome load = configuration_task_.initialize(now_ns_);
        if (!load.valid) return false;
        control_.set_configuration_valid(true);
        return true;
    }

    void advance_ms(int milliseconds) {
        if (milliseconds < 0) {
            throw std::invalid_argument("advance requires non-negative ms");
        }
        for (int i = 0; i < milliseconds; ++i) step_once();
    }

    void set_central_available(bool available) {
        central_.available_ = available;
        configuration_task_.tick(now_ns_);
    }

    void set_communication_available(bool available) {
        communication_available_ = available;
        if (!available) {
            communication_.application_link_loss(now_ns_);
            communication_.tick(now_ns_);
            (void)communication_.drain_outbound();
            return;
        }
        communication_.request_reconnect(now_ns_);
        send_heartbeat(now_ns_, true);
        communication_.tick(now_ns_);
        (void)communication_.drain_outbound();
    }

    // B21 virtual-bench fault injection. It changes only the HAL doubles; the
    // response is produced by the approved B14/B15/B16 logic.
    void inject_fault(const std::string& fault, bool active) {
        if (fault == "overcurrent") bench_overcurrent_ = active;
        else if (fault == "overvoltage") bench_overvoltage_ = active;
        else if (fault == "undervoltage") bench_undervoltage_ = active;
        else if (fault == "motor_overtemperature") bench_motor_over_ = active;
        else if (fault == "power_overtemperature") bench_power_over_ = active;
        else if (fault == "encoder_loss") bench_encoder_loss_ = active;
        else throw std::invalid_argument("unknown bench fault: " + fault);
        encoder_.set_valid(!bench_encoder_loss_);
    }

    void clear_bench_faults() {
        bench_overcurrent_ = false;
        bench_overvoltage_ = false;
        bench_undervoltage_ = false;
        bench_motor_over_ = false;
        bench_power_over_ = false;
        bench_encoder_loss_ = false;
        encoder_.set_valid(true);
    }

    // Submits through B16, then advances at most five cycles to capture
    // acceptance, execution and verification. No stage is inferred.
    std::map<std::string, std::string> command(const std::string& type,
                                               double reference_rpm) {
        state::Command request;
        request.type = command_type(type);
        request.source = state::CommandSource::Local;
        request.authorized = true;
        request.sequence = ++command_sequence_;
        request.timestamp_ns = now_ns_;
        request.reference_rpm = reference_rpm;
        request.reference_valid = std::isfinite(reference_rpm);
        state::CommandOutcome outcome =
            control_.submit_command(request, now_ns_);
        if (outcome.validated) {
            for (int i = 0; i < 5; ++i) {
                step_once();
                const state::CommandOutcome& latest =
                    control_.last_command_outcome();
                if (latest.sequence == request.sequence &&
                    (latest.executed || latest.reason !=
                                           state::RejectionReason::None)) {
                    outcome = latest;
                    break;
                }
            }
        }
        std::map<std::string, std::string> result;
        result["type"] = type;
        result["requested"] = "true";
        result["validated"] = outcome.validated ? "true" : "false";
        result["accepted"] = outcome.accepted ? "true" : "false";
        result["executed"] = outcome.executed ? "true" : "false";
        result["verified"] = outcome.verified ? "true" : "false";
        result["reason"] = diagnostics::command_rejection_name(outcome.reason);
        result["sequence"] = std::to_string(outcome.sequence);
        return result;
    }

    bool acknowledge_alarm(const std::string& id, const std::string& identity,
                           int role) {
        config::Actor actor = make_actor(identity, role);
        const bool ok = diagnostics_.acknowledge_alarm(id, actor, now_ns_);
        if (ok) advance_ms(1);
        return ok;
    }

    // Decoupled B45 -> B18 ingestion. These methods only append to the B18
    // event log and alarm registry; they never touch the control cycle,
    // protection latches, enablement or the state machine.
    std::string record_external_event(const std::string& code,
                                      const std::string& cause,
                                      const std::string& correlation,
                                      const std::string& context = "") {
        diagnostics::Event event;
        event.timestamp_ns = now_ns_;
        event.type = diagnostics::EventType::StateTransition;
        event.severity = external_severity("info");
        event.source = diagnostics::EventSource::Diagnostics;
        event.state = diagnostics::EventState::Recorded;
        event.code = code;
        event.cause = cause;
        event.context = context;
        event.correlation = correlation;
        const diagnostics::Event stored = diagnostics_.log().append(std::move(event));
        return std::to_string(stored.id);
    }

    std::string record_external_alarm(const std::string& code,
                                      const std::string& cause,
                                      const std::string& correlation,
                                      const std::string& severity = "trip") {
        const diagnostics::Alarm* alarm = diagnostics_.alarms().activate(
            code, external_severity(severity),
            diagnostics::EventSource::Diagnostics, correlation, now_ns_, cause);
        return alarm == nullptr ? std::string() : alarm->id;
    }

    bool resolve_external_alarm(const std::string& id,
                                const std::string& cause = "condition cleared") {
        return diagnostics_.alarms().resolve(id, now_ns_, cause);
    }

    // ---- B45 native L2 SFC runtime ---------------------------------------
    bool sfc_load(const sequence::SfcPlan& plan) {
        if (sfc_.running()) return false;
        return sfc_.load(plan);
    }
    void sfc_unload() {
        if (!sfc_.running()) {
            sfc_.unload();
        }
    }
    bool sfc_start() {
        if (!sfc_.loaded() || sfc_.running()) return false;
        if (!sfc_protections_clear()) {
            sfc_.force_safe(sequence::SfcSafeReason::Protection);
            sfc_raise_safe_alarm(sequence::SfcSafeReason::Protection);
            return false;
        }
        if (!sfc_.start(now_ns_)) return false;
        if (!sfc_alarm_id_.empty()) {
            (void)resolve_external_alarm(sfc_alarm_id_, "SFC L2 restarted");
            sfc_alarm_id_.clear();
        }
        record_external_event("B45_L2_START", "start", sfc_correlation(),
                              "sequence=" + sfc_.sequence_id());
        return true;
    }
    bool sfc_stop() {
        if (!sfc_.running()) return false;
        sfc_.stop();
        if (!sfc_alarm_id_.empty()) {
            (void)resolve_external_alarm(sfc_alarm_id_, "SFC L2 stopped");
            sfc_alarm_id_.clear();
        }
        record_external_event("B45_L2_STOP", "stop", sfc_correlation(),
                              "sequence=" + sfc_.sequence_id());
        return true;
    }
    bool sfc_abort() {
        if (!sfc_.running()) return false;
        sfc_.force_safe(sequence::SfcSafeReason::Abort);
        sfc_raise_safe_alarm(sequence::SfcSafeReason::Abort);
        return true;
    }
    [[nodiscard]] bool sfc_loaded() const noexcept { return sfc_.loaded(); }
    [[nodiscard]] bool sfc_running() const noexcept { return sfc_.running(); }
    [[nodiscard]] sequence::SfcSnapshot sfc_snapshot() const {
        return sfc_.snapshot();
    }
    [[nodiscard]] std::vector<sequence::SfcHistoryRecord> sfc_history(
        std::size_t limit = sequence::kMaxHistory) const {
        return sfc_.history(limit);
    }
    bool sfc_set_input_number(const std::string& name, double value) {
        sequence::SfcValue item;
        item.kind = sequence::SfcValueKind::Number;
        item.number = value;
        item.valid = std::isfinite(value);
        return sfc_.set_input(name, item);
    }
    bool sfc_set_input_bool(const std::string& name, bool value) {
        sequence::SfcValue item;
        item.kind = sequence::SfcValueKind::Boolean;
        item.flag = value;
        item.valid = true;
        return sfc_.set_input(name, item);
    }
    bool sfc_set_input_text(const std::string& name, const std::string& value) {
        return sfc_.set_input_text(name, value);
    }
    bool sfc_set_input_invalid(const std::string& name) {
        sequence::SfcValue item;
        item.kind = sequence::SfcValueKind::Number;
        item.number = 0.0;
        item.valid = false;
        return sfc_.set_input(name, item);
    }

    std::map<std::string, std::string> change_configuration(
        const std::map<std::string, double>& updates, const std::string& identity,
        int role, const std::string& reason,
        const std::string& authorization_id, bool operational) {
        config::ChangeRequest request;
        request.actor = make_actor(identity, role);
        request.reason = reason;
        request.authorization_id = authorization_id;
        request.authorized = !authorization_id.empty();
        request.operational_authorization = operational;
        request.current_state = control_.state_machine().state();
        request.now_ns = now_ns_;
        for (const auto& [key, value] : updates) {
            const config::ParameterId id = config::parameter_from_key(key);
            if (id == config::ParameterId::None) {
                throw std::invalid_argument("unknown parameter: " + key);
            }
            request.updates.push_back({id, value});
        }
        const config::ChangeOutcome outcome = configuration_task_.submit(request);
        if (outcome.accepted()) advance_ms(1);
        std::map<std::string, std::string> result;
        result["accepted"] = outcome.accepted() ? "true" : "false";
        result["rejection"] = config::rejection_name(outcome.rejection);
        result["version"] = std::to_string(outcome.version);
        result["hash"] = outcome.configuration_hash;
        result["audit_entries"] = std::to_string(outcome.audit_entries);
        return result;
    }

    std::map<std::string, std::string> validate_configuration(
        const std::map<std::string, double>& updates) {
        config::Configuration candidate = configuration_task_.manager()
                                              .configuration();
        for (const auto& [key, value] : updates) {
            const config::ParameterId id = config::parameter_from_key(key);
            if (id == config::ParameterId::None) {
                throw std::invalid_argument("unknown parameter: " + key);
            }
            candidate.set(id, value);
        }
        const config::ValidationResult validation = candidate.validate();
        std::map<std::string, std::string> result;
        result["valid"] = validation.valid() ? "true" : "false";
        std::string issues;
        for (const config::ValidationIssue& issue : validation.issues) {
            if (!issues.empty()) issues += "; ";
            issues += config::descriptor(issue.parameter).key;
            issues += ": ";
            issues += issue.message;
        }
        result["issues"] = issues;
        return result;
    }

    [[nodiscard]] std::map<std::string, std::string> snapshot() {
        const integration::MeasurementSnapshot& measurement =
            control_.measurements();
        const protection::ProtectionOutput& status = control_.status();
        std::map<std::string, std::string> result;
        result["state"] = diagnostics::state_name(
            control_.state_machine().state());
        result["state_code"] = std::to_string(
            static_cast<int>(control_.state_machine().state()));
        result["configuration_valid"] =
            control_.configuration_valid() ? "true" : "false";
        result["configuration_version"] = std::to_string(
            configuration_task_.manager().configuration().version());
        result["configuration_hash"] =
            configuration_task_.manager().configuration().sha256();
        result["protections_clear"] =
            (!status.trip && !status.latched) ? "true" : "false";
        result["latched"] = status.latched ? "true" : "false";
        result["latched_id"] =
            diagnostics::protection_name(status.latched_id);
        result["fault_code"] = diagnostics::fault_code_name(status.fault_code);
        result["supervision_valid"] =
            status.supervision_valid ? "true" : "false";
        result["enable_permitted"] =
            status.power_enable_permitted ? "true" : "false";
        result["stop_confirmed"] = status.stop_confirmed ? "true" : "false";
        result["stop_not_confirmed"] =
            status.stop_not_confirmed ? "true" : "false";
        result["speed_known"] = status.speed_known ? "true" : "false";
        result["speed_rpm"] = number(measurement.speed_rpm);
        result["speed_valid"] = measurement.speed_valid ? "true" : "false";
        result["speed_status"] = measurement_status_name(
            control_.supervised().measurement().status);
        result["reference_rpm"] = number(measurement.reference_rpm);
        result["target_rpm"] = number(measurement.target_rpm);
        result["current_a"] = number(measurement.current_a);
        result["current_valid"] = measurement.current_valid ? "true" : "false";
        result["current_status"] =
            sample_status_name(control_.health().current().status);
        result["bus_voltage_v"] = number(measurement.bus_voltage_v);
        result["bus_valid"] = measurement.bus_valid ? "true" : "false";
        result["bus_status"] =
            sample_status_name(control_.health().bus().status);
        result["motor_temperature_c"] =
            number(measurement.motor_temperature_c);
        result["motor_temperature_valid"] =
            measurement.motor_temperature_valid ? "true" : "false";
        result["motor_temperature_status"] = sample_status_name(
            control_.health().motor_temperature().status);
        result["power_temperature_c"] =
            number(measurement.power_temperature_c);
        result["power_temperature_valid"] =
            measurement.power_temperature_valid ? "true" : "false";
        result["power_temperature_status"] = sample_status_name(
            control_.health().power_temperature().status);
        result["duty"] = number(measurement.duty);
        result["communication_available"] =
            communication_available_ ? "true" : "false";
        result["communication_up"] =
            communication_.link().state() == communication::LinkState::Up
                ? "true"
                : "false";
        result["communication_synchronized"] =
            communication_.synchronized() ? "true" : "false";
        result["communication_losses"] =
            std::to_string(communication_.transport_losses());
        result["central_available"] =
            central_.available_ ? "true" : "false";
        result["repository_available"] =
            configuration_task_.manager().repository_available() ? "true"
                                                                 : "false";
        result["degraded"] =
            configuration_task_.manager().degraded() ? "true" : "false";
        result["time_ns"] = std::to_string(now_ns_);
        result["command_sequence"] = std::to_string(command_sequence_);
        result["bench_fault"] = active_bench_fault();
        return result;
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>>
    parameters() {
        std::vector<std::map<std::string, std::string>> result;
        const config::Configuration& configuration =
            configuration_task_.manager().configuration();
        for (const config::ParameterDescriptor& descriptor :
             config::kParameters) {
            std::map<std::string, std::string> item;
            item["key"] = descriptor.key;
            item["unit"] = descriptor.unit;
            item["criticality"] = config::criticality_name(
                descriptor.criticality);
            item["minimum"] = number(descriptor.minimum);
            item["maximum"] = number(descriptor.maximum);
            item["default"] = number(descriptor.default_value);
            item["value"] = number(configuration.value(descriptor.id));
            result.push_back(std::move(item));
        }
        return result;
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> events()
        const {
        std::vector<std::map<std::string, std::string>> result;
        for (const diagnostics::Event& event : diagnostics_.log().events()) {
            std::map<std::string, std::string> item;
            item["id"] = std::to_string(event.id);
            item["timestamp_ns"] = std::to_string(event.timestamp_ns);
            item["type"] = std::to_string(static_cast<int>(event.type));
            item["severity"] = std::to_string(static_cast<int>(event.severity));
            item["source"] = std::to_string(static_cast<int>(event.source));
            item["state"] = std::to_string(static_cast<int>(event.state));
            item["code"] = event.code;
            item["cause"] = event.cause;
            item["context"] = event.context;
            item["correlation"] = event.correlation;
            item["previous_hash"] = event.previous_hash;
            item["entry_hash"] = event.entry_hash;
            result.push_back(std::move(item));
        }
        return result;
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> alarms()
        const {
        std::vector<std::map<std::string, std::string>> result;
        for (const diagnostics::Alarm& alarm :
             diagnostics_.alarms().alarms()) {
            std::map<std::string, std::string> item;
            item["id"] = alarm.id;
            item["code"] = alarm.code;
            item["severity"] = std::to_string(static_cast<int>(alarm.severity));
            item["source"] = std::to_string(static_cast<int>(alarm.source));
            item["state"] = std::to_string(static_cast<int>(alarm.state));
            item["activated_ns"] = std::to_string(alarm.activated_ns);
            item["acknowledged_ns"] = std::to_string(alarm.acknowledged_ns);
            item["resolved_ns"] = std::to_string(alarm.resolved_ns);
            item["correlation"] = alarm.correlation;
            result.push_back(std::move(item));
        }
        return result;
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> audit() {
        std::vector<std::map<std::string, std::string>> result;
        for (const config::AuditRecord& record :
             configuration_task_.manager().audit().records()) {
            std::map<std::string, std::string> item;
            item["sequence"] = std::to_string(record.sequence);
            item["kind"] = std::to_string(static_cast<int>(record.kind));
            item["timestamp_ns"] = std::to_string(record.timestamp_ns);
            item["change_id"] = std::to_string(record.change_id);
            item["actor"] = record.actor;
            item["role"] = std::to_string(static_cast<int>(record.role));
            item["authorization_id"] = record.authorization_id;
            item["reason"] = record.reason;
            item["parameter"] = record.parameter;
            item["criticality"] =
                std::to_string(static_cast<int>(record.criticality));
            item["has_values"] = record.has_values ? "true" : "false";
            item["previous_value"] = number(record.previous_value);
            item["new_value"] = number(record.new_value);
            item["previous_version"] =
                std::to_string(record.previous_version);
            item["new_version"] = std::to_string(record.new_version);
            item["configuration_hash"] = record.configuration_hash;
            item["validation"] =
                std::to_string(static_cast<int>(record.validation));
            item["application"] =
                std::to_string(static_cast<int>(record.application));
            item["result"] = std::to_string(static_cast<int>(record.result));
            item["rejection"] = record.rejection;
            item["previous_hash"] = record.previous_hash;
            item["entry_hash"] = record.entry_hash;
            result.push_back(std::move(item));
        }
        return result;
    }

    // Snapshot used by the API-owned PostgreSQL repository. The core never
    // connects to PostgreSQL; this data is read by the L3 process.
    [[nodiscard]] std::map<std::string, std::vector<std::map<std::string,
                                                            std::string>>>
    persistence_data() {
        std::map<std::string, std::vector<std::map<std::string, std::string>>>
            result;
        result["configurations"] = configuration_frames();
        result["audit"] = audit();
        result["events"] = events();
        for (auto& item : family_.events()) {
            result["events"].push_back(std::move(item));
        }
        auto alarms_data = alarms();
        for (auto& item : family_.alarms()) {
            alarms_data.push_back(std::move(item));
        }
        result["alarms"] = std::move(alarms_data);
        return result;
    }

private:
    [[nodiscard]] bool sfc_protections_clear() const {
        const protection::ProtectionOutput& status = control_.status();
        const state::State current = control_.state_machine().state();
        return !status.trip && !status.latched && !control_.chain_fault() &&
               current != state::State::Fault &&
               current != state::State::Recovery;
    }

    [[nodiscard]] std::string sfc_correlation() const {
        return "b45-l2:" + sfc_.run_id();
    }

    static const char* sfc_reason_code(sequence::SfcSafeReason reason) {
        switch (reason) {
            case sequence::SfcSafeReason::Protection: return "B45_L2_PROTECTION";
            case sequence::SfcSafeReason::Watchdog: return "B45_L2_WATCHDOG";
            case sequence::SfcSafeReason::TimeRegression: return "B45_L2_TIME_REGRESSION";
            case sequence::SfcSafeReason::CommandSaturation: return "B45_L2_COMMAND_SATURATION";
            case sequence::SfcSafeReason::ExpressionError: return "B45_L2_EXPRESSION";
            case sequence::SfcSafeReason::Abort: return "B45_L2_ABORT";
            case sequence::SfcSafeReason::LoadInvalid: return "B45_L2_LOAD_INVALID";
            case sequence::SfcSafeReason::None: return "B45_L2_SAFE";
        }
        return "B45_L2_SAFE";
    }

    void sfc_raise_safe_alarm(sequence::SfcSafeReason reason) {
        const std::string code = sfc_reason_code(reason);
        const std::string id = record_external_alarm(
            code, "SFC L2 safe state", sfc_correlation(), "trip");
        if (!id.empty()) sfc_alarm_id_ = id;
        record_external_event(code, "safe", sfc_correlation(),
                              "sequence=" + sfc_.sequence_id());
    }

    bool submit_sfc_command(sequence::SfcCommand command) {
        state::Command request;
        switch (command) {
            case sequence::SfcCommand::Enable: request.type = state::CommandType::Enable; break;
            case sequence::SfcCommand::Start: request.type = state::CommandType::Start; break;
            case sequence::SfcCommand::Stop: request.type = state::CommandType::Stop; break;
            case sequence::SfcCommand::Disable: request.type = state::CommandType::Disable; break;
            case sequence::SfcCommand::Reset: request.type = state::CommandType::Reset; break;
            case sequence::SfcCommand::None: return true;
        }
        request.source = state::CommandSource::Remote;
        request.authorized = true;
        request.sequence = ++sfc_command_sequence_;
        request.timestamp_ns = now_ns_;
        request.reference_rpm = 0.0;
        request.reference_valid = true;
        const state::CommandOutcome outcome = control_.submit_command(request, now_ns_);
        sfc_.record_command_result(outcome.validated);
        if (!outcome.validated) {
            sfc_.force_safe(sequence::SfcSafeReason::CommandSaturation);
            sfc_raise_safe_alarm(sequence::SfcSafeReason::CommandSaturation);
            return false;
        }
        return true;
    }

    void scan_sfc() {
        if (!sfc_.running()) return;
        const sequence::SfcScanResult result = sfc_.scan(
            now_ns_, sfc_protections_clear(),
            control_.state_machine().state() == state::State::Fault);
        const std::string correlation = sfc_correlation();
        for (std::uint8_t index = 0; index < result.fired_count; ++index) {
            const std::string transition =
                sfc_.transition_id(result.fired_transition[index]);
            record_external_event("B45_L2_TRANSITION", transition, correlation,
                                  "sequence=" + sfc_.sequence_id());
        }
        if (result.safe_entered) {
            sfc_raise_safe_alarm(result.safe_reason);
        }
        if (result.stop_requested) {
            (void)submit_sfc_command(sequence::SfcCommand::Stop);
        }
        for (std::uint8_t index = 0; index < result.command_count; ++index) {
            if (!submit_sfc_command(result.commands[index].command)) break;
        }
    }

    class VirtualPwm final : public drivers::PwmOutput {
    public:
        drivers::DriverError set_duty_permille(std::uint16_t duty) override {
            duty_ = duty;
            return drivers::DriverError::None;
        }
        drivers::DriverError set_enabled(bool enabled) override {
            enabled_ = enabled;
            return drivers::DriverError::None;
        }
        [[nodiscard]] drivers::DriverError status() const override {
            return drivers::DriverError::None;
        }
        std::uint16_t duty_ = 500;
        bool enabled_ = false;
    };

    class VirtualLine final : public drivers::DigitalLine {
    public:
        explicit VirtualLine(bool value) : value_(value) {}
        drivers::DriverError write(bool high) override {
            value_ = high;
            return drivers::DriverError::None;
        }
        drivers::DriverError read(bool& high) override {
            high = value_;
            return drivers::DriverError::None;
        }
        bool value_;
    };

    class VirtualActuation final : public hal::Actuation {
    public:
        VirtualActuation() : enable_(false), fault_(false) {}
        drivers::PwmOutput& pwm() override { return pwm_; }
        drivers::DigitalLine& enable_line() override { return enable_; }
        drivers::DigitalLine& fault_line() override { return fault_; }

    private:
        VirtualPwm pwm_;
        VirtualLine enable_;
        VirtualLine fault_;
    };

    class VirtualAnalog final : public hal::AnalogInput {
    public:
        drivers::DriverError start_conversion(int) override {
            return drivers::DriverError::None;
        }
        drivers::DriverError read(int channel,
                                  hal::AnalogSample& sample) override {
            sample = hal::AnalogSample{};
            sample.valid = true;
            switch (channel) {
                case 0: sample.voltage = bus_voltage_v; break;
                case 1: sample.voltage = current_a; break;
                case 2: sample.voltage = motor_temperature_c; break;
                case 3: sample.voltage = power_temperature_c; break;
                default: sample.valid = false; break;
            }
            return drivers::DriverError::None;
        }
        double bus_voltage_v = 24.0;
        double current_a = 1.5;
        double motor_temperature_c = 32.0;
        double power_temperature_c = 34.0;
    };

    class VirtualEncoder final : public hal::EncoderInput {
    public:
        drivers::DriverError read(hal::EncoderSample& sample) override {
            sample = hal::EncoderSample{};
            if (!valid_) return drivers::DriverError::IntegrityError;
            sample.count = count_;
            sample.delta = count_ - last_count_;
            last_count_ = count_;
            sample.direction = sample.delta > 0 ? 1 : (sample.delta < 0 ? -1 : 0);
            sample.valid = true;
            return drivers::DriverError::None;
        }
        void advance(double dt_s) {
            if (!valid_) return;
            position_counts_ += speed_rpm_ / 60.0 * 4000.0 * dt_s;
            count_ = static_cast<std::int32_t>(std::llround(position_counts_));
        }
        void set_speed(double rpm) { speed_rpm_ = rpm; }
        void set_valid(bool valid) { valid_ = valid; }
        double speed_rpm_ = 0.0;
        bool valid_ = true;
        double position_counts_ = 0.0;
        std::int32_t count_ = 0;
        std::int32_t last_count_ = 0;
    };

    class CompositeTarget final : public config::RuntimeConfigurationTarget {
    public:
        CompositeTarget(integration::ControlTaskRuntimeTarget& control,
                        FamilyRuntime& family)
            : control_target_(control), family_(family) {}

        [[nodiscard]] state::State state() const override {
            return control_target_.state();
        }
        bool apply(const config::Configuration& configuration) override {
            return control_target_.apply(configuration) &&
                   family_.configure(configuration);
        }
        bool verify(const config::Configuration& configuration) override {
            return control_target_.verify(configuration) &&
                   family_.verify(configuration);
        }
        void set_configuration_valid(bool valid) override {
            control_target_.set_configuration_valid(valid);
        }

    private:
        integration::ControlTaskRuntimeTarget& control_target_;
        FamilyRuntime& family_;
    };

    class AvailabilityCentral final : public config::CentralPersistence {
    public:
        [[nodiscard]] bool available() override {
            return available_ && memory_.available();
        }
        bool persist_change(
            const config::Configuration& configuration,
            const std::vector<config::AuditRecord>& audit) override {
            return available() && memory_.persist_change(configuration, audit);
        }
        bool append_audit(const config::AuditRecord& record) override {
            return available() && memory_.append_audit(record);
        }
        bool load_latest(config::Configuration& output) override {
            return available() && memory_.load_latest(output);
        }
        bool available_ = true;

    private:
        config::MemoryCentralPersistence memory_;
    };

    [[nodiscard]] static protection::Severity external_severity(
        const std::string& severity) {
        if (severity == "info") return protection::Severity::Info;
        if (severity == "warning") return protection::Severity::Warning;
        if (severity == "critical") return protection::Severity::Critical;
        return protection::Severity::Trip;
    }

    [[nodiscard]] static state::CommandType command_type(
        const std::string& type) {
        if (type == "enable") return state::CommandType::Enable;
        if (type == "start") return state::CommandType::Start;
        if (type == "stop") return state::CommandType::Stop;
        if (type == "disable") return state::CommandType::Disable;
        if (type == "reset") return state::CommandType::Reset;
        throw std::invalid_argument("unknown command type: " + type);
    }

    [[nodiscard]] static int family_code(const std::string& family) {
        if (family == "dc") return 0;
        if (family == "bldc") return 1;
        if (family == "pmsm") return 2;
        if (family == "induction") return 3;
        if (family == "synchronous") return 4;
        if (family == "stepper") return 5;
        if (family == "srm") return 6;
        return -1;
    }

    [[nodiscard]] static int variant_code_of(const std::string& variant) {
        static const char* names[] = {
            "pmdc", "separately_excited", "shunt", "series",
            "trapezoidal", "spm", "ipm", "squirrel_cage", "wound_rotor",
            "salient", "cylindrical", "hybrid", "permanent_magnet",
            "variable_reluctance", "analytic_map", "tabulated_map"};
        for (int i = 0; i < 16; ++i) {
            if (variant == names[i]) return i;
        }
        return -1;
    }

    [[nodiscard]] static config::Actor make_actor(const std::string& identity,
                                                 int role) {
        config::Actor actor;
        actor.identity = identity;
        actor.role = static_cast<config::Role>(std::clamp(role, 0, 3));
        return actor;
    }

    [[nodiscard]] static std::string number(double value) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(17) << value;
        return out.str();
    }

    [[nodiscard]] static integration::SupervisionSensorConfig
    supervision_sensors() {
        integration::SupervisionSensorConfig sensors;
        sensors.bus_voltage_channel = 0;
        sensors.current_channel = 1;
        sensors.motor_temperature_channel = 2;
        sensors.power_temperature_channel = 3;
        return sensors;
    }

    // The virtual bench synthesizes current from duty; it is not a physical
    // measurement and cannot satisfy B15 current coherence. Coherence stays
    // enabled in production and remains a B15 responsibility.
    [[nodiscard]] static protection::SensorHealthConfig sensor_health() {
        protection::SensorHealthConfig health;
        health.enable_current_coherence = false;
        return health;
    }

    [[nodiscard]] static std::string sample_status_name(
        protection::SampleStatus status) {
        switch (status) {
            case protection::SampleStatus::Fresh: return "valid";
            case protection::SampleStatus::Stale: return "stale";
            case protection::SampleStatus::Invalid: return "invalid";
            case protection::SampleStatus::Implausible: return "invalid";
            case protection::SampleStatus::Disabled: return "unknown";
        }
        return "unknown";
    }

    [[nodiscard]] static std::string measurement_status_name(
        motion::MeasurementStatus status) {
        switch (status) {
            case motion::MeasurementStatus::Ok: return "valid";
            case motion::MeasurementStatus::NoEdges: return "unknown";
            case motion::MeasurementStatus::BelowResolution: return "unknown";
            case motion::MeasurementStatus::Stale: return "stale";
            case motion::MeasurementStatus::Invalid: return "invalid";
        }
        return "unknown";
    }

    void step_once() {
        now_ns_ += 1'000'000;
        advance_plant();
        (void)control_.update(now_ns_);
        scan_sfc();
        service_communication();
        communication_.tick(now_ns_);
        (void)communication_.drain_outbound();
        if (now_ns_ % 10'000'000 == 0) {
            configuration_task_.tick(now_ns_);
            diagnostics_.tick(now_ns_);
        }
    }

    void advance_plant() {
        const integration::MeasurementSnapshot& measurement =
            control_.measurements();
        double target = measurement.target_rpm;
        // The M/T estimator has no edges at exact standstill, so B15 cannot
        // confirm a stop without feedback. The virtual bench therefore keeps
        // a real 20 rpm residual while STOPPING; it is below the approved
        // 30 rpm stop threshold and is not a fabricated measurement.
        if (control_.state_machine().state() == state::State::Stopping) {
            target = 20.0;
        }
        const double maximum_delta = 1.0;  // 1000 rpm/s at 1 ms
        const double delta = std::clamp(target - speed_rpm_, -maximum_delta,
                                        maximum_delta);
        speed_rpm_ += delta;
        encoder_.set_speed(speed_rpm_);
        encoder_.advance(0.001);
        analog_.current_a =
            bench_overcurrent_ ? 12.0
                               : 1.2 + 4.0 * std::abs(measurement.duty);
        analog_.bus_voltage_v = bench_overvoltage_
                                    ? 30.0
                                    : (bench_undervoltage_ ? 18.0 : 24.0);
        analog_.motor_temperature_c =
            bench_motor_over_
                ? 130.0
                : 32.0 + 18.0 * std::abs(measurement.duty);
        analog_.power_temperature_c =
            bench_power_over_
                ? 110.0
                : 34.0 + 14.0 * std::abs(measurement.duty);
    }

    void service_communication() {
        if (!communication_available_) return;
        if (now_ns_ - last_communication_ns_ < 50'000'000) return;
        last_communication_ns_ = now_ns_;
        send_heartbeat(now_ns_, false);
    }

    void send_heartbeat(std::int64_t now_ns, bool resync) {
        communication::Message heartbeat;
        heartbeat.kind = communication::MessageKind::Heartbeat;
        heartbeat.frame_sequence = ++communication_frame_;
        heartbeat.timestamp_ns = now_ns;
        communication::seal_message(heartbeat);
        (void)communication_.ingest(heartbeat, now_ns);
        if (resync) {
            communication::Message request;
            request.kind = communication::MessageKind::ResyncRequest;
            request.frame_sequence = ++communication_frame_;
            request.timestamp_ns = now_ns;
            communication::seal_message(request);
            (void)communication_.ingest(request, now_ns);
        }
        (void)communication_.drain_outbound();
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>>
    configuration_frames() {
        std::vector<std::map<std::string, std::string>> result;
        const config::Configuration& configuration =
            configuration_task_.manager().configuration();
        if (configuration.version() == 0) return result;
        std::map<std::string, std::string> item;
        item["version"] = std::to_string(configuration.version());
        item["schema_version"] =
            std::to_string(configuration.schema_version());
        item["created_ns"] = std::to_string(configuration.created_ns());
        item["sha256"] = configuration.sha256();
        item["payload"] = configuration.payload();
        result.push_back(std::move(item));
        return result;
    }

    [[nodiscard]] std::string active_bench_fault() const {
        if (bench_overcurrent_) return "overcurrent";
        if (bench_overvoltage_) return "overvoltage";
        if (bench_undervoltage_) return "undervoltage";
        if (bench_motor_over_) return "motor_overtemperature";
        if (bench_power_over_) return "power_overtemperature";
        if (bench_encoder_loss_) return "encoder_loss";
        return "";
    }

    VirtualEncoder encoder_;
    VirtualAnalog analog_;
    VirtualActuation actuation_;
    integration::ControlTask control_{
        encoder_, actuation_, analog_, motion::SpeedLoopConfig{},
        motion::MtConfig{}, protection::ProtectionThresholds{},
        supervision_sensors(), sensor_health()};
    integration::ControlTaskRuntimeTarget control_target_{control_};
    FamilyRuntime family_;
    CompositeTarget target_{control_target_, family_};
    config::MemoryNvStorage storage_;
    config::DualSlotStore store_{storage_};
    config::AuditLog audit_;
    AvailabilityCentral central_;
    config::ConfigurationManager manager_{store_, audit_, central_, &target_};
    integration::ConfigurationTask configuration_task_{manager_, control_target_};
    diagnostics::DiagnosticsTask diagnostics_{control_, &manager_};
    communication::CommunicationTask communication_{control_, &diagnostics_,
                                                     &manager_};
    sequence::SfcRuntime sfc_;
    std::string sfc_alarm_id_;
    std::uint32_t sfc_command_sequence_ = 0;
    std::int64_t now_ns_ = 0;
    std::uint32_t command_sequence_ = 0;
    std::uint32_t communication_frame_ = 0;
    std::int64_t last_communication_ns_ = 0;
    double speed_rpm_ = 0.0;
    bool communication_available_ = false;
    bool bench_overcurrent_ = false;
    bool bench_overvoltage_ = false;
    bool bench_undervoltage_ = false;
    bool bench_motor_over_ = false;
    bool bench_power_over_ = false;
    bool bench_encoder_loss_ = false;
};

}  // namespace controlcore::api
