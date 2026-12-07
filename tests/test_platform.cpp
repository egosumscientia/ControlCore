#include "controlcore/platform/virtual_controller.hpp"
#include "support/family_fixtures.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

using namespace controlcore;
using controlcore::platform::PlatformConfig;
using controlcore::platform::PlatformKind;
using controlcore::platform::VirtualController;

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

PlatformConfig platform_config(PlatformKind kind, const char* name,
                      std::int64_t scan_ns, std::int64_t watchdog_ns) {
    PlatformConfig result;
    result.kind = kind;
    result.name = name;
    result.scan_period_ns = scan_ns;
    result.watchdog_ns = watchdog_ns;
    result.maximum_speed_rpm = 3000.0;
    return result;
}

communication::ModbusTcpClient modbus_client(VirtualController& controller) {
    return communication::ModbusTcpClient(
        [&controller](const std::vector<std::uint8_t>& request) {
            return controller.handle_modbus(request);
        });
}

void start_over_modbus(VirtualController& controller, double rpm) {
    auto client = modbus_client(controller);
    const std::uint16_t word =
        static_cast<std::uint16_t>(std::lround(std::abs(rpm) * 10.0));
    CHECK(client.write_single(platform::register_map::kSpeedReference, word));
    CHECK(client.write_single(platform::register_map::kCommandWord,
                              platform::kCommandEnable |
                                  platform::kCommandStart));
}

}  // namespace

TEST(esp32_independent_axis_via_modbus_tcp) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    VirtualController controller(
        platform_config(PlatformKind::Esp32S3, "esp32-a", 1'000'000, 2'000'000'000),
        &axis);
    start_over_modbus(controller, 600.0);
    controller.advance_ms(1500);
    const auto snapshot = axis.snapshot();
    CHECK(snapshot.state == state::State::Running);
    CHECK(controller.speed_rpm() > 100.0);
    CHECK(controller.state_code() ==
          static_cast<std::uint16_t>(state::State::Running));
    CHECK(controller.watchdog_ok());
    CHECK(controller.scan_count() == 1500);
}

TEST(esp32_watchdog_stops_on_lost_command_refresh) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    VirtualController controller(
        platform_config(PlatformKind::Esp32S3, "esp32-wd", 1'000'000, 50'000'000),
        &axis);
    start_over_modbus(controller, 500.0);
    controller.advance_ms(300);
    CHECK(!controller.watchdog_ok());
    CHECK(axis.snapshot().state != state::State::Running);
}

TEST(plc_independent_axis_via_modbus_and_profinet) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    VirtualController controller(
        platform_config(PlatformKind::PlcS7_1200G2, "plc-b", 10'000'000, 1'000'000'000),
        &axis);
    start_over_modbus(controller, 600.0);
    controller.advance_ms(1000);
    CHECK(axis.snapshot().state == state::State::Running);
    CHECK(controller.speed_rpm() > 100.0);

    const auto produced = controller.produce_profinet(1'000'000'000);
    CHECK(produced.io_data.size() == 8);
    communication::ProfinetRtFrame command;
    command.frame_id = controller.config().profinet_frame_id;
    command.cycle_counter = 1;
    command.io_data = {0x00, 0x03, 0x0F, 0xA0, 0, 0, 0, 0};
    CHECK(controller.consume_profinet(command, 1'010'000'000));
    controller.advance_ms(50);
    CHECK(controller.registers().holding(platform::register_map::kCommandWord) ==
          0x0003);
}

TEST(plc_axis_via_opcua_session) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    VirtualController controller(
        platform_config(PlatformKind::PlcS7_1200G2, "plc-opc", 1'000'000, 2'000'000'000),
        &axis);
    communication::opcua::Client client(
        [&controller](const std::vector<std::uint8_t>& request) {
            return controller.handle_opcua(request);
        });
    CHECK(client.connect());
    CHECK(client.open_channel());
    CHECK(client.create_session());
    CHECK(client.activate_session());
    CHECK(client.write(
        communication::opcua::NodeId::numeric_id(2, 1),
        communication::opcua::Variant::make_uint32(
            platform::kCommandEnable | platform::kCommandStart)));
    CHECK(client.write(communication::opcua::NodeId::numeric_id(2, 2),
                       communication::opcua::Variant::make_double(700.0)));
    controller.advance_ms(1500);
    communication::opcua::Variant value;
    CHECK(client.read(communication::opcua::NodeId::numeric_id(2, 4), value));
    CHECK(value.type == communication::opcua::Variant::Type::Double);
    CHECK(value.double_value > 100.0);
    CHECK(client.read(communication::opcua::NodeId::numeric_id(2, 3), value));
    CHECK(value.uint32_value ==
          static_cast<std::uint32_t>(state::State::Running));
    CHECK(client.close_session());
}

TEST(hybrid_architecture_plc_supervises_esp32_axis) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    platform::HybridConfig hybrid;
    hybrid.plc = platform_config(PlatformKind::PlcS7_1200G2, "plc-c", 10'000'000,
                        500'000'000);
    hybrid.esp32 =
        platform_config(PlatformKind::Esp32S3, "esp32-c", 1'000'000, 200'000'000);
    hybrid.heartbeat_timeout_ns = 200'000'000;
    platform::HybridArchitecture architecture(hybrid, axis);
    architecture.plc().registers().set_holding(
        platform::register_map::kSpeedReference, 6000);
    architecture.plc().registers().set_holding(
        platform::register_map::kCommandWord,
        platform::kCommandEnable | platform::kCommandStart);
    architecture.advance_ms(1200);
    CHECK(axis.snapshot().state == state::State::Running);
    CHECK(architecture.esp32().speed_rpm() > 100.0);
    architecture.fail_heartbeat(true);
    architecture.advance_ms(400);
    CHECK(axis.snapshot().state != state::State::Running);
    CHECK(!architecture.esp32().watchdog_ok());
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

TEST(virtual_controller_retains_partial_scan_remainder) {
    auto bench = controlcore_test::dc_bench_config();
    integration::FamilyBench axis(bench);
    VirtualController controller(
        platform_config(PlatformKind::PlcS7_1200G2, "plc-rem", 10'000'000, 1'000'000'000),
        &axis);
    start_over_modbus(controller, 600.0);
    controller.advance_ms(15);
    CHECK(controller.scan_count() == 1);
    controller.advance_ms(5);
    CHECK(controller.scan_count() == 2);
}
