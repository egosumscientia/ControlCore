#pragma once

#include "controlcore/config/access.hpp"
#include "controlcore/config/audit.hpp"
#include "controlcore/config/central.hpp"
#include "controlcore/config/configuration.hpp"
#include "controlcore/config/storage.hpp"
#include "controlcore/state/state_machine.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::config {

// Runtime application boundary. The integration layer supplies a target backed
// by B14/B15/B16; the configuration module does not depend on their internals.
class RuntimeConfigurationTarget {
public:
    virtual ~RuntimeConfigurationTarget() = default;
    [[nodiscard]] virtual state::State state() const = 0;
    virtual bool apply(const Configuration& configuration) = 0;
    virtual bool verify(const Configuration& configuration) = 0;
    virtual void set_configuration_valid(bool valid) = 0;
};

struct ParameterUpdate {
    ParameterId parameter = ParameterId::None;
    double value = 0.0;
};

struct ChangeRequest {
    Actor actor;
    std::string reason;
    std::string authorization_id;
    bool authorized = false;
    bool operational_authorization = false;
    std::vector<ParameterUpdate> updates;
    state::State current_state = state::State::Disabled;
    TimeNs now_ns = 0;
};

enum class ChangeRejection : std::uint8_t {
    None,
    NotLoaded,
    NoUpdates,
    UnauthorizedActor,
    MissingAuthorization,
    MissingReason,
    UnauthorizedRole,
    ValidationFailed,
    StateNotAllowed,
    NoChange,
    RepositoryUnavailable,
    ApplicationFailed,
    VerificationFailed,
    StorageFailure,
    CentralPersistenceFailed,
    AlreadyConfigured
};

enum class ChangeStatus : std::uint8_t { Accepted, Rejected };

struct ChangeOutcome {
    ChangeStatus status = ChangeStatus::Rejected;
    ChangeRejection rejection = ChangeRejection::None;
    std::uint64_t version = 0;
    std::string configuration_hash;
    std::vector<ValidationIssue> issues;
    std::size_t audit_entries = 0;

    [[nodiscard]] bool accepted() const noexcept {
        return status == ChangeStatus::Accepted;
    }
};

struct LoadOutcome {
    bool valid = false;
    bool recovered = false;
    bool ambiguous = false;
    std::uint64_t version = 0;
    std::string configuration_hash;
    std::string error;
};

[[nodiscard]] inline const char* rejection_name(ChangeRejection reason) noexcept {
    switch (reason) {
        case ChangeRejection::None: return "";
        case ChangeRejection::NotLoaded: return "no valid configuration";
        case ChangeRejection::NoUpdates: return "no parameter updates";
        case ChangeRejection::UnauthorizedActor: return "unauthenticated actor";
        case ChangeRejection::MissingAuthorization: return "missing authorization";
        case ChangeRejection::MissingReason: return "missing reason";
        case ChangeRejection::UnauthorizedRole: return "role not authorized";
        case ChangeRejection::ValidationFailed: return "validation failed";
        case ChangeRejection::StateNotAllowed: return "state does not allow change";
        case ChangeRejection::NoChange: return "values did not change";
        case ChangeRejection::RepositoryUnavailable:
            return "central repository unavailable";
        case ChangeRejection::ApplicationFailed: return "application failed";
        case ChangeRejection::VerificationFailed: return "verification failed";
        case ChangeRejection::StorageFailure: return "slot commit failed";
        case ChangeRejection::CentralPersistenceFailed:
            return "central persistence failed";
        case ChangeRejection::AlreadyConfigured:
            return "configuration already valid";
    }
    return "unknown";
}

// State and criticality matrix. C1 only changes while power is disabled; C2
// requires an unpowered state; C3 may change in operation only with an explicit
// operational authorization and a verified application.
[[nodiscard]] inline bool state_allows_change(
    Criticality criticality, state::State current,
    bool operational_authorization) noexcept {
    switch (criticality) {
        case Criticality::Safety:
            return current == state::State::Disabled;
        case Criticality::Process:
            return current == state::State::Disabled ||
                   current == state::State::Ready;
        case Criticality::Tuning:
            if (current == state::State::Disabled ||
                current == state::State::Ready) {
                return true;
            }
            return operational_authorization &&
                   (current == state::State::Enabled ||
                    current == state::State::Running);
    }
    return false;
}

