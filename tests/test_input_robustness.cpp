// CC-ROB-01: entradas numéricas no finitas en el núcleo de control.
#include "controlcore/control/controller.hpp"
#include "controlcore/control/position_profile.hpp"
#include "controlcore/api/family_runtime.hpp"

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using controlcore::control::ControlMode;
using controlcore::control::ControllerConfig;
using controlcore::control::MotorController;
using controlcore::control::PositionProfile;
using controlcore::control::PositionProfileConfig;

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
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                          \
    void name();                                                            \
    static Registrar registrar_##name(#name, name);                         \
    void name()

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_THROWS_AS(expression, exception_type)                         \
    do {                                                                    \
        ++g_checks;                                                         \
        bool threw_ = false;                                                \
        try {                                                               \
            (void)(expression);                                             \
        } catch (const exception_type&) {                                   \
            threw_ = true;                                                  \
        } catch (...) {                                                     \
        }                                                                   \
        if (!threw_) {                                                      \
            std::cerr << "Expected " #exception_type " from " #expression   \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

TEST(position_reference_rejects_non_finite_values) {
    ControllerConfig config;
    config.mode = ControlMode::Speed;
    MotorController controller(config);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK_THROWS_AS(controller.set_position_reference_rad(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_position_reference_rad(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_position_reference_rad(-inf), std::invalid_argument);
    CHECK(controller.config().mode == ControlMode::Speed);
    controller.set_position_reference_rad(1.5);
    CHECK(controller.config().mode == ControlMode::Position);
}

TEST(speed_and_torque_references_reject_non_finite_values) {
    ControllerConfig config;
    MotorController controller(config);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK_THROWS_AS(controller.set_speed_reference_rpm(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_speed_reference_rpm(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_torque_reference_nm(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_torque_reference_nm(inf), std::invalid_argument);
}

TEST(family_runtime_rejects_non_finite_without_mode_change) {
    controlcore::api::FamilyRuntime runtime;
    runtime.set_speed_reference(100.0);
    CHECK(runtime.snapshot().at("mode") == "speed");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK_THROWS_AS(runtime.set_speed_reference(nan), std::invalid_argument);
    CHECK_THROWS_AS(runtime.set_speed_reference(inf), std::invalid_argument);
    CHECK(runtime.snapshot().at("mode") == "speed");
    runtime.set_position_reference(1.0);
    CHECK(runtime.snapshot().at("mode") == "position");
    CHECK_THROWS_AS(runtime.set_position_reference(nan), std::invalid_argument);
    CHECK_THROWS_AS(runtime.set_position_reference(inf), std::invalid_argument);
    CHECK(runtime.snapshot().at("mode") == "position");
    CHECK_THROWS_AS(runtime.set_torque_reference(nan), std::invalid_argument);
}

TEST(position_profile_rejects_non_finite_target_and_step) {
    PositionProfileConfig config;
    PositionProfile profile(config);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK_THROWS_AS(profile.set_target(nan), std::invalid_argument);
    CHECK_THROWS_AS(profile.set_target(inf), std::invalid_argument);
    CHECK_THROWS_AS(profile.update(nan), std::invalid_argument);
    CHECK_THROWS_AS(profile.update(inf), std::invalid_argument);
}

}  // namespace

int main() {
    for (const TestCase& test : registry()) {
        test.fn();
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? 0 : 1;
}
