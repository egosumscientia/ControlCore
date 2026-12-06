#pragma once

#include "controlcore/scenarios/common.hpp"
#include "controlcore/sim/physical_model.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::scenarios {

struct ScenarioSpec;

using ModelFactory =
    std::function<std::shared_ptr<sim::PhysicalModel>(const ScenarioSpec&)>;

// Optional integration hook. It runs at the start boundary and after every
// engine step; it must not modify the model or the evidence path.
using ScenarioObserver = std::function<void(sim::SimulationEngine&)>;

// Model-based scenario definition. Fault events are converted to B8/B9/B10
// schedules by the model factory (see fault_plan.hpp), so the same records
// drive both the executed schedule and the documented coverage.
struct ScenarioSpec {
    std::string id;
    std::string title;
    std::string description;
    ScenarioCategory category = ScenarioCategory::Nominal;
    sim::EngineConfig engine{};
    sim::TimeNs duration_ns = 0;
    std::vector<InitialValue> initial;
    std::vector<Stimulus> stimuli;
    std::vector<Criterion> criteria;
    std::vector<FaultEvent> faults;
    std::vector<sim::TimeNs> evidence_times;
    std::vector<std::string> requirements;
    std::vector<std::string> hazards;
    ModelFactory model_factory;
};

namespace detail {

[[nodiscard]] inline std::size_t find_signal_index(
    const std::vector<sim::Quantity>& ports, const std::string& name,
    const char* kind) {
    for (std::size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].name == name) return i;
    }
    throw std::invalid_argument(std::string("unknown ") + kind +
                                " signal: " + name);
}

struct ResolvedSignal {
    SignalKind kind = SignalKind::Output;
    std::size_t index = 0;
};

[[nodiscard]] inline ResolvedSignal resolve_signal(
    const sim::ModelSchema& schema, const SignalRef& signal) {
    ResolvedSignal resolved;
    resolved.kind = signal.kind;
    switch (signal.kind) {
        case SignalKind::State:
            resolved.index =
                find_signal_index(schema.states, signal.name, "state");
            break;
        case SignalKind::Input:
            resolved.index =
                find_signal_index(schema.inputs, signal.name, "input");
            break;
        case SignalKind::Output:
            resolved.index =
                find_signal_index(schema.outputs, signal.name, "output");
            break;
    }
    return resolved;
}

[[nodiscard]] inline std::size_t sample_index(
    const sim::ModelSchema& schema, const ResolvedSignal& signal) {
    switch (signal.kind) {
        case SignalKind::State: return signal.index;
        case SignalKind::Input: return schema.states.size() + signal.index;
        case SignalKind::Output:
            return schema.states.size() + schema.inputs.size() + signal.index;
    }
    return 0;
}

}  // namespace detail

[[nodiscard]] inline EvidenceSample capture_sample(
    const sim::SimulationEngine& engine) {
    const sim::Capture capture = engine.capture();
    EvidenceSample sample;
    sample.time_ns = capture.time_ns;
    sample.labels.reserve(capture.state.size() + capture.inputs.size() +
                          capture.outputs.size());
    sample.values.reserve(sample.labels.capacity());
    const sim::ModelSchema& schema = engine.schema();
    for (std::size_t i = 0; i < capture.state.size(); ++i) {
        sample.labels.push_back("state:" + schema.states[i].name);
        sample.values.push_back(capture.state[i]);
    }
    for (std::size_t i = 0; i < capture.inputs.size(); ++i) {
        sample.labels.push_back("input:" + schema.inputs[i].name);
        sample.values.push_back(capture.inputs[i]);
    }
    for (std::size_t i = 0; i < capture.outputs.size(); ++i) {
        sample.labels.push_back("output:" + schema.outputs[i].name);
        sample.values.push_back(capture.outputs[i]);
    }
    sample.sha256 = sample_digest(sample.time_ns, sample.values);
    return sample;
}

