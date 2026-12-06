#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::sim;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back(TestCase{name, std::move(fn)});
    }
};

#define TEST(name)                                                       \
    void name();                                                         \
    static Registrar registrar_##name(#name, name);                      \
    void name()

#define CHECK(condition)                                                  \
    do {                                                                  \
        ++g_checks;                                                       \
        if (!(condition)) {                                               \
            std::cerr << "CHECK failed: " #condition << " at line "       \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                 \
        }                                                                 \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                           \
    do {                                                                  \
        ++g_checks;                                                       \
        const double a_ = (actual);                                       \
        const double e_ = (expected);                                     \
        if (std::abs(a_ - e_) > (tolerance)) {                            \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_        \
                      << ", expected " << e_ << " +/- " << (tolerance)    \
                      << " at line " << __LINE__ << "\n";                 \
            ++g_failures;                                                 \
        }                                                                 \
    } while (false)

#define CHECK_THROWS_AS(expression, exception_type)                       \
    do {                                                                  \
        ++g_checks;                                                       \
        bool threw_ = false;                                              \
        try {                                                             \
            (void)(expression);                                           \
        } catch (const exception_type&) {                                 \
            threw_ = true;                                                \
        } catch (...) {                                                   \
        }                                                                 \
        if (!threw_) {                                                    \
            std::cerr << "Expected " #exception_type " from " #expression \
                      << " at line " << __LINE__ << "\n";                 \
            ++g_failures;                                                 \
        }                                                                 \
    } while (false)

class ExponentialModel final : public PhysicalModel {
public:
    ModelSchema schema() const override {
        return {"exponential", {{"x", "1"}}, {}, {{"x", "1"}}};
    }
    void initialize(State& state, Inputs&) const override { state[0] = 1.0; }
    void derivative(double, const State& state, const Inputs&,
                    State& derivative) const override {
        derivative[0] = -state[0];
    }
    void outputs(double, const State& state, const Inputs&,
                 Outputs& outputs) const override {
        outputs[0] = state[0];
    }
};

class HarmonicModel final : public PhysicalModel {
public:
    ModelSchema schema() const override {
        return {"harmonic",
                {{"x", "1"}, {"v", "1"}},
                {},
                {{"x", "1"}, {"v", "1"}}};
    }
    void initialize(State& state, Inputs&) const override {
        state[0] = 1.0;
        state[1] = 0.0;
    }
    void derivative(double, const State& state, const Inputs&,
                    State& derivative) const override {
        derivative[0] = state[1];
        derivative[1] = -state[0];
    }
    void outputs(double, const State& state, const Inputs&,
                 Outputs& outputs) const override {
        outputs[0] = state[0];
        outputs[1] = state[1];
    }
};

class InputIntegratorModel final : public PhysicalModel {
public:
    ModelSchema schema() const override {
        return {"input_integrator", {{"x", "1"}}, {{"u", "1"}}, {{"x", "1"}}};
    }
    void initialize(State& state, Inputs& inputs) const override {
        state[0] = 0.0;
        inputs[0] = 0.0;
    }
    void derivative(double, const State&, const Inputs& inputs,
                    State& derivative) const override {
        derivative[0] = inputs[0];
    }
    void outputs(double, const State& state, const Inputs&,
                 Outputs& outputs) const override {
        outputs[0] = state[0];
    }
};

double integrate_exponential(TimeNs step_ns, TimeNs duration_ns) {
    auto engine = SimulationEngine(
        EngineConfig{0, step_ns, 42}, std::make_shared<ExponentialModel>());
    engine.start();
    engine.advance(duration_ns);
    return engine.state()[0];
}

}  // namespace

