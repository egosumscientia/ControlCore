#include "controlcore/scenarios/communication.hpp"
#include "controlcore/scenarios/fault_library.hpp"
#include "controlcore/scenarios/fault_plan.hpp"
#include "controlcore/scenarios/library.hpp"
#include "controlcore/scenarios/peripherals.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::scenarios;
namespace power = controlcore::power;
namespace emulation = controlcore::emulation;
namespace peripherals = controlcore::peripherals;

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

#define CHECK_PASS(evidence)                                                \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(evidence).passed) {                                           \
            std::cerr << (evidence).summary() << "\n";                     \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

const CriterionResult* find_result(const EvidenceRecord& evidence,
                                   const std::string& name) {
    for (const CriterionResult& result : evidence.criteria) {
        if (result.name == name) return &result;
    }
    return nullptr;
}

void check_reproducible(const ScenarioSpec& spec) {
    const EvidenceRecord first = run_scenario(spec);
    const EvidenceRecord second = run_scenario(spec);
    CHECK_PASS(first);
    CHECK_PASS(second);
    CHECK(first.digest == second.digest);
    CHECK(first.samples.size() == second.samples.size());
    CHECK(first.digest.size() == 64);
    CHECK(!first.summary().empty());
}

bool criterion_ok(const EvidenceRecord& evidence, const std::string& name) {
    const CriterionResult* result = find_result(evidence, name);
    return result != nullptr && result->satisfied;
}

void check_peripheral_reproducible(EvidenceRecord (*scenario)()) {
    const EvidenceRecord first = scenario();
    const EvidenceRecord second = scenario();
    CHECK_PASS(first);
    CHECK_PASS(second);
    CHECK(first.digest == second.digest);
    CHECK(first.digest.size() == 64);
}

void check_communication_reproducible(const CommunicationScenarioSpec& spec) {
    const EvidenceRecord first = run_communication_scenario(spec);
    const EvidenceRecord second = run_communication_scenario(spec);
    CHECK_PASS(first);
    CHECK_PASS(second);
    CHECK(first.digest == second.digest);
    CHECK(first.digest.size() == 64);
}

}  // namespace

TEST(fault_plan_groups_families_and_preserves_activation) {
    std::vector<FaultEvent> events = {
        power::FaultSpec{power::FaultType::ShortedSwitch, 0, 0.1, 0.2, 0.0},
        power::FaultSpec{power::FaultType::PowerLoss, 0, 0.5, 0.0, 0.0},
        emulation::FaultWindow{emulation::EmulationFaultType::SensorStuck,
                               0.2, 0.1, 0.0},
        peripherals::FaultWindow{
            peripherals::PeripheralFaultType::UartDisconnected, 0.3, 0.0, 0.0}};

    CHECK(family_of(events[0]) == FaultFamily::Power);
    CHECK(family_of(events[2]) == FaultFamily::Emulation);
    CHECK(family_of(events[3]) == FaultFamily::Peripheral);
    CHECK(fault_is_transient(events[0]));
    CHECK(!fault_is_transient(events[1]));
    CHECK_NEAR(fault_start_s(events[3]), 0.3, 1e-12);

    const power::FaultSchedule power = power_schedule(events);
    CHECK_NEAR(power.specs().size(), 2, 0);
    CHECK((power.state_at(0.15).shorted_switches & 1u) != 0u);
    CHECK(power.state_at(0.55).power_loss);

    const emulation::FaultSchedule emulation = emulation_schedule(events);
    CHECK(emulation.active(emulation::EmulationFaultType::SensorStuck, 0.25));
    CHECK(!emulation.active(emulation::EmulationFaultType::SensorStuck, 0.35));

    const peripherals::FaultSchedule peripheral = peripheral_schedule(events);
    CHECK(peripheral.active(
        peripherals::PeripheralFaultType::UartDisconnected, 0.3));
    CHECK(!peripheral.active(
        peripherals::PeripheralFaultType::UartDisconnected, 0.29));
}