// B17 configuration manager. It owns validated state, dual-slot commits,
// runtime verification/rollback, role checks, audit and the degraded policy
// for an unavailable API-owned central repository.
class ConfigurationManager {
public:
    ConfigurationManager(DualSlotStore& store, AuditLog& audit,
                         CentralPersistence& central,
                         RuntimeConfigurationTarget* target = nullptr)
        : store_(store), audit_(audit), central_(central), target_(target) {}

    LoadOutcome load(TimeNs now_ns) {
        const LoadResult result = store_.load();
        LoadOutcome outcome;
        outcome.valid = result.valid;
        outcome.recovered = result.recovered;
        outcome.ambiguous = result.ambiguous;
        outcome.error = result.error;
        bool applied = true;
        if (result.valid) {
            active_ = result.configuration;
            loaded_ = true;
            valid_ = true;
            outcome.version = active_.version();
            outcome.configuration_hash = active_.sha256();
            if (target_ != nullptr) {
                target_->set_configuration_valid(true);
                applied = target_->apply(active_) && target_->verify(active_);
                if (!applied) {
                    valid_ = false;
                    target_->set_configuration_valid(false);
                    outcome.valid = false;
                    outcome.error = "runtime application failed";
                }
            }
        } else {
            loaded_ = true;
            valid_ = false;
            active_ = Configuration{};
            if (target_ != nullptr) target_->set_configuration_valid(false);
        }

        if (result.valid && !applied) {
            AuditRecord record;
            record.kind = AuditKind::Integrity;
            record.timestamp_ns = now_ns;
            record.actor = "system";
            record.parameter = "<configuration>";
            record.configuration_hash = outcome.configuration_hash;
            record.validation = ValidationState::Failed;
            record.result = AuditResult::Recorded;
            record.reason = outcome.error;
            append_system(record);
        } else if (outcome.recovered) {
            AuditRecord record;
            record.kind = AuditKind::Recovery;
            record.timestamp_ns = now_ns;
            record.actor = "system";
            record.parameter = "<configuration>";
            record.configuration_hash = outcome.configuration_hash;
            record.validation = result.valid ? ValidationState::Passed
                                             : ValidationState::Failed;
            record.result = AuditResult::Recorded;
            record.reason = result.ambiguous
                                ? "ambiguous slots rejected"
                                : "invalid slot rejected; valid slot recovered";
            append_system(record);
        } else if (!result.valid) {
            AuditRecord record;
            record.kind = AuditKind::Integrity;
            record.timestamp_ns = now_ns;
            record.actor = "system";
            record.parameter = "<configuration>";
            record.validation = ValidationState::Failed;
            record.result = AuditResult::Recorded;
            record.reason = result.error;
            append_system(record);
        }
        return outcome;
    }

    // Re-checks central availability and applies audit retention. It never
    // reloads or replaces the validated configuration.
    void refresh(TimeNs now_ns) {
        if (degraded_ && central_.available()) {
            degraded_ = false;
            AuditRecord record;
            record.kind = AuditKind::Repository;
            record.timestamp_ns = now_ns;
            record.actor = "system";
            record.parameter = "<repository>";
            record.result = AuditResult::Recorded;
            record.reason = "central repository available again";
            append_system(record);
        }
        (void)audit_.purge_expired(now_ns);
    }

    [[nodiscard]] bool configuration_valid() const noexcept { return valid_; }
    [[nodiscard]] bool repository_available() {
        return !degraded_ && central_.available();
    }
    [[nodiscard]] bool degraded() const noexcept { return degraded_; }
    [[nodiscard]] const Configuration& configuration() const noexcept {
        return active_;
    }
    [[nodiscard]] AuditLog& audit() noexcept { return audit_; }

