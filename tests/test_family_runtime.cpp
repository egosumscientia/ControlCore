#include "controlcore/api/family_runtime.hpp"
#include "controlcore/config/configuration.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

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

#define CHECK_NEAR(actual, expected, tolerance)                             \
    do {                                                                    \
        ++g_checks;                                                         \
        const double a_ = (actual);                                         \
        const double e_ = (expected);                                       \
        if (std::abs(a_ - e_) > (tolerance)) {                              \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_          \
                      << ", expected " << e_ << " +/- " << (tolerance)      \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

double reference_speed(const std::string& family) {
    if (family == "stepper") return 60.0;
    if (family == "srm") return 90.0;
    return 500.0;
}

double tolerance_fraction(const std::string&) { return 0.05; }

// Speed acceptance is evaluated as the mean over a 200 ms window. The
// instantaneous measurement of a switched machine (BLDC, stepper, SRM)
// contains the physical commutation ripple; the regulator controls the mean,
// as a filtered industrial speed measurement does.
double mean_speed(controlcore::api::FamilyRuntime& runtime,
                  int milliseconds = 200) {
    double sum = 0.0;
    for (int i = 0; i < milliseconds; ++i) {
        runtime.advance_ms(1);
        sum += std::stod(runtime.snapshot().at("speed_rpm"));
    }
    return sum / static_cast<double>(milliseconds);
}

std::map<std::string, std::string> run_variant(
    controlcore::api::FamilyRuntime& runtime, const std::string& family,
    const std::string& variant) {
    runtime.select(family, variant);
    (void)runtime.command("enable", 0.0);
    (void)runtime.command("start", reference_speed(family));
    runtime.advance_ms(3000);
    std::map<std::string, std::string> snapshot = runtime.snapshot();
    snapshot["measured_mean_speed"] =
        std::to_string(mean_speed(runtime));
    return snapshot;
}

}  // namespace

TEST(catalog_covers_seven_families_and_sixteen_variants) {
    controlcore::api::FamilyRuntime runtime;
    const auto families = runtime.families();
    CHECK(families.size() == 16);
    std::set<std::string> distinct;
    for (const auto& entry : families) {
        distinct.insert(entry.at("family"));
    }
    CHECK(distinct.size() == 7);
}

TEST(all_sixteen_variants_run_within_family_acceptance_bands) {
    controlcore::api::FamilyRuntime runtime;
    for (const auto& entry : runtime.families()) {
        const std::string family = entry.at("family");
        const std::string variant = entry.at("variant");
        try {
            const auto snapshot = run_variant(runtime, family, variant);
            CHECK(snapshot.at("state") == "RUNNING");
            CHECK(snapshot.at("protection_latched") == "false");
            CHECK(snapshot.at("family_latched") == "false");
            CHECK(snapshot.at("valid") == "true");
            const double expected = reference_speed(family);
            const double tolerance =
                std::abs(expected) * tolerance_fraction(family);
            CHECK_NEAR(std::stod(snapshot.at("measured_mean_speed")),
                       expected, tolerance);
        } catch (const std::exception& error) {
            std::cerr << "EXCEPTION " << family << "/" << variant << ": "
                      << error.what() << "\n";
            ++g_failures;
        }
    }
}

TEST(family_configuration_validates_applies_and_recovers) {
    controlcore::config::Configuration configuration =
        controlcore::config::Configuration::defaults(1, 0);
    configuration.set(controlcore::config::ParameterId::FamilyMotor, 2.0);
    configuration.set(controlcore::config::ParameterId::FamilyVariant, 5.0);
    configuration.set(controlcore::config::ParameterId::FamilyMaxCurrentA, 2.0);
    configuration.set(controlcore::config::ParameterId::FamilyMaxSpeedRpm, 800.0);
    CHECK(configuration.validate().valid());

    controlcore::config::Configuration parsed;
    std::string error;
    CHECK(controlcore::config::Configuration::parse_frame(
        configuration.frame(), parsed, error));
    CHECK(parsed.value(controlcore::config::ParameterId::FamilyVariant) == 5.0);

    controlcore::api::FamilyRuntime runtime;
    CHECK(runtime.configure(configuration));
    const auto snapshot = runtime.snapshot();
    CHECK(snapshot.at("family") == "pmsm");
    CHECK(snapshot.at("variant") == "spm");
    CHECK_NEAR(std::stod(snapshot.at("maximum_current_a")), 2.0, 1e-12);
    CHECK(runtime.verify(configuration));

    controlcore::config::Configuration invalid = configuration;
    invalid.set(controlcore::config::ParameterId::FamilyVariant, 0.0);
    invalid.set(controlcore::config::ParameterId::FamilyMotor, 2.0);
    CHECK(!runtime.configure(invalid));

    controlcore::config::Configuration bad_srm = configuration;
    bad_srm.set(controlcore::config::ParameterId::FamilySrmTurnOnDeg, 180.0);
    bad_srm.set(controlcore::config::ParameterId::FamilySrmTurnOffDeg, 180.0);
    CHECK(!bad_srm.validate().valid());
}

TEST(family_phase_loss_trips_and_latches) {
    controlcore::api::FamilyRuntime runtime;
    runtime.select("induction", "squirrel_cage");
    (void)runtime.command("enable", 0.0);
    (void)runtime.command("start", 500.0);
    runtime.advance_ms(1000);
    runtime.inject_fault("phase_loss", true);
    runtime.advance_ms(400);
    const auto snapshot = runtime.snapshot();
    CHECK(snapshot.at("state") == "FAULT");
    CHECK(snapshot.at("family_fault") == "PhaseLoss");
    CHECK(snapshot.at("family_latched") == "true");
    CHECK(snapshot.at("protection_latched") == "false");
}

TEST(dc_position_mode_reaches_target) {
    controlcore::api::FamilyRuntime runtime;
    runtime.select("dc", "pmdc");
    (void)runtime.command("enable", 0.0);
    (void)runtime.command("start", 0.0);
    runtime.advance_ms(20);
    runtime.set_position_reference(2.0);
    runtime.advance_ms(4000);
    const auto snapshot = runtime.snapshot();
    CHECK(snapshot.at("state") == "RUNNING");
    CHECK_NEAR(std::stod(snapshot.at("position_rad")), 2.0, 0.05);
    CHECK(snapshot.at("mode") == "position");
}

TEST(family_runtime_is_deterministic) {
    auto run = [] {
        controlcore::api::FamilyRuntime runtime;
        const auto snapshot = run_variant(runtime, "pmsm", "ipm");
        return snapshot;
    };
    const auto first = run();
    const auto second = run();
    CHECK_NEAR(std::stod(first.at("speed_rpm")),
               std::stod(second.at("speed_rpm")), 1.0e-9);
    CHECK_NEAR(std::stod(first.at("current_a")),
               std::stod(second.at("current_a")), 1.0e-9);
    CHECK_NEAR(std::stod(first.at("position_rad")),
               std::stod(second.at("position_rad")), 1.0e-9);
}

int main() {
    for (const TestCase& test : registry()) {
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << "EXCEPTION in " << test.name << ": " << error.what()
                      << "\n";
            ++g_failures;
        }
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
