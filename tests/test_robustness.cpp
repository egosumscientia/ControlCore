#include "controlcore/config/storage.hpp"
#include "controlcore/firmware/host_hal.hpp"
#include "controlcore/firmware/runtime.hpp"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <new>
#include <string>
#include <vector>

namespace {
std::atomic<std::size_t> g_allocations{0};
}

void* operator new(std::size_t size) {
    ++g_allocations;
    if (void* pointer = std::malloc(size)) return pointer;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) {
    ++g_allocations;
    if (void* pointer = std::malloc(size)) return pointer;
    throw std::bad_alloc();
}
void operator delete(void* pointer) noexcept { std::free(pointer); }
void operator delete[](void* pointer) noexcept { std::free(pointer); }
void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }
void operator delete[](void* pointer, std::size_t) noexcept {
    std::free(pointer);
}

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

#define CHECK_THROWS(expression)                                            \
    do {                                                                    \
        ++g_checks;                                                         \
        bool threw_ = false;                                                \
        try {                                                               \
            (void)(expression);                                             \
        } catch (const std::exception&) {                                   \
            threw_ = true;                                                  \
        }                                                                   \
        if (!threw_) {                                                      \
            std::cerr << "CHECK_THROWS failed: " #expression " at line "   \
                      << __LINE__ << "\n";                                  \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

using namespace controlcore;

struct Rig {
    firmware::HardwareProfile profile = firmware::esp32s3_reference_profile();
    firmware::StepClock clock{0, 1'000'000};
    firmware::HostAnalogInput analog{8};
    firmware::HostEncoderInput encoder;
    firmware::HostActuation actuation;
    firmware::HostCommunication communication;
    firmware::HostWatchdog watchdog{50};
    config::MemoryNvStorage storage;
    firmware::FirmwareRuntime runtime;

    Rig()
        : runtime({profile, 0},
                  hal::HardwareContext{&clock, &analog, &encoder, &actuation,
                                       &communication},
                  watchdog, storage) {
        analog.channel(0).voltage = 24.0 / 25.1;
        analog.channel(1).voltage = 2.0;
        analog.channel(2).voltage = 2.0;
        actuation.fault().write(true);
        encoder.sample.valid = true;
        encoder.sample.delta = 1;
        config::DualSlotStore seed(storage);
        if (!seed.commit(config::Configuration::defaults(1, 0)).success) {
            throw std::runtime_error("configuration seed failed");
        }
        runtime.add_control_task(
            "control", 1'000'000, 0, 1,
            [](const firmware::ScanFrame& frame, hal::Actuation& out) {
                const bool enabled = frame.inputs_valid;
                out.pwm().set_duty_permille(enabled ? 250 : 0);
                out.pwm().set_enabled(enabled);
                out.enable_line().write(enabled);
            });
        runtime.initialize();
    }

    void scan() {
        clock.advance();
        runtime.scan();
    }
};

TEST(control_scan_path_does_not_allocate) {
    Rig rig;
    for (int i = 0; i < 100; ++i) rig.scan();
    const std::size_t before = g_allocations.load();
    for (int i = 0; i < 100'000; ++i) rig.scan();
    const std::size_t allocations = g_allocations.load() - before;
    std::cout << "metric control_path_allocations=" << allocations << "\n";
    CHECK(allocations == 0);
    CHECK(rig.runtime.stats().scans == 100'100);
    CHECK(rig.runtime.stats().invalid_scans == 0);
    CHECK(rig.runtime.stats().actuation_errors == 0);
}

TEST(long_virtual_run_is_stable_and_deterministic) {
    Rig first;
    Rig second;
    constexpr int kScans = 600'000;  // 10 virtual minutes at 1 ms
    const auto started = std::chrono::steady_clock::now();
    for (int i = 0; i < kScans; ++i) first.scan();
    const auto finished = std::chrono::steady_clock::now();
    for (int i = 0; i < kScans; ++i) second.scan();

    const auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                finished - started)
                                .count();
    const double ns_per_scan =
        static_cast<double>(elapsed_ns) / static_cast<double>(kScans);
    std::cout << "metric virtual_minutes=10\n";
    std::cout << "metric host_ns_per_scan=" << ns_per_scan << "\n";
    std::cout << "metric sizeof_firmware_runtime="
              << sizeof(firmware::FirmwareRuntime) << "\n";
    std::cout << "metric sizeof_scan_frame=" << sizeof(firmware::ScanFrame)
              << "\n";
    std::cout << "metric timing_scope=host-virtual-not-wcet-not-jitter\n";

    CHECK(first.runtime.stats().scans == static_cast<std::uint64_t>(kScans));
    CHECK(first.runtime.stats().invalid_scans == 0);
    CHECK(first.runtime.stats().watchdog_kicks ==
          static_cast<std::uint64_t>(kScans));
    // One additional invocation occurs during kernel initialization at t=0,
    // before the first acquisition, and sees an invalid frame.
    CHECK(first.runtime.stats().control_steps ==
          first.runtime.stats().scans + 1);
    CHECK(first.runtime.frame().inputs_valid);
    CHECK(first.actuation.pwm_output().duty() == 250);
    CHECK(first.runtime.stats().last_scan_ns ==
          static_cast<hal::TimeNs>(kScans) * 1'000'000);

    CHECK(second.runtime.stats().scans == first.runtime.stats().scans);
    CHECK(second.runtime.stats().watchdog_kicks ==
          first.runtime.stats().watchdog_kicks);
    CHECK(second.runtime.stats().control_steps ==
          first.runtime.stats().control_steps);
    CHECK(second.runtime.frame().inputs_valid ==
          first.runtime.frame().inputs_valid);
    CHECK(second.runtime.frame().fault_flags ==
          first.runtime.frame().fault_flags);
    CHECK(second.actuation.pwm_output().duty() ==
          first.actuation.pwm_output().duty());
}

TEST(degraded_peripherals_and_persistence_are_controlled) {
    Rig rig;
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());

    // Encoder loss: invalid acquisition, watchdog is not kicked and the power
    // stage is disabled. Recovery requires an explicit acknowledgement.
    rig.encoder.error = drivers::DriverError::IoError;
    rig.scan();
    CHECK(!rig.runtime.frame().encoder.valid);
    CHECK(!rig.actuation.pwm_output().enabled());
    const std::uint64_t kicks = rig.runtime.stats().watchdog_kicks;
    rig.encoder.error = drivers::DriverError::None;
    rig.scan();
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(rig.runtime.stats().watchdog_kicks == kicks);
    CHECK(rig.runtime.acknowledge_safe_state());
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());

    // Persistence failure: the configuration verdict blocks commands.
    rig.storage.next_failure = config::MemoryNvStorage::FailureMode::RefuseWrite;
    CHECK(!rig.runtime
               .store_configuration(config::Configuration::defaults(2, 1))
               .success);
    rig.scan();
    CHECK(!rig.runtime.frame().inputs_valid);
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(!rig.runtime.acknowledge_safe_state());
    CHECK(rig.runtime
              .store_configuration(config::Configuration::defaults(3, 2))
              .success);
    rig.scan();
    CHECK(rig.runtime.acknowledge_safe_state());
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());
}