    ChangeOutcome change(const ChangeRequest& request) {
        const std::uint64_t change_id = ++change_counter_;
        ChangeOutcome outcome;
        if (!valid_ || !loaded_) {
            return reject(request, change_id, ChangeRejection::NotLoaded,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, active_);
        }
        if (request.updates.empty()) {
            return reject(request, change_id, ChangeRejection::NoUpdates,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, active_);
        }

        Configuration work = active_;
        bool duplicate = false;
        std::vector<bool> seen(kParameterCount, false);
        for (const ParameterUpdate& update : request.updates) {
            if (update.parameter == ParameterId::None) {
                return reject(request, change_id,
                              ChangeRejection::ValidationFailed,
                              ValidationState::Failed,
                              ApplicationState::NotAttempted, 0, work);
            }
            const std::size_t position =
                static_cast<std::size_t>(update.parameter) - 1;
            if (seen[position]) duplicate = true;
            seen[position] = true;
            work.set(update.parameter, update.value);
        }

        if (!request.actor.authenticated(request.now_ns)) {
            return reject(request, change_id,
                          ChangeRejection::UnauthorizedActor,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, work);
        }
        if (!request.authorized || request.authorization_id.empty()) {
            return reject(request, change_id,
                          ChangeRejection::MissingAuthorization,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, work);
        }
        if (request.reason.empty()) {
            return reject(request, change_id, ChangeRejection::MissingReason,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, work);
        }

        const ValidationResult proposed_validation = work.validate();
        if (duplicate || !proposed_validation.valid()) {
            outcome = reject(request, change_id,
                             ChangeRejection::ValidationFailed,
                             ValidationState::Failed,
                             ApplicationState::NotAttempted, 0, work);
            outcome.issues = proposed_validation.issues;
            if (duplicate) {
                outcome.issues.push_back(
                    {ParameterId::None, "duplicate parameter in request"});
            }
            return outcome;
        }

        for (const ParameterUpdate& update : request.updates) {
            if (!role_allows(request.actor.role,
                             required_role(criticality_of(update.parameter)))) {
                return reject(request, change_id,
                              ChangeRejection::UnauthorizedRole,
                              ValidationState::Passed,
                              ApplicationState::NotAttempted, 0, work);
            }
        }

        const state::State current =
            target_ != nullptr ? target_->state() : request.current_state;
        for (const ParameterUpdate& update : request.updates) {
            if (!state_allows_change(criticality_of(update.parameter), current,
                                     request.operational_authorization)) {
                return reject(request, change_id,
                              ChangeRejection::StateNotAllowed,
                              ValidationState::Passed,
                              ApplicationState::NotAttempted, 0, work);
            }
        }

        bool changed = false;
        for (const ParameterUpdate& update : request.updates) {
            if (update.value != active_.value(update.parameter)) {
                changed = true;
            }
        }
        if (!changed) {
            return reject(request, change_id, ChangeRejection::NoChange,
                          ValidationState::Passed,
                          ApplicationState::NotAttempted, 0, work);
        }

        if (!central_.available()) {
            return reject(request, change_id,
                          ChangeRejection::RepositoryUnavailable,
                          ValidationState::Passed,
                          ApplicationState::NotAttempted, 0, work);
        }

        work.set_version(active_.version() + 1);
        work.set_created_ns(request.now_ns);

        if (target_ != nullptr) {
            if (!target_->apply(work)) {
                rollback_runtime();
                return reject(request, change_id,
                              ChangeRejection::ApplicationFailed,
                              ValidationState::Passed,
                              ApplicationState::RolledBack, work.version(), work);
            }
            if (!target_->verify(work)) {
                rollback_runtime();
                return reject(request, change_id,
                              ChangeRejection::VerificationFailed,
                              ValidationState::Passed,
                              ApplicationState::RolledBack, work.version(), work);
            }
        }

        const DualSlotStore::CommitResult commit = store_.commit(work);
        if (!commit.success) {
            rollback_runtime();
            return reject(request, change_id,
                          ChangeRejection::StorageFailure,
                          ValidationState::Passed,
                          ApplicationState::RolledBack, work.version(), work);
        }
        std::vector<AuditRecord> accepted_entries =
            make_entries(request, change_id, work, work.version(),
                         ValidationState::Passed,
                         ApplicationState::Verified, AuditResult::Accepted,
                         ChangeRejection::None);
        const std::vector<AuditRecord> prepared =
            audit_.prepare(accepted_entries);
        if (!central_.persist_change(work, prepared)) {
            degraded_ = true;
            (void)store_.invalidate(commit.slot);
            rollback_runtime();
            return reject(request, change_id,
                          ChangeRejection::CentralPersistenceFailed,
                          ValidationState::Passed,
                          ApplicationState::RolledBack, work.version(), work);
        }

        audit_.append_prepared(prepared);
        active_ = work;
        valid_ = true;
        if (target_ != nullptr) target_->set_configuration_valid(true);
        outcome.status = ChangeStatus::Accepted;
        outcome.version = work.version();
        outcome.configuration_hash = work.sha256();
        outcome.audit_entries = prepared.size();
        return outcome;
    }