TEST(coverage_catalog_reports_scenarios_and_gaps) {
    const CoverageSummary summary = coverage_summary();
    CHECK_NEAR(summary.total, 50, 0);
    CHECK_NEAR(summary.with_scenario, 50, 0);
    CHECK_NEAR(summary.mechanism_only, 0, 0);
    CHECK_NEAR(summary.by_category[1], 9, 0);   // Electrical
    CHECK_NEAR(summary.by_category[2], 11, 0);  // Mechanical
    CHECK_NEAR(summary.by_category[3], 0, 0);   // Thermal (condition-based)
    CHECK_NEAR(summary.by_category[4], 18, 0);  // Sensory
    CHECK_NEAR(summary.by_category[5], 12, 0);  // Communication

    bool all_covered = true;
    for (const FaultCoverageEntry& entry : coverage_catalog()) {
        if (entry.scenarios.empty()) all_covered = false;
    }
    CHECK(all_covered);
}

TEST(nominal_and_electrical_scenarios_are_reproducible) {
    check_reproducible(nominal_dc_motor());
    check_reproducible(electrical_switch_short_transient());
    check_reproducible(electrical_power_loss_persistent());

    const EvidenceRecord nominal = run_scenario(nominal_dc_motor());
    const CriterionResult* speed =
        find_result(nominal, "speed_rises");
    CHECK(speed != nullptr);
    if (speed != nullptr) CHECK(speed->satisfied);

    const EvidenceRecord shorted = run_scenario(
        electrical_switch_short_transient());
    const CriterionResult* detected =
        find_result(shorted, "shoot_through_detected");
    CHECK(detected != nullptr);
    if (detected != nullptr) CHECK_NEAR(detected->actual, 1.0, 0.0);
}

TEST(mechanical_scenarios_detect_jam_loss_brake_and_actuator) {
    check_reproducible(mechanical_load_jam_transient());
    check_reproducible(mechanical_load_loss_persistent());
    check_reproducible(mechanical_brake_stuck());
    check_reproducible(mechanical_actuator_stuck());

    const EvidenceRecord jam = run_scenario(mechanical_load_jam_transient());
    const CriterionResult* cleared = find_result(jam, "jam_cleared");
    CHECK(cleared != nullptr);
    if (cleared != nullptr) CHECK(cleared->satisfied);

    const EvidenceRecord brake = run_scenario(mechanical_brake_stuck());
    const CriterionResult* stuck = find_result(brake, "brake_stuck");
    CHECK(stuck != nullptr);
    if (stuck != nullptr) CHECK(stuck->satisfied);
}

TEST(thermal_scenarios_reproduce_stress_conditions) {
    check_reproducible(thermal_overload_high_ambient());
    check_reproducible(thermal_cooling_degraded());

    const EvidenceRecord hot = run_scenario(thermal_overload_high_ambient());
    const CriterionResult* heated = find_result(hot, "winding_heated");
    CHECK(heated != nullptr);
    if (heated != nullptr) {
        CHECK(heated->satisfied);
        CHECK(heated->actual > 334.15);
    }
}

TEST(sensory_scenarios_detect_encoder_and_sensor_faults) {
    check_reproducible(sensory_encoder_disconnect());
    check_reproducible(sensory_sensor_stuck_and_out_of_range());
    check_reproducible(sensory_sensor_disconnected());

    const EvidenceRecord lost = run_scenario(sensory_encoder_disconnect());
    const CriterionResult* invalid = find_result(lost, "encoder_invalid");
    CHECK(invalid != nullptr);
    if (invalid != nullptr) CHECK(invalid->satisfied);

    const EvidenceRecord stuck =
        run_scenario(sensory_sensor_stuck_and_out_of_range());
    const CriterionResult* current_stuck = find_result(stuck, "current_stuck");
    const CriterionResult* voltage_range =
        find_result(stuck, "voltage_out_of_range");
    CHECK(current_stuck != nullptr);
    CHECK(voltage_range != nullptr);
    if (current_stuck != nullptr) CHECK(current_stuck->satisfied);
    if (voltage_range != nullptr) CHECK(voltage_range->satisfied);
}

