#include "controlcore/config/storage.hpp"
#include "controlcore/firmware/control_task.hpp"
#include "controlcore/firmware/hardware_profile.hpp"
#include "controlcore/firmware/host_hal.hpp"
#include "controlcore/firmware/runtime.hpp"
#include "controlcore/firmware/scan_engine.hpp"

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
        actuation.fault().write(true);  // nFAULT deasserted (active-low)
        encoder.sample.valid = true;
        encoder.sample.delta = 1;
        encoder.sample.count = 1;
        config::DualSlotStore seed(storage);
        const auto committed =
            seed.commit(config::Configuration::defaults(1, 0));
        if (!committed.success) {
            throw std::runtime_error("could not seed configuration");
        }
        runtime.add_control_task(
            "test_control", 1'000'000, 0, 1,
            [](const firmware::ScanFrame& frame, hal::Actuation& out) {
                if (frame.inputs_valid) {
                    out.pwm().set_duty_permille(250);
                    out.pwm().set_enabled(true);
                    out.enable_line().write(true);
                } else {
                    out.pwm().set_duty_permille(0);
                    out.pwm().set_enabled(false);
                    out.enable_line().write(false);
                }
            });
        runtime.initialize();
    }

    void scan() {
        clock.advance();
        runtime.scan();
    }
};

TEST(hardware_profiles_validate_and_reject_conflicts) {
    firmware::HardwareProfile profile = firmware::esp32s3_reference_profile();
    profile.validate();

    firmware::HardwareProfile plc = firmware::plc_reference_profile();
    plc.validate();

    firmware::HardwareProfile hybrid = firmware::hybrid_reference_profile();
    hybrid.validate();

    firmware::HardwareProfile duplicate = firmware::esp32s3_reference_profile();
    duplicate.fault_input.gpio = duplicate.gate_enable.gpio;
    CHECK_THROWS(duplicate.validate());

    firmware::HardwareProfile no_direction =
        firmware::esp32s3_reference_profile();
    no_direction.direction.gpio = -1;
    CHECK_THROWS(no_direction.validate());

    firmware::HardwareProfile no_ethernet =
        firmware::hybrid_reference_profile();
    no_ethernet.ethernet.mdc_gpio = -1;
    CHECK_THROWS(no_ethernet.validate());
}

TEST(transport_governor_is_shared_rule) {
    firmware::TransportGovernor governor(50'000'000);
    CHECK(governor.observe({0, 3, 100, 0}));
    CHECK(governor.evaluate(true, 0).watchdog_ok);
    const auto expired = governor.evaluate(true, 60'000'000);
    CHECK(!expired.watchdog_ok);
    CHECK(expired.stop_requested);
    CHECK(governor.fault());
    CHECK(governor.observe({70'000'000, 3, 100, 1}) == false);
    CHECK(governor.fault());  // a heartbeat alone must not clear the latch
    CHECK(governor.observe({80'000'000, 1, 100, 1}));
    CHECK(!governor.fault());
    CHECK(governor.evaluate(true, 80'000'000).watchdog_ok);
}