    // Controlled re-provisioning when no slot holds a valid configuration.
    // It never enables power; B16 still requires its own reset and conditions.
    ChangeOutcome commission(const Configuration& proposed_input,
                             const ChangeRequest& request) {
        const std::uint64_t change_id = ++change_counter_;
        if (valid_) {
            return reject(request, change_id,
                          ChangeRejection::AlreadyConfigured,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, proposed_input);
        }
        if (!can_commission(request.actor, request.now_ns) ||
            !request.authorized || request.authorization_id.empty() ||
            request.reason.empty()) {
            return reject(request, change_id,
                          request.actor.authenticated(request.now_ns)
                              ? ChangeRejection::UnauthorizedRole
                              : ChangeRejection::UnauthorizedActor,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, proposed_input);
        }
        const state::State current =
            target_ != nullptr ? target_->state() : request.current_state;
        if (current != state::State::Disabled &&
            current != state::State::Fault) {
            return reject(request, change_id, ChangeRejection::StateNotAllowed,
                          ValidationState::NotPerformed,
                          ApplicationState::NotAttempted, 0, proposed_input);
        }
        Configuration work = proposed_input;
        const LoadResult current_stored = store_.load();
        work.set_version(current_stored.valid
                             ? current_stored.configuration.version() + 1
                             : 1);
        work.set_created_ns(request.now_ns);
        const ValidationResult validation = work.validate();
        if (!validation.valid()) {
            ChangeOutcome outcome =
                reject(request, change_id, ChangeRejection::ValidationFailed,
                       ValidationState::Failed, ApplicationState::NotAttempted,
                       work.version(), work);
            outcome.issues = validation.issues;
            return outcome;
        }
        if (!central_.available()) {
            return reject(request, change_id,
                          ChangeRejection::RepositoryUnavailable,
                          ValidationState::Passed,
                          ApplicationState::NotAttempted, work.version(), work);
        }
        if (target_ != nullptr) {
            if (!target_->apply(work) || !target_->verify(work)) {
                rollback_runtime();
                return reject(request, change_id,
                              ChangeRejection::VerificationFailed,
                              ValidationState::Passed,
                              ApplicationState::RolledBack, work.version(), work);
            }
        }
        const DualSlotStore::CommitResult commit = store_.commit(work);
        if (!commit.success) {
            rollback_runtime();
            return reject(request, change_id, ChangeRejection::StorageFailure,
                          ValidationState::Passed,
                          ApplicationState::RolledBack, work.version(), work);
        }
        std::vector<AuditRecord> entries;
        AuditRecord record;
        record.kind = AuditKind::Commissioning;
        record.timestamp_ns = request.now_ns;
        record.change_id = change_id;
        record.actor = request.actor.identity;
        record.role = request.actor.role;
        record.authorization_id = request.authorization_id;
        record.reason = request.reason;
        record.parameter = "<commissioning>";
        record.new_version = work.version();
        record.configuration_hash = work.sha256();
        record.validation = ValidationState::Passed;
        record.application = ApplicationState::Verified;
        record.result = AuditResult::Accepted;
        entries.push_back(record);
        const std::vector<AuditRecord> prepared = audit_.prepare(entries);
        if (!central_.persist_change(work, prepared)) {
            degraded_ = true;
            (void)store_.invalidate(commit.slot);
            rollback_runtime();
            return reject(request, change_id,
                          ChangeRejection::CentralPersistenceFailed,
                          ValidationState::Passed,
                          ApplicationState::RolledBack, work.version(), work);
        }
        audit_.append_prepared(prepared);
        active_ = work;
        loaded_ = true;
        valid_ = true;
        if (target_ != nullptr) target_->set_configuration_valid(true);
        ChangeOutcome outcome;
        outcome.status = ChangeStatus::Accepted;
        outcome.version = work.version();
        outcome.configuration_hash = work.sha256();
        outcome.audit_entries = prepared.size();
        return outcome;
    }

private:
    std::vector<AuditRecord> make_entries(
        const ChangeRequest& request, std::uint64_t change_id,
        const Configuration& work, std::uint64_t new_version,
        ValidationState validation, ApplicationState application,
        AuditResult result, ChangeRejection rejection) const {
        std::vector<AuditRecord> entries;
        if (request.updates.empty()) {
            AuditRecord record;
            record.kind = AuditKind::Change;
            record.timestamp_ns = request.now_ns;
            record.change_id = change_id;
            record.actor = request.actor.identity;
            record.role = request.actor.role;
            record.authorization_id = request.authorization_id;
            record.reason = request.reason;
            record.parameter = "<request>";
            record.previous_version = active_.version();
            record.new_version = new_version;
            record.configuration_hash = work.sha256();
            record.validation = validation;
            record.application = application;
            record.result = result;
            record.rejection = rejection_name(rejection);
            entries.push_back(record);
            return entries;
        }
        for (const ParameterUpdate& update : request.updates) {
            AuditRecord record;
            record.kind = AuditKind::Change;
            record.timestamp_ns = request.now_ns;
            record.change_id = change_id;
            record.actor = request.actor.identity;
            record.role = request.actor.role;
            record.authorization_id = request.authorization_id;
            record.reason = request.reason;
            record.parameter = descriptor(update.parameter).key;
            record.criticality = criticality_of(update.parameter);
            record.has_values = true;
            record.previous_value =
                valid_ ? active_.value(update.parameter) : 0.0;
            record.new_value = update.value;
            record.previous_version = active_.version();
            record.new_version = new_version;
            record.configuration_hash = work.sha256();
            record.validation = validation;
            record.application = application;
            record.result = result;
            record.rejection = rejection_name(rejection);
            entries.push_back(record);
        }
        return entries;
    }