[[nodiscard]] inline EvidenceRecord run_scenario(
    const ScenarioSpec& spec, const ScenarioObserver& observer = {}) {
    if (!spec.model_factory) {
        throw std::invalid_argument("scenario requires a model factory");
    }
    if (spec.criteria.empty()) {
        throw std::invalid_argument(
            "scenario requires at least one acceptance criterion");
    }
    if (spec.duration_ns <= 0) {
        throw std::invalid_argument("scenario duration must be positive");
    }
    const sim::TimeNs step_ns = spec.engine.step_ns;
    if (step_ns <= 0) {
        throw std::invalid_argument("scenario step must be positive");
    }
    const sim::TimeNs start_ns = spec.engine.start_time_ns;
    if (start_ns < 0 || spec.duration_ns % step_ns != 0) {
        throw std::invalid_argument(
            "scenario duration must align with the simulation step");
    }
    const sim::TimeNs end_ns = start_ns + spec.duration_ns;
    const auto aligned_in_range = [&](sim::TimeNs time_ns) {
        return time_ns >= start_ns && time_ns <= end_ns &&
               sim::is_aligned(time_ns - start_ns, step_ns);
    };
    for (const FaultEvent& fault : spec.faults) validate_fault_event(fault);
    for (const Stimulus& stimulus : spec.stimuli) {
        if (!aligned_in_range(stimulus.at_ns) || stimulus.at_ns >= end_ns) {
            throw std::invalid_argument("stimulus time is invalid");
        }
    }
    for (const Criterion& criterion : spec.criteria) {
        if (!aligned_in_range(criterion.at_ns)) {
            throw std::invalid_argument("criterion time is invalid");
        }
    }
    for (sim::TimeNs time_ns : spec.evidence_times) {
        if (!aligned_in_range(time_ns)) {
            throw std::invalid_argument("evidence time is invalid");
        }
    }

    std::shared_ptr<sim::PhysicalModel> model = spec.model_factory(spec);
    if (!model) {
        throw std::invalid_argument("scenario model factory returned null");
    }
    sim::SimulationEngine engine(spec.engine, std::move(model));
    const sim::ModelSchema& schema = engine.schema();

    for (const InitialValue& value : spec.initial) {
        const detail::ResolvedSignal signal =
            detail::resolve_signal(schema, value.signal);
        if (signal.kind == SignalKind::State) {
            engine.set_state(signal.index, value.value);
        } else if (signal.kind == SignalKind::Input) {
            engine.set_input(signal.index, value.value);
        } else {
            throw std::invalid_argument(
                "initial values must target states or inputs");
        }
    }

    for (const Stimulus& stimulus : spec.stimuli) {
        const detail::ResolvedSignal signal =
            detail::resolve_signal(schema, stimulus.signal);
        if (signal.kind != SignalKind::Input) {
            throw std::invalid_argument(
                "stimuli must target model inputs");
        }
        engine.schedule_event(
            stimulus.at_ns, 0,
            [index = signal.index, value = stimulus.value](
                sim::SimulationEngine& running) {
                running.set_input(index, value);
            });
    }

    std::vector<sim::TimeNs> capture_times = spec.evidence_times;
    capture_times.push_back(start_ns);
    capture_times.push_back(end_ns);
    for (const Criterion& criterion : spec.criteria) {
        capture_times.push_back(criterion.at_ns);
    }
    std::sort(capture_times.begin(), capture_times.end());
    capture_times.erase(
        std::unique(capture_times.begin(), capture_times.end()),
        capture_times.end());

    EvidenceRecord record;
    record.scenario_id = spec.id;
    record.category = spec.category;
    record.seed = spec.engine.seed;
    record.step_ns = step_ns;
    record.requirements = spec.requirements;
    record.hazards = spec.hazards;

    engine.start();
    if (observer) observer(engine);
    std::size_t next_capture = 0;
    while (true) {
        const sim::TimeNs now_ns = engine.time_ns();
        while (next_capture < capture_times.size() &&
               capture_times[next_capture] == now_ns) {
            record.samples.push_back(capture_sample(engine));
            ++next_capture;
        }
        if (now_ns >= end_ns) break;
        engine.step();
        if (observer) observer(engine);
    }

    for (const Criterion& criterion : spec.criteria) {
        const detail::ResolvedSignal signal =
            detail::resolve_signal(schema, criterion.signal);
        const auto sample_it = std::find_if(
            record.samples.begin(), record.samples.end(),
            [&](const EvidenceSample& sample) {
                return sample.time_ns == criterion.at_ns;
            });
        if (sample_it == record.samples.end()) {
            throw std::logic_error("criterion sample was not captured");
        }
        CriterionResult result;
        result.name = criterion.name;
        result.actual =
            sample_it->values[detail::sample_index(schema, signal)];
        result.expected = criterion.expected;
        result.tolerance = criterion.tolerance;
        result.comparison = criterion.comparison;
        switch (criterion.comparison) {
            case Comparison::AtLeast:
                result.satisfied = result.actual >= result.expected;
                break;
            case Comparison::AtMost:
                result.satisfied = result.actual <= result.expected;
                break;
            case Comparison::Near:
                result.satisfied =
                    std::abs(result.actual - result.expected) <=
                    result.tolerance;
                break;
        }
        record.criteria.push_back(result);
    }

    finalize_evidence(record);
    return record;
}

}  // namespace controlcore::scenarios
