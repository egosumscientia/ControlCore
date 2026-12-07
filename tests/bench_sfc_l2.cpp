#include "controlcore/sequence/sfc_runtime.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>
#include <numeric>
#include <vector>

namespace {
thread_local bool g_in_scan = false;
std::size_t g_scan_allocations = 0;

double percentile(const std::vector<double>& values, double fraction) {
    const std::size_t index = std::min(
        values.size() - 1,
        static_cast<std::size_t>(std::llround((values.size() - 1) * fraction)));
    return values[index];
}

controlcore::sequence::SfcPlan make_plan() {
    using namespace controlcore::sequence;
    constexpr std::size_t steps = 512;
    SfcPlan plan;
    plan.run_id = "bench-l2";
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
        SfcPlanStep step;
        step.initial = index == 0;
        step.action_start = static_cast<std::uint16_t>(plan.actions.size());
        step.action_count = 1;
        plan.actions.push_back({SfcQualifier::N, 0, -1});
        plan.steps.push_back(step);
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

void* operator new(std::size_t size) {
    if (g_in_scan) ++g_scan_allocations;
    if (void* pointer = std::malloc(size)) return pointer;
    throw std::bad_alloc();
}
void operator delete(void* pointer) noexcept { std::free(pointer); }
void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }

int main(int argc, char** argv) {
    using namespace controlcore::sequence;
    const int iterations = argc > 1 ? std::max(1, std::atoi(argv[1])) : 1'000'000;
    SfcRuntime runtime;
    std::string error;
    if (!runtime.load(make_plan(), &error)) {
        std::cerr << "load failed: " << error << "\n";
        return 1;
    }
    if (!runtime.start(0)) {
        std::cerr << "start failed\n";
        return 1;
    }
    std::vector<double> durations(static_cast<std::size_t>(iterations));
    std::size_t fired = 0;
    for (int index = 0; index < iterations; ++index) {
        const auto begin = std::chrono::steady_clock::now();
        g_in_scan = true;
        const SfcScanResult result = runtime.scan(
            static_cast<TimeNs>(index + 1) * 1'000'000, true, false);
        g_in_scan = false;
        const auto end = std::chrono::steady_clock::now();
        fired += result.fired_count;
        durations[static_cast<std::size_t>(index)] =
            std::chrono::duration<double, std::micro>(end - begin).count();
    }
    std::sort(durations.begin(), durations.end());
    const double mean = std::accumulate(durations.begin(), durations.end(), 0.0) /
                        static_cast<double>(durations.size());
    std::cout << std::fixed << std::setprecision(3)
              << "{\"iterations\":" << iterations
              << ",\"steps\":512,\"transitions\":512,\"fired\":" << fired
              << ",\"scan_allocations\":" << g_scan_allocations
              << ",\"mean_us\":" << mean
              << ",\"p50_us\":" << percentile(durations, 0.50)
              << ",\"p95_us\":" << percentile(durations, 0.95)
              << ",\"p99_us\":" << percentile(durations, 0.99)
              << ",\"max_us\":" << durations.back()
              << "}\n";
    return 0;
}
