#include "controlcore/api/family_runtime.hpp"
#include "controlcore/api/multi_axis_runtime.hpp"
#include "controlcore/integration/device_backend.hpp"
#include "controlcore/integration/platform_device_link.hpp"
#include "controlcore/platform/virtual_controller.hpp"

#include <cmath>
#include <functional>
#include <iostream>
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

using namespace controlcore;

constexpr std::uint16_t kEnableStart =
    communication::process_image::kCommandEnable |
    communication::process_image::kCommandStart;

double reference_for(const std::string& family) {
    if (family == "stepper") return 60.0;
    if (family == "srm") return 90.0;
    if (family == "induction" || family == "synchronous") return 500.0;
    return 300.0;
}

// Test double for the HIL seam. It is deliberately unavailable: it proves the
// link stays safe and does not pretend to command absent hardware.
class UnavailableHilDevice final : public integration::AxisDeviceBackend {
public:
    [[nodiscard]] integration::DeviceKind kind() const override {
        return integration::DeviceKind::HardwareInTheLoop;
    }
    [[nodiscard]] const char* name() const override { return "hil-test-double"; }
    [[nodiscard]] bool available() const override { return false; }
    [[nodiscard]] bool owns_time() const override { return false; }
    void enable() override { ++commands; }
    void start_speed(double) override { ++commands; }
    void stop() override { ++commands; }
    void reset() override { ++commands; }
    void disable() override { ++commands; }
    bool inject_fault(const std::string&, bool) override { return false; }
    [[nodiscard]] integration::DeviceMeasurement measure() const override {
        return {};
    }
    void advance_ms(int) override { ++advances; }
    int commands = 0;
    int advances = 0;
};