TEST(clock_discontinuity_is_rejected_and_forces_safe_state) {
    Rig rig;
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());
    rig.clock.advance();
    rig.clock.advance();  // skip a boundary: 3 ms clock vs a 2 ms boundary
    CHECK_THROWS(rig.runtime.scan());
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(!rig.actuation.enable().level());
    CHECK(rig.runtime.stats().invalid_scans >= 1);
    // The executor refuses to guess; the platform must reinitialize.
    rig.clock.advance();
    CHECK_THROWS(rig.runtime.scan());
}

TEST(watchdog_expiry_is_latched_until_restart) {
    Rig rig;
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());
    rig.watchdog.expired_ = true;
    rig.scan();
    CHECK(rig.runtime.watchdog_expired_latched());
    CHECK(!rig.actuation.pwm_output().enabled());
    rig.watchdog.expired_ = false;
    rig.scan();
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(!rig.runtime.acknowledge_safe_state());
}

TEST(independent_runtimes_do_not_share_state) {
    Rig first;
    Rig second;
    second.analog.channel(1).voltage = 4.0;
    for (int i = 0; i < 5000; ++i) {
        first.scan();
        second.scan();
    }
    CHECK(first.runtime.stats().scans == 5000);
    CHECK(second.runtime.stats().scans == 5000);
    CHECK(first.runtime.stats().scans == second.runtime.stats().scans);
    CHECK(first.analog.conversions(0) == 5000);
    CHECK(second.analog.conversions(0) == 5000);
    CHECK(first.runtime.frame().inputs_valid);
    CHECK(second.runtime.frame().inputs_valid);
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
