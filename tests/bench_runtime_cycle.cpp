#include "controlcore/api/runtime.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

namespace {

double percentile(const std::vector<double>& values, double fraction) {
    if (values.empty()) return 0.0;
    const std::size_t index = std::min(
        values.size() - 1,
        static_cast<std::size_t>(std::llround((values.size() - 1) * fraction)));
    return values[index];
}

controlcore::sequence::SfcPlan make_plan() {
    using namespace controlcore::sequence;
    constexpr std::size_t steps = 512;
    SfcPlan plan;
    plan.run_id = "bench-cycle";
    plan.sequence_id = "seq-bench";
    plan.artifact_sha256 = "sha256:bench";
    plan.scan_period_ms = 1;
    plan.watchdog_ms = 60'000;
    plan.max_transitions_per_scan = 1;
    plan.initial_step = 0;
    plan.output_refs = {"cmd-run"};
    plan.output_commands = {SfcCommand::None};
    plan.variable_names = {"start"};
    plan.variable_kinds = {SfcValueKind::Boolean};
    plan.input_variables = {0};
    for (std::size_t index = 0; index < steps; ++index) {
        plan.steps.push_back({index == 0,
                              static_cast<std::uint16_t>(index), 1});
        plan.actions.push_back({SfcQualifier::N, 0, -1});
        plan.step_ids.push_back("s" + std::to_string(index));
    }
    for (std::size_t index = 0; index < steps; ++index) {
        SfcPlanNode node;
        node.op = SfcNodeOp::Timer;
        node.timer_step = static_cast<std::int32_t>(index);
        node.timer_ms = 1'000'000'000;
        plan.nodes.push_back(node);
        const std::size_t target = (index + 1) % steps;
        plan.transition_steps.push_back(static_cast<std::uint16_t>(index));
        plan.transition_steps.push_back(static_cast<std::uint16_t>(target));
        plan.transitions.push_back({
            static_cast<std::uint16_t>(index),
            static_cast<std::uint16_t>(plan.transition_steps.size() - 2), 1,
            static_cast<std::uint16_t>(plan.transition_steps.size() - 1), 1});
        plan.transition_ids.push_back("t" + std::to_string(index));
    }
    return plan;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace controlcore;
    const int iterations = argc > 1 ? std::max(1, std::atoi(argv[1])) : 100'000;
    const bool with_sfc = argc > 2 && std::string(argv[2]) == "sfc";
    const int warmup = std::max(1, std::min(iterations / 10, 20'000));
    api::Runtime runtime;
    if (with_sfc) {
        if (!runtime.sfc_load(make_plan()) || !runtime.sfc_start()) {
            std::cerr << "unable to arm SFC\n";
            return 1;
        }
    }
    for (int i = 0; i < warmup; ++i) runtime.advance_ms(1);

    std::vector<double> durations(static_cast<std::size_t>(iterations));
    for (int i = 0; i < iterations; ++i) {
        const auto start = std::chrono::steady_clock::now();
        runtime.advance_ms(1);
        const auto end = std::chrono::steady_clock::now();
        durations[static_cast<std::size_t>(i)] =
            std::chrono::duration<double, std::micro>(end - start).count();
    }
    std::sort(durations.begin(), durations.end());
    const double mean = std::accumulate(durations.begin(), durations.end(), 0.0) /
                        static_cast<double>(durations.size());
    std::cout << std::fixed << std::setprecision(3)
              << "{\"iterations\":" << iterations
              << ",\"warmup\":" << warmup
              << ",\"sfc\":" << (with_sfc ? "true" : "false")
              << ",\"sfc_bytes\":" << sizeof(sequence::SfcRuntime)
              << ",\"runtime_bytes\":" << sizeof(api::Runtime)
              << ",\"mean_us\":" << mean
              << ",\"p50_us\":" << percentile(durations, 0.50)
              << ",\"p95_us\":" << percentile(durations, 0.95)
              << ",\"p99_us\":" << percentile(durations, 0.99)
              << ",\"max_us\":" << durations.back()
              << "}\n";
    return 0;
}