    ChangeOutcome reject(const ChangeRequest& request, std::uint64_t change_id,
                         ChangeRejection reason, ValidationState validation,
                         ApplicationState application, std::uint64_t new_version,
                         const Configuration& work) {
        ChangeOutcome outcome;
        outcome.status = ChangeStatus::Rejected;
        outcome.rejection = reason;
        std::vector<AuditRecord> entries = make_entries(
            request, change_id, work, new_version, validation, application,
            AuditResult::Rejected, reason);
        const std::vector<AuditRecord> prepared = audit_.prepare(entries);
        audit_.append_prepared(prepared);
        outcome.audit_entries = prepared.size();
        if (reason != ChangeRejection::RepositoryUnavailable && !degraded_ &&
            central_.available()) {
            for (const AuditRecord& record : prepared) {
                if (!central_.append_audit(record)) {
                    degraded_ = true;
                    break;
                }
            }
        }
        return outcome;
    }

    void append_system(AuditRecord record) {
        const std::vector<AuditRecord> prepared =
            audit_.prepare({std::move(record)});
        audit_.append_prepared(prepared);
        if (central_.available()) {
            for (const AuditRecord& entry : prepared) {
                if (!central_.append_audit(entry)) {
                    degraded_ = true;
                    break;
                }
            }
        }
    }

    void rollback_runtime() {
        if (target_ == nullptr || !valid_) return;
        (void)target_->apply(active_);
        (void)target_->verify(active_);
        target_->set_configuration_valid(true);
    }

    DualSlotStore& store_;
    AuditLog& audit_;
    CentralPersistence& central_;
    RuntimeConfigurationTarget* target_ = nullptr;
    Configuration active_{};
    bool loaded_ = false;
    bool valid_ = false;
    bool degraded_ = false;
    std::uint64_t change_counter_ = 0;
};

}  // namespace controlcore::config