TEST(communication_scenarios_cover_nominal_retries_and_failure) {
    check_communication_reproducible(comm_modbus_nominal());
    check_communication_reproducible(comm_uart_disconnect_transient());
    check_communication_reproducible(comm_uart_disconnect_persistent());
    check_communication_reproducible(comm_uart_parity_transient());
    check_communication_reproducible(comm_uart_framing_transient());

    const EvidenceRecord nominal = run_communication_scenario(
        comm_modbus_nominal());
    const CriterionResult* attempts = find_result(nominal, "attempts");
    CHECK(attempts != nullptr);
    if (attempts != nullptr) CHECK_NEAR(attempts->actual, 1.0, 0.0);

    const EvidenceRecord persistent = run_communication_scenario(
        comm_uart_disconnect_persistent());
    const CriterionResult* failed_attempts =
        find_result(persistent, "attempts");
    CHECK(failed_attempts != nullptr);
    if (failed_attempts != nullptr) CHECK_NEAR(failed_attempts->actual, 3.0, 0.0);
}

TEST(coverage_entries_reference_known_scenarios) {
    const std::vector<std::string> known = {
        "nominal_dc_motor",
        "electrical_switch_short_transient",
        "electrical_power_loss_persistent",
        "mechanical_load_jam_transient",
        "mechanical_load_loss_persistent",
        "mechanical_brake_stuck",
        "mechanical_actuator_stuck",
        "thermal_overload_high_ambient",
        "thermal_cooling_degraded",
        "sensory_encoder_disconnect",
        "sensory_sensor_stuck_and_out_of_range",
        "sensory_sensor_disconnected",
        "comm_modbus_nominal",
        "comm_uart_disconnect_transient",
        "comm_uart_disconnect_persistent",
        "comm_uart_parity_transient",
        "comm_uart_framing_transient",
        "electrical_open_switch_diode",
        "electrical_phase_loss_branch_short",
        "sensory_analog_faults",
        "sensory_encoder_signal_faults",
        "sensory_brake_faults",
        "sensory_load_stuck",
        "sensory_load_open_short",
        "mechanical_actuator_open",
        "mechanical_actuator_short",
        "mechanical_actuator_degraded",
        "b10_uart_faults",
        "b10_spi_faults",
        "b10_i2c_faults",
        "b10_gpio_faults",
        "b10_adc_faults",
        "b10_pwm_fault",
        "b10_encoder_glitch",
        "b10_watchdog_timeout"};
    std::set<std::string> faults;
    bool references_known = true;
    bool unique_faults = true;
    for (const FaultCoverageEntry& entry : coverage_catalog()) {
        if (!faults.insert(entry.fault).second) unique_faults = false;
        for (const std::string& scenario : entry.scenarios) {
            if (std::find(known.begin(), known.end(), scenario) ==
                known.end()) {
                references_known = false;
            }
        }
    }
    CHECK(references_known);
    CHECK(unique_faults);
    CHECK_NEAR(faults.size(), 50, 0);
}

TEST(remaining_power_and_emulation_scenarios_are_reproducible) {
    check_reproducible(electrical_open_switch_diode());
    check_reproducible(electrical_phase_loss_branch_short());
    check_reproducible(sensory_analog_faults());
    check_reproducible(sensory_encoder_signal_faults());
    check_reproducible(sensory_brake_faults());
    check_reproducible(sensory_load_stuck());
    check_reproducible(sensory_load_open_short());
    check_reproducible(mechanical_actuator_open());
    check_reproducible(mechanical_actuator_short());
    check_reproducible(mechanical_actuator_degraded());

    const EvidenceRecord diode = run_scenario(electrical_open_switch_diode());
    CHECK(criterion_ok(diode, "open_diode_voltage"));
    const EvidenceRecord shorted =
        run_scenario(electrical_phase_loss_branch_short());
    CHECK(criterion_ok(shorted, "branch_short_current"));
    CHECK(criterion_ok(shorted, "branch_short_bus_recovery"));

    const EvidenceRecord analog = run_scenario(sensory_analog_faults());
    const CriterionResult* gain = find_result(analog, "gain_error_value");
    CHECK(gain != nullptr);
    if (gain != nullptr) CHECK_NEAR(gain->actual, 3.0, 1e-12);

    const EvidenceRecord encoder =
        run_scenario(sensory_encoder_signal_faults());
    CHECK(criterion_ok(encoder, "stuck_flag"));
    CHECK(criterion_ok(encoder, "loss_a_channel"));
    CHECK(criterion_ok(encoder, "loss_b_channel"));

    const EvidenceRecord brake = run_scenario(sensory_brake_faults());
    CHECK(criterion_ok(brake, "stuck_released_flag"));
    CHECK(criterion_ok(brake, "coil_open_engaged"));
    CHECK(criterion_ok(brake, "coil_short_fault"));

    const EvidenceRecord load = run_scenario(sensory_load_open_short());
    CHECK(criterion_ok(load, "load_open_flag"));
    CHECK(criterion_ok(load, "load_short_flag"));

    const EvidenceRecord actuator_short =
        run_scenario(mechanical_actuator_short());
    CHECK(criterion_ok(actuator_short, "short_at_maximum"));
}

