#pragma once

#include "controlcore/emulation/common/faults.hpp"
#include "controlcore/peripherals/common/faults.hpp"
#include "controlcore/power/faults/faults.hpp"
#include "controlcore/sim/sha256.hpp"
#include "controlcore/sim/time.hpp"

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace controlcore::scenarios {

enum class ScenarioCategory {
    Nominal,
    Electrical,
    Mechanical,
    Thermal,
    Sensory,
    Communication,
    Combined
};

[[nodiscard]] inline const char* to_string(ScenarioCategory category) noexcept {
    switch (category) {
        case ScenarioCategory::Nominal: return "nominal";
        case ScenarioCategory::Electrical: return "electrical";
        case ScenarioCategory::Mechanical: return "mechanical";
        case ScenarioCategory::Thermal: return "thermal";
        case ScenarioCategory::Sensory: return "sensory";
        case ScenarioCategory::Communication: return "communication";
        case ScenarioCategory::Combined: return "combined";
    }
    return "unknown";
}

// One fault activation expressed with the existing B8, B9 or B10 mechanism.
// B12 does not introduce a second fault model: the schedules below only group
// these records by family.
using FaultEvent = std::variant<power::FaultSpec, emulation::FaultWindow,
                                peripherals::FaultWindow>;

enum class FaultFamily { Power, Emulation, Peripheral };

[[nodiscard]] inline FaultFamily family_of(const FaultEvent& event) noexcept {
    if (std::holds_alternative<power::FaultSpec>(event)) {
        return FaultFamily::Power;
    }
    if (std::holds_alternative<emulation::FaultWindow>(event)) {
        return FaultFamily::Emulation;
    }
    return FaultFamily::Peripheral;
}

[[nodiscard]] inline double fault_start_s(const FaultEvent& event) noexcept {
    return std::visit([](const auto& value) { return value.start_s; }, event);
}

[[nodiscard]] inline double fault_duration_s(const FaultEvent& event) noexcept {
    return std::visit(
        [](const auto& value) { return value.duration_s; }, event);
}

[[nodiscard]] inline bool fault_is_transient(const FaultEvent& event) noexcept {
    return fault_duration_s(event) > 0.0;
}

inline void validate_fault_event(const FaultEvent& event) {
    std::visit([](const auto& value) { value.validate(); }, event);
}

enum class SignalKind { State, Input, Output };

struct SignalRef {
    SignalKind kind = SignalKind::Output;
    std::string name;
};

enum class Comparison { AtLeast, AtMost, Near };

struct Criterion {
    std::string name;
    SignalRef signal;
    Comparison comparison = Comparison::Near;
    double expected = 0.0;
    double tolerance = 0.0;
    sim::TimeNs at_ns = 0;
};

struct InitialValue {
    SignalRef signal;
    double value = 0.0;
};

struct Stimulus {
    sim::TimeNs at_ns = 0;
    SignalRef signal;
    double value = 0.0;
};

struct EvidenceSample {
    sim::TimeNs time_ns = 0;
    std::vector<std::string> labels;
    std::vector<double> values;
    std::string sha256;
};

struct CriterionResult {
    std::string name;
    bool satisfied = false;
    double actual = 0.0;
    double expected = 0.0;
    double tolerance = 0.0;
    Comparison comparison = Comparison::Near;
};

struct EvidenceRecord {
    std::string scenario_id;
    ScenarioCategory category = ScenarioCategory::Nominal;
    std::uint64_t seed = 0;
    sim::TimeNs step_ns = 0;
    bool passed = false;
    std::vector<EvidenceSample> samples;
    std::vector<CriterionResult> criteria;
    std::vector<std::string> requirements;
    std::vector<std::string> hazards;
    std::string digest;

    [[nodiscard]] std::string summary() const {
        std::ostringstream out;
        out << scenario_id << " [" << to_string(category) << "] "
            << (passed ? "PASS" : "FAIL") << " seed=" << seed
            << " step_ns=" << step_ns << " samples=" << samples.size()
            << " criteria=" << criteria.size();
        for (const CriterionResult& result : criteria) {
            out << "\n  " << (result.satisfied ? "PASS " : "FAIL ")
                << result.name << " actual=" << std::setprecision(17)
                << result.actual << " expected=" << result.expected
                << " tolerance=" << result.tolerance;
        }
        if (!requirements.empty()) {
            out << "\n  requirements=";
            for (std::size_t i = 0; i < requirements.size(); ++i) {
                if (i != 0) out << ",";
                out << requirements[i];
            }
        }
        if (!hazards.empty()) {
            out << "\n  hazards=";
            for (std::size_t i = 0; i < hazards.size(); ++i) {
                if (i != 0) out << ",";
                out << hazards[i];
            }
        }
        out << "\n  digest=" << digest;
        return out.str();
    }
};

[[nodiscard]] inline std::string canonical_value(double value) {
    std::ostringstream out;
    out << std::setprecision(17) << value;
    return out.str();
}

[[nodiscard]] inline std::string sample_digest(
    sim::TimeNs time_ns, const std::vector<double>& values) {
    std::ostringstream out;
    out << time_ns;
    for (double value : values) out << "|" << canonical_value(value);
    return sim::sha256_hex(out.str());
}

[[nodiscard]] inline std::string evidence_digest(const EvidenceRecord& record) {
    std::ostringstream out;
    out << record.scenario_id << "|" << to_string(record.category) << "|"
        << record.seed << "|" << record.step_ns;
    for (const EvidenceSample& sample : record.samples) {
        out << "|s" << sample.time_ns << ":" << sample.sha256;
    }
    for (const CriterionResult& result : record.criteria) {
        out << "|c" << result.name << ":"
            << (result.satisfied ? 1 : 0) << ":"
            << canonical_value(result.actual);
    }
    return sim::sha256_hex(out.str());
}

inline void finalize_evidence(EvidenceRecord& record) {
    record.passed = !record.criteria.empty();
    for (const CriterionResult& result : record.criteria) {
        if (!result.satisfied) record.passed = false;
    }
    record.digest = evidence_digest(record);
}

// Shared deterministic evidence recorder for operation-based scenarios (B10
// peripherals and communication) that do not run a B6 simulation model.
class EvidenceBuilder {
public:
    EvidenceBuilder(std::string id, ScenarioCategory category,
                    std::uint64_t seed = 0, sim::TimeNs step_ns = 0) {
        record_.scenario_id = std::move(id);
        record_.category = category;
        record_.seed = seed;
        record_.step_ns = step_ns;
    }

    void set_requirements(std::vector<std::string> requirements) {
        record_.requirements = std::move(requirements);
    }

    void set_hazards(std::vector<std::string> hazards) {
        record_.hazards = std::move(hazards);
    }

    void sample(sim::TimeNs time_ns, std::vector<std::string> labels,
                std::vector<double> values) {
        if (labels.size() != values.size()) {
            throw std::invalid_argument(
                "evidence labels and values must have equal size");
        }
        EvidenceSample evidence;
        evidence.time_ns = time_ns;
        evidence.labels = std::move(labels);
        evidence.values = std::move(values);
        evidence.sha256 = sample_digest(evidence.time_ns, evidence.values);
        record_.samples.push_back(std::move(evidence));
    }

    void criterion(std::string name, double actual, double expected,
                   double tolerance = 0.0,
                   Comparison comparison = Comparison::Near) {
        CriterionResult result;
        result.name = std::move(name);
        result.actual = actual;
        result.expected = expected;
        result.tolerance = tolerance;
        result.comparison = comparison;
        switch (comparison) {
            case Comparison::AtLeast:
                result.satisfied = actual >= expected;
                break;
            case Comparison::AtMost:
                result.satisfied = actual <= expected;
                break;
            case Comparison::Near:
                result.satisfied = actual >= expected - tolerance &&
                                   actual <= expected + tolerance;
                break;
        }
        record_.criteria.push_back(std::move(result));
    }

    [[nodiscard]] EvidenceRecord finish() {
        finalize_evidence(record_);
        return std::move(record_);
    }

private:
    EvidenceRecord record_;
};

}  // namespace controlcore::scenarios