TEST(scan_engine_watchdog_latches_until_new_command) {
    firmware::ScanEngine engine({50'000'000, 30'000});
    firmware::ScanEngine::Input input;
    input.now_ns = 0;
    input.command_word = communication::process_image::kCommandEnable |
                         communication::process_image::kCommandStart;
    input.speed_reference = 6000;
    input.axis_active = true;
    auto output = engine.tick(input);
    CHECK(output.command_word == input.command_word);
    CHECK(!output.safe_state);
    CHECK(output.watchdog_ok);

    input.now_ns = 60'000'000;
    output = engine.tick(input);
    CHECK(!output.watchdog_ok);
    CHECK(output.stop_requested);
    CHECK((output.fault_flags &
           communication::process_image::kFaultWatchdog) != 0);
    CHECK(output.command_word == 0);

    input.now_ns = 70'000'000;
    input.command_word = communication::process_image::kCommandEnable;
    output = engine.tick(input);
    CHECK(output.watchdog_ok);
    CHECK(output.command_word ==
          communication::process_image::kCommandEnable);

    input.now_ns = 80'000'000;
    input.command_word = communication::process_image::kCommandEnable |
                         communication::process_image::kCommandStart;
    output = engine.tick(input);
    CHECK(!output.stop_requested);
    CHECK(output.command_word == input.command_word);
}

TEST(scan_engine_invalid_inputs_do_not_auto_resume) {
    firmware::ScanEngine engine({50'000'000, 30'000});
    firmware::ScanEngine::Input input;
    input.command_word = communication::process_image::kCommandEnable |
                         communication::process_image::kCommandStart;
    input.speed_reference = 100;
    input.inputs_valid = false;
    auto output = engine.tick(input);
    CHECK(output.stop_requested);
    CHECK((output.fault_flags &
           communication::process_image::kFaultInput) != 0);
    input.now_ns = 1'000'000;
    input.inputs_valid = true;
    output = engine.tick(input);
    CHECK(output.stop_requested);  // still latched, no new command
    input.now_ns = 2'000'000;
    input.command_word = communication::process_image::kCommandStop;
    output = engine.tick(input);
    CHECK(!output.stop_requested);
    CHECK(output.command_word == communication::process_image::kCommandStop);
    input.now_ns = 3'000'000;
    input.command_word = communication::process_image::kCommandEnable |
                         communication::process_image::kCommandStart;
    output = engine.tick(input);
    CHECK(!output.stop_requested);
}

TEST(firmware_runtime_boots_and_cycles) {
    Rig rig;
    CHECK(rig.runtime.configuration_valid());
    CHECK(rig.runtime.persistence_ok());
    CHECK(rig.analog.conversions(0) == 0);

    for (int i = 0; i < 5; ++i) rig.scan();
    CHECK(rig.runtime.stats().scans == 5);
    CHECK(rig.runtime.stats().watchdog_kicks == 5);
    CHECK(rig.runtime.stats().control_steps >= 5);
    CHECK(rig.runtime.frame().inputs_valid);
    CHECK(rig.analog.conversions(0) == 5);
    CHECK(rig.actuation.pwm_output().duty() == 250);
    CHECK(rig.actuation.pwm_output().enabled());
    CHECK(rig.actuation.enable().active());
}

TEST(firmware_runtime_enters_safe_state_and_requires_acknowledge) {
    Rig rig;
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());

    rig.analog.channel(0).fail_read = true;
    rig.scan();
    CHECK(!rig.runtime.frame().inputs_valid);
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(!rig.actuation.enable().active());
    CHECK(rig.actuation.pwm_output().duty() == 0);
    const std::uint64_t kicks = rig.runtime.stats().watchdog_kicks;
    CHECK(!rig.runtime.acknowledge_safe_state());

    rig.analog.channel(0).fail_read = false;
    rig.scan();
    CHECK(rig.runtime.frame().inputs_valid);
    CHECK(!rig.actuation.pwm_output().enabled());  // latched
    CHECK(rig.runtime.stats().watchdog_kicks == kicks);
    CHECK(rig.runtime.acknowledge_safe_state());

    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());
    CHECK(rig.runtime.stats().watchdog_kicks == kicks + 1);
}

TEST(firmware_runtime_blocks_on_persistence_failure) {
    Rig rig;
    rig.scan();
    rig.storage.next_failure = config::MemoryNvStorage::FailureMode::RefuseWrite;
    const auto result =
        rig.runtime.store_configuration(config::Configuration::defaults(2, 1));
    CHECK(!result.success);
    CHECK(!rig.runtime.persistence_ok());
    rig.scan();
    CHECK(!rig.runtime.frame().inputs_valid);
    CHECK((rig.runtime.frame().fault_flags &
           communication::process_image::kFaultPersistence) != 0);
    CHECK(!rig.actuation.pwm_output().enabled());
    CHECK(!rig.runtime.acknowledge_safe_state());

    const auto recovered =
        rig.runtime.store_configuration(config::Configuration::defaults(3, 2));
    CHECK(recovered.success);
    rig.scan();
    CHECK(rig.runtime.frame().inputs_valid);
    CHECK(rig.runtime.acknowledge_safe_state());
    rig.scan();
    CHECK(rig.actuation.pwm_output().enabled());
}

TEST(hybrid_runtime_blocks_on_lost_supervision_link) {
    firmware::HardwareProfile profile = firmware::hybrid_reference_profile();
    firmware::StepClock clock{0, profile.scan_period_ns};
    firmware::HostAnalogInput analog{8};
    analog.channel(0).voltage = 24.0 / 25.1;
    analog.channel(1).voltage = 2.0;
    analog.channel(2).voltage = 2.0;
    firmware::HostEncoderInput encoder;
    encoder.sample.valid = true;
    firmware::HostActuation actuation;
    actuation.fault().write(true);  // nFAULT deasserted (active-low)
    firmware::HostCommunication communication;
    firmware::HostWatchdog watchdog{200};
    firmware::HostNetwork network;
    config::MemoryNvStorage storage;
    config::DualSlotStore seed(storage);
    CHECK(seed.commit(config::Configuration::defaults(1, 0)).success);

    firmware::FirmwareRuntime runtime(
        {profile, 0},
        hal::HardwareContext{&clock, &analog, &encoder, &actuation,
                             &communication},
        watchdog, storage, nullptr, &network);
    runtime.add_control_task(
        "control", profile.scan_period_ns, 0, 1,
        [](const firmware::ScanFrame& frame, hal::Actuation& out) {
            out.pwm().set_duty_permille(frame.inputs_valid ? 100 : 0);
            out.pwm().set_enabled(frame.inputs_valid);
            out.enable_line().write(frame.inputs_valid);
        });
    runtime.initialize();
    clock.advance();
    runtime.scan();
    CHECK(runtime.frame().inputs_valid);

    network.peer_alive_ = false;
    clock.advance();
    runtime.scan();
    CHECK(!runtime.frame().inputs_valid);
    CHECK((runtime.frame().fault_flags &
           communication::process_image::kFaultLink) != 0);
    CHECK(!actuation.pwm_output().enabled());

    network.peer_alive_ = true;
    clock.advance();
    runtime.scan();
    CHECK(runtime.frame().inputs_valid);
    CHECK(!actuation.pwm_output().enabled());  // latched until acknowledged
    CHECK(runtime.acknowledge_safe_state());
    clock.advance();
    runtime.scan();
    CHECK(actuation.pwm_output().enabled());
}

TEST(firmware_control_maps_dc_output_to_bridge) {
    control::ControllerConfig config;
    config.family = control::MotorFamily::Dc;
    config.variant = control::Variant::DcPermanentMagnet;
    config.mode = control::ControlMode::Speed;
    config.maximum_current_a = 10.0;
    config.maximum_speed_rpm = 3000.0;
    config.nominal_bus_voltage_v = 24.0;
    config.torque_constant_nm_per_a = 0.055;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.speed = {0.05, 0.5, 0.01, -1.0, 1.0};

    firmware::FirmwareControl control(
        config, firmware::MeasurementProfile{4096.0, 0.5, 20.0, -20.0}, 0.001);
    firmware::HostActuation actuation;
    firmware::ScanFrame frame;
    frame.bus_voltage.valid = true;
    frame.bus_voltage.voltage = 24.0;
    frame.phase_current.valid = true;
    frame.phase_current.voltage = 1.0;
    frame.motor_temperature.valid = true;
    frame.motor_temperature.voltage = 2.0;
    frame.encoder.valid = true;
    frame.encoder.delta = 0;
    frame.inputs_valid = true;

    CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    CHECK(!actuation.pwm_output().enabled());

    control.set_enabled(true);
    control.set_speed_reference_rpm(600.0);
    for (int i = 0; i < 50; ++i) {
        CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    }
    CHECK(actuation.pwm_output().enabled());
    CHECK(actuation.pwm_output().duty() > 0);
    CHECK(actuation.enable().active());
    CHECK(actuation.direction().active());

    control.set_speed_reference_rpm(-600.0);
    for (int i = 0; i < 200; ++i) {
        (void)control.step(frame, actuation);
    }
    CHECK(!actuation.direction().active());
    CHECK(actuation.pwm_output().duty() > 0);
}

TEST(firmware_control_keeps_power_on_operational_saturation) {
    control::ControllerConfig config;
    config.family = control::MotorFamily::Dc;
    config.variant = control::Variant::DcPermanentMagnet;
    config.mode = control::ControlMode::Speed;
    config.maximum_current_a = 10.0;
    config.maximum_speed_rpm = 3000.0;
    config.nominal_bus_voltage_v = 24.0;
    config.torque_constant_nm_per_a = 0.055;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.speed = {0.05, 0.5, 0.01, -1.0, 1.0};
    config.position_profile.acceleration_rad_s2 = 5000.0;

    firmware::FirmwareControl control(
        config, firmware::MeasurementProfile{4096.0, 0.5, 20.0, -20.0}, 0.001);
    firmware::HostActuation actuation;
    firmware::ScanFrame frame;
    frame.bus_voltage.valid = true;
    frame.bus_voltage.voltage = 24.0;
    frame.phase_current.valid = true;
    frame.phase_current.voltage = 1.0;
    frame.motor_temperature.valid = true;
    frame.motor_temperature.voltage = 2.0;
    frame.encoder.valid = true;
    frame.encoder.delta = 0;
    frame.inputs_valid = true;

    control.set_enabled(true);
    control.set_speed_reference_rpm(3000.0);
    for (int i = 0; i < 100; ++i) {
        CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    }
    CHECK(control.controller().snapshot().saturated);
    CHECK(actuation.pwm_output().enabled());
    CHECK(actuation.enable().active());
    CHECK(actuation.pwm_output().duty() > 0);

    // Negative saturation must keep the bridge enabled and reverse direction.
    control.set_speed_reference_rpm(-3000.0);
    for (int i = 0; i < 100; ++i) {
        CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    }
    CHECK(control.controller().snapshot().saturated);
    CHECK(actuation.pwm_output().enabled());
    CHECK(actuation.enable().active());
    CHECK(!actuation.direction().active());
    CHECK(actuation.pwm_output().duty() > 0);

    // An invalid scan is a fault condition and must remove power even while
    // the regulator remains saturated.
    frame.inputs_valid = false;
    CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    CHECK(!actuation.pwm_output().enabled());
    CHECK(!actuation.enable().active());
    CHECK(actuation.pwm_output().duty() == 0);

    // Recovery: a valid scan and a zero reference keep the bridge enabled and
    // return the duty to a limited value.
    frame.inputs_valid = true;
    control.set_speed_reference_rpm(0.0);
    for (int i = 0; i < 100; ++i) {
        CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    }
    CHECK(actuation.pwm_output().enabled());
    CHECK(actuation.enable().active());
    CHECK(actuation.pwm_output().duty() <= 1000);

    control.set_enabled(false);
    CHECK(control.step(frame, actuation) == drivers::DriverError::None);
    CHECK(!actuation.pwm_output().enabled());
    CHECK(!actuation.enable().active());
    CHECK(actuation.pwm_output().duty() == 0);
}

TEST(host_hal_reports_failures_without_fabricated_values) {
    firmware::HostAnalogInput analog(2);
    analog.channel(1).voltage = 7.5;
    hal::AnalogSample clipped;
    CHECK(analog.read(1, clipped) == drivers::DriverError::None);
    CHECK(clipped.raw == 65535u);
    analog.channel(0).out_of_range = true;
    hal::AnalogSample sample;
    CHECK(analog.start_conversion(0) == drivers::DriverError::None);
    CHECK(analog.read(0, sample) == drivers::DriverError::OutOfRange);
    CHECK(!sample.valid);
    CHECK(sample.out_of_range);

    firmware::HostPhaseVoltage phase_voltage;
    phase_voltage.sample.valid = true;
    phase_voltage.sample.voltage[0] = 1.0;
    phase_voltage.sample.voltage[1] = 7.5;
    phase_voltage.sample.voltage[2] = 3.0;
    hal::PhaseVoltageSample phases;
    CHECK(phase_voltage.read(phases) == drivers::DriverError::None);
    CHECK(phases.valid);
    CHECK(std::abs(phases.voltage[1] - 7.5) < 1.0e-12);
    phase_voltage.error = drivers::DriverError::IoError;
    CHECK(phase_voltage.read(phases) == drivers::DriverError::IoError);
    CHECK(!phases.valid);

    firmware::HostPwmOutput pwm;
    pwm.error = drivers::DriverError::IoError;
    CHECK(pwm.set_duty_permille(100) == drivers::DriverError::IoError);
    CHECK(pwm.status() == drivers::DriverError::IoError);

    firmware::HostByteChannel bytes;
    std::uint8_t value = 0;
    CHECK(bytes.read_byte(value) == drivers::DriverError::NotReady);
    CHECK(bytes.write_byte(0x42) == drivers::DriverError::None);
    CHECK(bytes.tx().size() == 1);
    bytes.push_rx(0x7E);
    CHECK(bytes.read_byte(value) == drivers::DriverError::None);
    CHECK(value == 0x7E);

    firmware::HostRegisterBus registers;
    std::uint8_t readback = 0;
    CHECK(registers.write(3, 10, 0x55) == drivers::DriverError::None);
    CHECK(registers.read(3, 10, readback) == drivers::DriverError::None);
    CHECK(readback == 0x55);

    firmware::HostNetwork network;
    CHECK(network.link_up());
    network.peer_alive_ = false;
    std::uint8_t buffer[4] = {};
    std::size_t received = 0;
    CHECK(network.receive(buffer, 4, received) ==
          drivers::DriverError::NotReady);
    CHECK(received == 0);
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

TEST(firmware_encoder_speed_uses_elapsed_time_after_invalid_sample) {
    control::ControllerConfig config;
    config.family = control::MotorFamily::Dc;
    config.variant = control::Variant::DcPermanentMagnet;
    config.mode = control::ControlMode::Speed;
    config.maximum_current_a = 10.0;
    config.maximum_speed_rpm = 3000.0;
    config.nominal_bus_voltage_v = 24.0;
    config.torque_constant_nm_per_a = 0.055;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    firmware::FirmwareControl control(
        config, firmware::MeasurementProfile{4096.0, 1.0, 1.0, 0.0}, 0.001);
    firmware::ScanFrame frame;
    frame.bus_voltage.valid = true;
    frame.bus_voltage.voltage = 24.0;
    frame.phase_current.valid = true;
    frame.phase_current.voltage = 0.0;
    frame.motor_temperature.valid = true;
    frame.motor_temperature.voltage = 25.0;
    frame.encoder.valid = true;
    frame.now_ns = 1'000'000;
    frame.encoder.delta = 4;
    (void)control.update_feedback(frame);
    frame.now_ns = 2'000'000;
    frame.encoder.valid = false;
    (void)control.update_feedback(frame);
    frame.now_ns = 3'000'000;
    frame.encoder.valid = true;
    frame.encoder.delta = 8;
    const control::FamilyFeedback result = control.update_feedback(frame);
    CHECK(result.speed_valid);
    CHECK(std::abs(result.speed_rpm - 8.0 / 4096.0 / 0.002 * 60.0) < 1e-9);
}

TEST(firmware_feedback_is_idempotent_and_preserves_current_sign) {
    control::ControllerConfig config;
    config.family = control::MotorFamily::Dc;
    config.variant = control::Variant::DcPermanentMagnet;
    config.mode = control::ControlMode::Speed;
    config.maximum_current_a = 10.0;
    config.maximum_speed_rpm = 3000.0;
    config.torque_constant_nm_per_a = 0.055;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.speed = {0.05, 0.5, 0.01, -1.0, 1.0};

    firmware::MeasurementProfile profile{4096.0, 1.0, 20.0, -20.0};
    profile.current_bipolar = true;
    firmware::FirmwareControl control(config, profile, 0.001);
    firmware::ScanFrame frame;
    frame.now_ns = 1'000'000;
    frame.bus_voltage.valid = true;
    frame.bus_voltage.voltage = 24.0;
    frame.phase_current.valid = true;
    frame.phase_current.voltage = -2.0;
    frame.motor_temperature.valid = true;
    frame.motor_temperature.voltage = 2.0;
    frame.encoder.valid = true;
    frame.encoder.delta = 4;

    const auto first = control.update_feedback(frame);
    const auto repeated = control.update_feedback(frame);
    CHECK(first.mechanical_angle_rad == repeated.mechanical_angle_rad);
    CHECK(first.speed_rpm == repeated.speed_rpm);
    CHECK(first.phase_count == 1);
    CHECK(std::abs(first.phase_current_a[0] + 2.0) < 1e-12);
    CHECK(control.feedback().phase_count == 1);

    frame.now_ns = 2'000'000;
    frame.encoder.delta = 4;
    const auto second = control.update_feedback(frame);
    CHECK(second.mechanical_angle_rad > first.mechanical_angle_rad);

    firmware::MeasurementProfile unipolar = profile;
    unipolar.current_bipolar = false;
    unipolar.current_minimum_a = 0.0;
    unipolar.current_maximum_a = 10.0;
    firmware::FirmwareControl unipolar_control(config, unipolar, 0.001);
    frame.now_ns = 3'000'000;
    const auto rejected = unipolar_control.update_feedback(frame);
    CHECK(rejected.phase_count == 0);

    firmware::MeasurementProfile limited = profile;
    limited.current_minimum_a = -1.0;
    limited.current_maximum_a = 1.0;
    firmware::FirmwareControl limited_control(config, limited, 0.001);
    frame.now_ns = 4'000'000;
    const auto out_of_range = limited_control.update_feedback(frame);
    CHECK(out_of_range.phase_count == 0);
}