TEST(link_integrates_all_catalog_variants) {
    api::FamilyRuntime runtime;
    std::size_t variants = 0;
    for (const auto& entry : runtime.families()) {
        const std::string family = entry.at("family");
        const std::string variant = entry.at("variant");
        runtime.select(family, variant);
        integration::VirtualBenchDevice device(runtime.bench());
        integration::PlatformDeviceLink link(
            {{{50'000'000, 30'000}, 1}, device});
        link.set_configuration_ok(true);
        const std::uint16_t speed_word = static_cast<std::uint16_t>(
            std::lround(reference_for(family) * 10.0));
        for (int i = 1; i <= 2000; ++i) {
            link.write_command(kEnableStart, speed_word,
                               static_cast<std::uint16_t>(i));
            link.scan(static_cast<std::int64_t>(i) * 1'000'000);
        }
        const integration::DeviceMeasurement state = link.measurement();
        CHECK(state.state == state::State::Running);
        CHECK(std::abs(state.speed_rpm) > 1.0);
        CHECK(!link.safety_latched());
        CHECK((link.fault_flags() &
               (communication::process_image::kFaultWatchdog |
                communication::process_image::kFaultInput |
                communication::process_image::kFaultPersistence |
                communication::process_image::kFaultProtection)) == 0);
        ++variants;
    }
    CHECK(variants == 16);
}

TEST(link_watchdog_stops_without_auto_restart) {
    api::FamilyRuntime runtime;
    runtime.select("dc", "pmdc");
    integration::VirtualBenchDevice device(runtime.bench());
    integration::PlatformDeviceLink link({{{50'000'000, 30'000}, 1}, device});
    link.set_configuration_ok(true);
    std::uint16_t heartbeat = 0;
    for (int i = 1; i <= 500; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Running);

    // The supervisor stops refreshing; commands and heartbeat stay frozen.
    for (int i = 501; i <= 600; ++i) {
        link.write_command(kEnableStart, 6000, heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(!link.output().watchdog_ok);
    CHECK(link.output().stop_requested);
    CHECK(link.safety_latched());
    CHECK((link.fault_flags() &
           communication::process_image::kFaultWatchdog) != 0);
    CHECK(link.measurement().state != state::State::Running);

    // A heartbeat alone does not clear the latch or restart the axis.
    for (int i = 601; i <= 650; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.safety_latched());
    CHECK(link.measurement().state != state::State::Running);

    // An explicit stop/start sequence is required, and it is not automatic.
    link.write_command(communication::process_image::kCommandStop, 0,
                       ++heartbeat);
    link.scan(651'000'000);
    // The start word must be re-issued as a new command after the stop is
    // confirmed; holding the old start word is not a new order.
    for (int i = 652; i <= 900; ++i) {
        link.write_command(0, 0, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Ready);
    for (int i = 901; i <= 1400; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Running);
}

TEST(link_configuration_gate_forces_safe_state) {
    api::FamilyRuntime runtime;
    runtime.select("dc", "pmdc");
    integration::VirtualBenchDevice device(runtime.bench());
    integration::PlatformDeviceLink link({{{50'000'000, 30'000}, 1}, device});
    link.set_configuration_ok(true);
    std::uint16_t heartbeat = 0;
    for (int i = 1; i <= 300; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Running);

    link.set_configuration_ok(false);
    link.scan(301'000'000);
    CHECK(link.output().stop_requested);
    CHECK((link.fault_flags() &
           communication::process_image::kFaultPersistence) != 0);
    CHECK(link.measurement().state != state::State::Running);

    // Restoring the configuration does not restart the axis by itself.
    link.set_configuration_ok(true);
    for (int i = 302; i <= 350; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state != state::State::Running);
    link.write_command(communication::process_image::kCommandStop, 0,
                       ++heartbeat);
    link.scan(351'000'000);
    for (int i = 352; i <= 650; ++i) {
        link.write_command(0, 0, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Ready);
    for (int i = 651; i <= 1100; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Running);
}

TEST(link_protection_trip_is_visible_and_blocks_commands) {
    api::FamilyRuntime runtime;
    runtime.select("dc", "pmdc");
    integration::VirtualBenchDevice device(runtime.bench());
    integration::PlatformDeviceLink link({{{50'000'000, 30'000}, 1}, device});
    link.set_configuration_ok(true);
    std::uint16_t heartbeat = 0;
    for (int i = 1; i <= 500; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().state == state::State::Running);

    CHECK(device.inject_fault("bus_overvoltage", true));
    for (int i = 501; i <= 650; ++i) {
        link.write_command(kEnableStart, 6000, ++heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }
    CHECK(link.measurement().protection_trip);
    CHECK(link.safety_latched());
    CHECK(link.output().stop_requested);
    CHECK((link.fault_flags() &
           communication::process_image::kFaultProtection) != 0);
    CHECK(link.measurement().state != state::State::Running);
}

TEST(link_is_equivalent_to_virtual_platform_controller) {
    api::FamilyRuntime reference_runtime;
    reference_runtime.select("dc", "pmdc");
    api::FamilyRuntime firmware_runtime;
    firmware_runtime.select("dc", "pmdc");

    platform::PlatformConfig platform_config;
    platform_config.kind = platform::PlatformKind::Esp32S3;
    platform_config.scan_period_ns = 1'000'000;
    platform_config.watchdog_ns = 50'000'000;
    platform::VirtualController controller(platform_config,
                                          &reference_runtime.bench());

    integration::VirtualBenchDevice device(firmware_runtime.bench());
    integration::PlatformDeviceLink link({{{50'000'000, 30'000}, 1}, device});
    link.set_configuration_ok(true);

    for (int i = 1; i <= 1000; ++i) {
        const auto heartbeat = static_cast<std::uint16_t>(i);
        controller.registers().set_holding(
            platform::register_map::kCommandWord, kEnableStart);
        controller.registers().set_holding(
            platform::register_map::kSpeedReference, 6000);
        controller.registers().set_holding(
            platform::register_map::kHeartbeat, heartbeat);
        controller.advance_ms(1);

        link.write_command(kEnableStart, 6000, heartbeat);
        link.scan(static_cast<std::int64_t>(i) * 1'000'000);
    }

    const auto reference_snapshot = reference_runtime.snapshot();
    const auto firmware_snapshot = firmware_runtime.snapshot();
    CHECK(reference_snapshot.at("state") == firmware_snapshot.at("state"));
    CHECK(std::abs(std::stod(reference_snapshot.at("speed_rpm")) -
                   std::stod(firmware_snapshot.at("speed_rpm"))) < 0.5);
    CHECK(std::abs(std::stod(reference_snapshot.at("current_a")) -
                   std::stod(firmware_snapshot.at("current_a"))) < 0.05);
    CHECK(link.scan_count() == 1000);
    CHECK(controller.scan_count() == 1000);
}

TEST(link_stays_safe_when_hil_backend_is_unavailable) {
    UnavailableHilDevice device;
    integration::PlatformDeviceLink link({{{50'000'000, 30'000}, 50}, device});
    link.set_configuration_ok(true);
    for (int i = 1; i <= 10; ++i) {
        link.write_command(kEnableStart, 6000, static_cast<std::uint16_t>(i));
        link.scan(static_cast<std::int64_t>(i) * 50'000'000);
    }
    CHECK(link.device().kind() ==
          integration::DeviceKind::HardwareInTheLoop);
    CHECK(!link.device().available());
    CHECK(link.output().stop_requested);
    CHECK(device.commands == 0);   // never commanded an absent device
    CHECK(device.advances == 0);   // HIL time is external
    CHECK(!device.inject_fault("bus_overvoltage", true));
}

TEST(link_multiaxis_gearing_offsets_and_external_load) {
    api::MultiAxisRuntime group("dc", "pmdc", 2, {1.0, 2.0}, 1.0e9,
                                {0.0, 0.5});
    group.enable_and_start(100.0);
    group.move_master_to(0.1, 5);
    const std::vector<std::map<std::string, std::string>> state =
        group.snapshot();
    CHECK(state.size() == 3);
    CHECK(state.at(0).at("faulted") == "false");
    CHECK(std::abs(std::stod(state.at(1).at("offset_rad")) - 0.0) < 1e-9);
    CHECK(std::abs(std::stod(state.at(2).at("offset_rad")) - 0.5) < 1e-9);
    CHECK(std::abs(std::stod(state.at(1).at("ratio")) - 1.0) < 1e-9);
    CHECK(std::abs(std::stod(state.at(2).at("ratio")) - 2.0) < 1e-9);
    CHECK(std::stod(state.at(2).at("position_reference_rad")) >= 0.0);
    CHECK(std::stod(state.at(2).at("position_reference_rad")) <= 0.7);
    group.set_axis_load_torque(0, 0.05);
    group.set_axis_load_torque(1, -0.05);
    group.advance_ms(20);
    CHECK(group.snapshot().at(0).at("faulted") == "false");
    bool rejected = false;
    try {
        group.set_axis_load_torque(2, 0.1);
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    CHECK(rejected);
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

TEST(multiaxis_speed_mode_does_not_trip_on_position_reference) {
    api::MultiAxisRuntime group("dc", "pmdc", 2, {1.0, 1.0}, 0.25, {});
    group.enable_and_start(100.0);
    group.advance_ms(500);
    const auto state = group.snapshot();
    CHECK(state.at(0).at("faulted") == "false");
    CHECK(state.at(1).at("faulted") == "false");
    CHECK(std::abs(std::stod(state.at(1).at("position_rad"))) > 0.20);
}

TEST(multiaxis_rejects_geared_speed_above_axis_limit) {
    api::MultiAxisRuntime group("dc", "pmdc", 2, {1.0, 2.0}, 0.25, {});
    bool rejected = false;
    try {
        group.enable_and_start(400.0);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    CHECK(rejected);
}

TEST(dc_bench_load_ramp_latches_reversal_and_rejects_reset) {
    auto bench = api::FamilyRuntime::make_bench("dc", "pmdc");
    bench->enable();
    bench->advance_ms(10);
    bench->start_speed(100.0);
    bench->advance_ms(5);
    int condition_start = -1;
    int fault_ms = -1;
    for (int ms = 0; ms < 400; ++ms) {
        bench->set_load_torque(0.3);
        bench->advance_ms(1);
        const auto snap = bench->snapshot();
        const bool reversed = snap.reference_rpm > 50.0 &&
                              std::abs(snap.speed_rpm) > 1.0 &&
                              snap.reference_rpm * snap.speed_rpm < 0.0;
        if (reversed && condition_start < 0) condition_start = ms;
        if (snap.protection_latched &&
            bench->protection().latched_id ==
                protection::ProtectionId::Reversal) {
            fault_ms = ms;
            break;
        }
    }
    CHECK(condition_start >= 0);
    CHECK(fault_ms >= condition_start + 100);
    CHECK(fault_ms <= condition_start + 102);
    const auto faulted = bench->snapshot();
    CHECK(faulted.state == state::State::Fault);
    CHECK(faulted.protection_latched);
    CHECK(bench->protection().latched_id ==
          protection::ProtectionId::Reversal);
    CHECK(bench->drive_output().duty == 0.0);
    // No automatic recovery: commands without an explicit reset must not
    // clear the protection, re-enable power or resume motion.
    bench->enable();
    bench->start_speed(100.0);
    bench->advance_ms(100);
    const auto after = bench->snapshot();
    CHECK(after.state == state::State::Fault);
    CHECK(after.protection_latched);
    CHECK(!after.enabled);
    CHECK(std::abs(after.speed_rpm) < std::abs(faulted.speed_rpm) || after.speed_rpm < -1.0);
    CHECK(bench->drive_output().duty == 0.0);
}
