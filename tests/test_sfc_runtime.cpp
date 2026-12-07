#include "controlcore/sequence/sfc_runtime.hpp"

#include <iostream>
#include <string>

namespace {
using namespace controlcore::sequence;
int failures = 0;
void check(bool condition, const char* name) {
    if (!condition) {
        std::cerr << "FAIL " << name << "\n";
        ++failures;
    }
}

SfcPlan timer_plan(int timer_ms = 2, int watchdog_ms = 100) {
    SfcPlan plan;
    plan.run_id = "test-l2";
    plan.sequence_id = "seq-test";
    plan.artifact_sha256 = "sha256:test";
    plan.scan_period_ms = 1;
    plan.watchdog_ms = watchdog_ms;
    plan.max_transitions_per_scan = 1;
    plan.initial_step = 0;
    plan.output_refs = {"cmd-run"};
    plan.output_commands = {SfcCommand::None};
    plan.steps = {{true, 0, 1}, {false, 1, 0}};
    plan.step_ids = {"s0", "s1"};
    plan.actions = {{SfcQualifier::N, 0, -1}};
    SfcPlanNode node;
    node.op = SfcNodeOp::Timer;
    node.timer_step = 0;
    node.timer_ms = timer_ms;
    plan.nodes = {node};
    plan.transition_steps = {0, 1};
    plan.transitions = {{0, 0, 1, 1, 1}};
    plan.transition_ids = {"t0"};
    return plan;
}

}  // namespace

int main() {
    {
        SfcRuntime runtime;
        std::string error;
        check(runtime.load(timer_plan(), &error), "load timer plan");
        check(runtime.start(0), "start");
        const SfcScanResult first = runtime.scan(1'000'000, true, false);
        check(first.fired_count == 0, "timer waits");
        const SfcScanResult second = runtime.scan(2'000'000, true, false);
        check(second.fired_count == 1 && second.fired_transition[0] == 0, "timer fires");
        check(runtime.snapshot().active_step_ids == std::vector<std::string>{"s1"}, "step advanced");
    }
    {
        SfcRuntime runtime;
        check(runtime.load(timer_plan(2, 2)), "load watchdog plan");
        check(runtime.start(0), "start watchdog");
        (void)runtime.scan(1'000'000, true, false);
        const SfcScanResult result = runtime.scan(4'000'000, true, false);
        check(result.safe_entered && result.safe_reason == SfcSafeReason::Watchdog, "watchdog safe");
        check(result.stop_requested, "watchdog requests stop");
        check(runtime.snapshot().status == SfcStatus::Safe, "watchdog status");
    }
    {
        SfcRuntime runtime;
        check(runtime.load(timer_plan(2, 100)), "load regression plan");
        check(runtime.start(100'000'000), "start regression");
        const SfcScanResult result = runtime.scan(98'000'000, true, false);
        check(result.safe_entered && result.safe_reason == SfcSafeReason::TimeRegression, "time regression safe");
    }
    {
        SfcRuntime runtime;
        check(runtime.load(timer_plan()), "load protection plan");
        check(runtime.start(0), "start protection");
        const SfcScanResult result = runtime.scan(1'000'000, false, false);
        check(result.safe_entered && result.safe_reason == SfcSafeReason::Protection, "protection safe");
    }
    {
        SfcPlan plan = timer_plan();
        plan.steps.assign(kMaxSteps + 1, SfcPlanStep{false, 0, 0});
        SfcRuntime runtime;
        std::string error;
        check(!runtime.load(plan, &error), "capacity rejected");
        check(!error.empty(), "capacity error reported");
    }
    {
        SfcRuntime runtime;
        check(runtime.load(timer_plan()), "load double start plan");
        check(runtime.start(0), "first start");
        check(!runtime.start(1), "second start rejected");
        runtime.stop();
        check(runtime.snapshot().status == SfcStatus::Stopped, "stop status");
        check(runtime.start(2), "restart after stop");
    }
    std::cout << (failures == 0 ? "OK" : "FAILED") << " sfc runtime cases\n";
    return failures == 0 ? 0 : 1;
}
