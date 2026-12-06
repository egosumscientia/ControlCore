#pragma once

#include "controlcore/config/audit.hpp"
#include "controlcore/config/configuration.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::config {

// API-owned central persistence boundary (P-B35-19). The core never includes
// or calls a PostgreSQL client: it only uses this port, and continues to run
// from the validated controller slots when the port reports unavailability.
class CentralPersistence {
public:
    virtual ~CentralPersistence() = default;

    [[nodiscard]] virtual bool available() = 0;
    virtual bool persist_change(const Configuration& configuration,
                                const std::vector<AuditRecord>& audit) = 0;
    virtual bool append_audit(const AuditRecord& record) = 0;
    virtual bool load_latest(Configuration& output) = 0;
};

// Simulation double for the API-owned PostgreSQL repository. It stores frames
// and audit records to make persistence and degraded behaviour verifiable.
class MemoryCentralPersistence final : public CentralPersistence {
public:
    [[nodiscard]] bool available() override { return available_; }

    bool persist_change(const Configuration& configuration,
                        const std::vector<AuditRecord>& audit) override {
        if (!available_ || fail_persist || fail_audit) return false;
        configurations_.push_back(configuration.frame());
        audit_.insert(audit_.end(), audit.begin(), audit.end());
        return true;
    }

    bool append_audit(const AuditRecord& record) override {
        if (!available_ || fail_audit) return false;
        audit_.push_back(record);
        return true;
    }

    bool load_latest(Configuration& output) override {
        if (!available_ || configurations_.empty()) return false;
        std::string error;
        return Configuration::parse_frame(configurations_.back(), output,
                                          error);
    }

    [[nodiscard]] const std::vector<std::string>& configuration_frames()
        const noexcept {
        return configurations_;
    }
    [[nodiscard]] const std::vector<AuditRecord>& audit_records()
        const noexcept {
        return audit_;
    }

    bool available_ = true;
    bool fail_persist = false;
    bool fail_audit = false;

private:
    std::vector<std::string> configurations_;
    std::vector<AuditRecord> audit_;
};

}  // namespace controlcore::config