TEST(sha256_known_vectors) {
    CHECK(sha256_hex(std::string("abc")) ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256_hex(std::string("")) ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(rk4_matches_analytic_solution) {
    const double value = integrate_exponential(1'000'000, kNanosecondsPerSecond);
    CHECK_NEAR(value, std::exp(-1.0), 1e-9);
}

TEST(rk4_has_fourth_order_convergence) {
    const double e1 = std::abs(integrate_exponential(100'000'000, kNanosecondsPerSecond) -
                               std::exp(-1.0));
    const double e2 = std::abs(integrate_exponential(50'000'000, kNanosecondsPerSecond) -
                               std::exp(-1.0));
    const double e3 = std::abs(integrate_exponential(25'000'000, kNanosecondsPerSecond) -
                               std::exp(-1.0));
    CHECK(e1 > e2);
    CHECK(e2 > e3);
    CHECK(e1 / e2 > 8.0);
    CHECK(e2 / e3 > 8.0);
}

TEST(clock_advances_exactly_and_resets) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    engine.start();
    for (int i = 0; i < 1000; ++i) engine.step();
    CHECK(engine.time_ns() == 100'000'000);
    engine.pause();
    CHECK_THROWS_AS(engine.advance(100'000), std::logic_error);
    engine.reset();
    CHECK(engine.time_ns() == 0);
    CHECK(engine.state()[0] == 1.0);
}

TEST(multirate_counts_and_stable_order) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    std::vector<std::string> order;
    std::size_t fast = 0, medium = 0, slow = 0;
    TimeNs fast_last = -1, medium_last = -1, slow_last = -1;

    engine.add_periodic_task("1ms", 1'000'000, 0, 2,
        [&](SimulationEngine& e) { ++fast; fast_last = e.time_ns(); order.push_back("1ms"); });
    engine.add_periodic_task("10ms", 10'000'000, 0, 1,
        [&](SimulationEngine& e) { ++medium; medium_last = e.time_ns(); order.push_back("10ms"); });
    engine.add_periodic_task("100ms", 100'000'000, 0, 1,
        [&](SimulationEngine& e) { ++slow; slow_last = e.time_ns(); order.push_back("100ms"); });

    engine.start();
    engine.advance(kNanosecondsPerSecond);

    CHECK(fast == 1000);
    CHECK(medium == 100);
    CHECK(slow == 10);
    CHECK(fast_last == 999'000'000);
    CHECK(medium_last == 990'000'000);
    CHECK(slow_last == 900'000'000);
    CHECK(order.size() >= 3);
    CHECK(order[0] == "10ms");
    CHECK(order[1] == "100ms");
    CHECK(order[2] == "1ms");
    CHECK(engine.tasks()[0].next_due_ns == kNanosecondsPerSecond);
}

TEST(events_have_deterministic_order) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    std::vector<int> order;
    engine.schedule_event(200'000, 5, [&](SimulationEngine&) { order.push_back(1); });
    engine.schedule_event(200'000, 10, [&](SimulationEngine&) { order.push_back(2); });
    engine.schedule_event(200'000, 5, [&](SimulationEngine&) { order.push_back(3); });
    engine.start();
    engine.advance(300'000);
    CHECK(order.size() == 3);
    CHECK(order[0] == 1);
    CHECK(order[1] == 3);
    CHECK(order[2] == 2);
}

TEST(events_run_before_tasks_at_the_same_boundary) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<InputIntegratorModel>());
    std::vector<std::string> order;
    engine.schedule_event(0, 0, [&](SimulationEngine& e) {
        order.push_back("event");
        e.set_input(0, 1.0);
    });
    engine.add_periodic_task("task", 1'000'000, 0, 0, [&](SimulationEngine& e) {
        order.push_back("task");
        e.set_input(0, 0.5);
    });
    engine.start();
    engine.step();
    CHECK(order.size() == 2);
    CHECK(order[0] == "event");
    CHECK(order[1] == "task");
    CHECK_NEAR(engine.state()[0], 0.5 * 100e-6, 1e-15);
}

TEST(events_must_align_with_the_step) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    CHECK_THROWS_AS(engine.schedule_event(150'000, 0, [](SimulationEngine&) {}),
                    std::invalid_argument);
    CHECK_THROWS_AS(engine.schedule_event(-100'000, 0, [](SimulationEngine&) {}),
                    std::invalid_argument);
}

TEST(invalid_configurations_are_rejected) {
    CHECK_THROWS_AS(
        SimulationEngine(EngineConfig{0, 0, 0}, std::make_shared<ExponentialModel>()),
        std::invalid_argument);
    CHECK_THROWS_AS(
        SimulationEngine(EngineConfig{-1, kDefaultStepNs, 0},
                         std::make_shared<ExponentialModel>()),
        std::invalid_argument);
    CHECK_THROWS_AS(
        SimulationEngine(EngineConfig{0, kDefaultStepNs, 0}, nullptr),
        std::invalid_argument);

    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 0}, std::make_shared<ExponentialModel>());
    CHECK_THROWS_AS(
        engine.add_periodic_task("bad", 150'000, 0, 0, [](SimulationEngine&) {}),
        std::invalid_argument);
    CHECK_THROWS_AS(
        engine.add_periodic_task("bad", 1'000'000, 1'000'000, 0,
                                 [](SimulationEngine&) {}),
        std::invalid_argument);
    engine.start();
    CHECK_THROWS_AS(
        engine.add_periodic_task("late", 1'000'000, 0, 0, [](SimulationEngine&) {}),
        std::logic_error);
    engine.pause();
    CHECK_THROWS_AS(engine.advance(150'000), std::logic_error);
    engine.start();
    CHECK_THROWS_AS(engine.advance(150'000), std::invalid_argument);
}

TEST(reset_restores_state_clock_and_event_queue) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    int events = 0;
    engine.schedule_event(0, 0, [&](SimulationEngine&) { ++events; });
    engine.start();
    engine.advance(10 * kDefaultStepNs);
    CHECK(events == 1);
    const std::string hash_before = engine.capture().sha256;
    engine.reset();
    CHECK(engine.time_ns() == 0);
    CHECK(events == 1);
    CHECK(engine.capture().sha256 != hash_before);
    engine.schedule_event(0, 0, [&](SimulationEngine&) { ++events; });
    engine.start();
    engine.advance(10 * kDefaultStepNs);
    CHECK(events == 2);
    CHECK(engine.capture().sha256 == hash_before);
}

TEST(same_configuration_is_bit_exact_and_seed_is_captured) {
    auto run = [](std::uint64_t seed) {
        auto engine = SimulationEngine(
            EngineConfig{0, kDefaultStepNs, seed}, std::make_shared<HarmonicModel>());
        engine.start();
        std::vector<std::string> hashes;
        for (int i = 0; i < 100; ++i) {
            engine.step();
            if (i % 10 == 0) hashes.push_back(engine.capture().sha256);
        }
        return hashes;
    };
    const auto a = run(123);
    const auto b = run(123);
    CHECK(a == b);
    CHECK(a.front() == run(123).front());
    CHECK(run(124).front() != a.front());
}

TEST(coupled_harmonic_model_matches_analytic_solution) {
    auto engine = SimulationEngine(
        EngineConfig{0, 1'000'000, 7}, std::make_shared<HarmonicModel>());
    engine.start();
    engine.advance(kNanosecondsPerSecond);
    CHECK_NEAR(engine.state()[0], std::cos(1.0), 1e-9);
    CHECK_NEAR(engine.state()[1], -std::sin(1.0), 1e-9);
}

TEST(capture_changes_with_state_and_is_reproducible) {
    auto engine = SimulationEngine(
        EngineConfig{0, kDefaultStepNs, 7}, std::make_shared<ExponentialModel>());
    const std::string initial = engine.capture().sha256;
    engine.set_state(0, 2.0);
    const std::string changed = engine.capture().sha256;
    CHECK(initial != changed);
    engine.set_state(0, 1.0);
    CHECK(engine.capture().sha256 == initial);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: " << error.what()
                      << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ") << test.name
                  << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
