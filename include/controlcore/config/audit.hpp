#pragma once

#include "controlcore/config/access.hpp"
#include "controlcore/config/configuration.hpp"
#include "controlcore/crypto/sha256.hpp"

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::config {

inline constexpr TimeNs kAuditRetentionNs =
    365LL * 24LL * 60LL * 60LL * 1'000'000'000LL;

enum class AuditKind : std::uint8_t {
    Change,
    Commissioning,
    Recovery,
    Integrity,
    Repository
};

enum class AuditResult : std::uint8_t { Accepted, Rejected, Recorded };
enum class ValidationState : std::uint8_t {
    NotPerformed,
    Passed,
    Failed
};
enum class ApplicationState : std::uint8_t {
    NotAttempted,
    Applied,
    Verified,
    Failed,
    RolledBack
};

struct AuditRecord {
    std::uint64_t sequence = 0;
    AuditKind kind = AuditKind::Change;
    TimeNs timestamp_ns = 0;
    std::uint64_t change_id = 0;
    std::string actor;
    Role role = Role::None;
    std::string authorization_id;
    std::string reason;
    std::string parameter;
    Criticality criticality = Criticality::Tuning;
    bool has_values = false;
    double previous_value = 0.0;
    double new_value = 0.0;
    std::uint64_t previous_version = 0;
    std::uint64_t new_version = 0;
    std::string configuration_hash;
    ValidationState validation = ValidationState::NotPerformed;
    ApplicationState application = ApplicationState::NotAttempted;
    AuditResult result = AuditResult::Recorded;
    std::string rejection;
    std::string previous_hash;
    std::string entry_hash;
};

[[nodiscard]] inline std::string audit_genesis_hash() {
    return crypto::sha256_hex(std::string("CONTROLCORE-AUDIT-GENESIS"));
}

inline void audit_field(std::ostringstream& out, const std::string& value) {
    out << value.size() << ':' << value << ';';
}

[[nodiscard]] inline std::string audit_entry_hash(const AuditRecord& record) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << record.sequence << ';' << static_cast<int>(record.kind) << ';'
        << record.timestamp_ns << ';' << record.change_id << ';';
    audit_field(out, record.actor);
    out << static_cast<int>(record.role) << ';';
    audit_field(out, record.authorization_id);
    audit_field(out, record.reason);
    audit_field(out, record.parameter);
    out << static_cast<int>(record.criticality) << ';'
        << (record.has_values ? 1 : 0) << ';';
    out << std::setprecision(17) << record.previous_value << ';'
        << record.new_value << ';';
    out << record.previous_version << ';' << record.new_version << ';';
    audit_field(out, record.configuration_hash);
    out << static_cast<int>(record.validation) << ';'
        << static_cast<int>(record.application) << ';'
        << static_cast<int>(record.result) << ';';
    audit_field(out, record.rejection);
    audit_field(out, record.previous_hash);
    return crypto::sha256_hex(out.str());
}

[[nodiscard]] inline bool verify_audit_chain(
    const std::vector<AuditRecord>& records,
    const std::string& anchor_hash = audit_genesis_hash(),
    std::uint64_t anchor_sequence = 0) {
    std::string previous = anchor_hash;
    std::uint64_t expected_sequence = anchor_sequence + 1;
    for (const AuditRecord& record : records) {
        if (record.sequence != expected_sequence) return false;
        if (record.previous_hash != previous) return false;
        if (audit_entry_hash(record) != record.entry_hash) return false;
        previous = record.entry_hash;
        ++expected_sequence;
    }
    return true;
}

struct AuditQuery {
    bool authorized = false;
    std::vector<AuditRecord> records;
};

// Append-only, hash-chained audit log. Retention purges only whole leading
// entries and advances the anchor, so the surviving chain remains verifiable.
class AuditLog {
public:
    [[nodiscard]] std::vector<AuditRecord> prepare(
        std::vector<AuditRecord> records) const {
        std::uint64_t sequence = last_sequence();
        std::string previous = last_hash();
        for (AuditRecord& record : records) {
            record.sequence = ++sequence;
            record.previous_hash = previous;
            record.entry_hash = audit_entry_hash(record);
            previous = record.entry_hash;
        }
        return records;
    }

    void append_prepared(const std::vector<AuditRecord>& records) {
        for (const AuditRecord& record : records) {
            records_.push_back(record);
        }
    }

    [[nodiscard]] std::uint64_t append(AuditRecord record) {
        const std::vector<AuditRecord> prepared =
            prepare({std::move(record)});
        append_prepared(prepared);
        return prepared.front().sequence;
    }

    [[nodiscard]] bool verify_integrity() const {
        return verify_audit_chain(records_, anchor_hash_, anchor_sequence_);
    }

    [[nodiscard]] std::size_t purge_expired(
        TimeNs now_ns, TimeNs retention_ns = kAuditRetentionNs) {
        if (retention_ns < 0) return 0;
        const TimeNs cutoff = now_ns - retention_ns;
        std::size_t removed = 0;
        while (!records_.empty() && records_.front().timestamp_ns < cutoff) {
            anchor_hash_ = records_.front().entry_hash;
            anchor_sequence_ = records_.front().sequence;
            records_.erase(records_.begin());
            ++removed;
        }
        return removed;
    }

    [[nodiscard]] AuditQuery query(const Actor& actor, TimeNs now_ns,
                                   TimeNs from_ns = std::numeric_limits<TimeNs>::min(),
                                   TimeNs to_ns = std::numeric_limits<TimeNs>::max(),
                                   std::size_t limit = 0) const {
        AuditQuery result;
        result.authorized = can_read_audit(actor, now_ns);
        if (!result.authorized) return result;
        for (const AuditRecord& record : records_) {
            if (record.timestamp_ns < from_ns || record.timestamp_ns > to_ns) {
                continue;
            }
            result.records.push_back(record);
            if (limit != 0 && result.records.size() >= limit) break;
        }
        return result;
    }

    [[nodiscard]] const std::vector<AuditRecord>& records() const noexcept {
        return records_;
    }
    [[nodiscard]] std::size_t size() const noexcept { return records_.size(); }
    [[nodiscard]] std::uint64_t last_sequence() const noexcept {
        return records_.empty() ? anchor_sequence_ : records_.back().sequence;
    }
    [[nodiscard]] std::string last_hash() const {
        return records_.empty() ? anchor_hash_ : records_.back().entry_hash;
    }
    [[nodiscard]] const std::string& anchor_hash() const noexcept {
        return anchor_hash_;
    }
    [[nodiscard]] std::uint64_t anchor_sequence() const noexcept {
        return anchor_sequence_;
    }

private:
    std::vector<AuditRecord> records_;
    std::string anchor_hash_ = audit_genesis_hash();
    std::uint64_t anchor_sequence_ = 0;
};

}  // namespace controlcore::config