TEST(peripheral_scenarios_are_reproducible_and_observable) {
    check_peripheral_reproducible(b10_uart_faults);
    check_peripheral_reproducible(b10_spi_faults);
    check_peripheral_reproducible(b10_i2c_faults);
    check_peripheral_reproducible(b10_gpio_faults);
    check_peripheral_reproducible(b10_adc_faults);
    check_peripheral_reproducible(b10_pwm_fault);
    check_peripheral_reproducible(b10_encoder_glitch);
    check_peripheral_reproducible(b10_watchdog_timeout);

    const EvidenceRecord uart = b10_uart_faults();
    CHECK(criterion_ok(uart, "uart_tx_overrun"));
    CHECK(criterion_ok(uart, "uart_overrun_dropped"));
    CHECK(criterion_ok(uart, "uart_collision_a"));
    CHECK(criterion_ok(uart, "uart_collision_recovery"));

    const EvidenceRecord spi = b10_spi_faults();
    CHECK(criterion_ok(spi, "spi_busy"));
    CHECK(criterion_ok(spi, "spi_mode_mismatch"));
    CHECK(criterion_ok(spi, "spi_chip_select"));
    CHECK(criterion_ok(spi, "spi_overrun"));
    CHECK(criterion_ok(spi, "spi_mode_recovery_value"));

    const EvidenceRecord i2c = b10_i2c_faults();
    CHECK(criterion_ok(i2c, "i2c_nack"));
    CHECK(criterion_ok(i2c, "i2c_busy"));
    CHECK(criterion_ok(i2c, "i2c_timeout"));
    CHECK(criterion_ok(i2c, "i2c_recovery_value"));

    const EvidenceRecord gpio = b10_gpio_faults();
    CHECK(criterion_ok(gpio, "gpio_stuck_high"));
    CHECK(criterion_ok(gpio, "gpio_stuck_low"));
    CHECK(criterion_ok(gpio, "gpio_short"));
    CHECK(criterion_ok(gpio, "gpio_recovery"));

    const EvidenceRecord adc = b10_adc_faults();
    CHECK(criterion_ok(adc, "adc_overrange"));
    CHECK(criterion_ok(adc, "adc_overrun"));
    CHECK(criterion_ok(adc, "adc_recovery"));

    CHECK(criterion_ok(b10_pwm_fault(), "pwm_fault"));
    CHECK(criterion_ok(b10_encoder_glitch(), "encoder_glitch"));
    CHECK(criterion_ok(b10_watchdog_timeout(), "watchdog_timeout"));
}

TEST(scenario_validation_rejects_invalid_definitions) {
    ScenarioSpec bad_duration = nominal_dc_motor();
    bad_duration.duration_ns = 49'999'999;
    CHECK_THROWS_AS(run_scenario(bad_duration), std::invalid_argument);

    ScenarioSpec unknown_signal = nominal_dc_motor();
    unknown_signal.criteria[0].signal.name = "not_a_signal";
    CHECK_THROWS_AS(run_scenario(unknown_signal), std::invalid_argument);

    ScenarioSpec output_stimulus = nominal_dc_motor();
    output_stimulus.stimuli[0].signal = {SignalKind::Output, "rotor_speed"};
    CHECK_THROWS_AS(run_scenario(output_stimulus), std::invalid_argument);

    ScenarioSpec no_criteria = nominal_dc_motor();
    no_criteria.criteria.clear();
    CHECK_THROWS_AS(run_scenario(no_criteria), std::invalid_argument);

    ScenarioSpec bad_fault = nominal_dc_motor();
    bad_fault.faults = {power::FaultSpec{
        power::FaultType::OpenSwitch, 0, -1.0, 0.0, 0.0}};
    CHECK_THROWS_AS(run_scenario(bad_fault), std::invalid_argument);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: "
                      << error.what() << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ")
                  << test.name << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
