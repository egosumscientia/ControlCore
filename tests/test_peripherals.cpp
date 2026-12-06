#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/emulation/sensors/encoder.hpp"
#include "controlcore/peripherals/adc/adc.hpp"
#include "controlcore/peripherals/buses/i2c.hpp"
#include "controlcore/peripherals/buses/spi.hpp"
#include "controlcore/peripherals/buses/uart.hpp"
#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/registers.hpp"
#include "controlcore/peripherals/encoders/quadrature_decoder.hpp"
#include "controlcore/peripherals/gpio/gpio.hpp"
#include "controlcore/peripherals/pwm/pwm.hpp"
#include "controlcore/peripherals/timers/watchdog.hpp"
#include "controlcore/power/h_bridges/h_bridge.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::peripherals;
using controlcore::emulation::AnalogSensorModel;
using controlcore::emulation::AnalogSensorParameters;
using controlcore::emulation::EncoderParameters;
using controlcore::emulation::IncrementalEncoderModel;
using controlcore::emulation::ParameterMetadata;
using controlcore::emulation::ParameterSource;
using controlcore::emulation::reference_current_sensor;
using controlcore::emulation::reference_encoder;
namespace sim = controlcore::sim;
namespace power = controlcore::power;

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

class NoopModel final : public sim::PhysicalModel {
public:
    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"noop", {}, {}, {}};
    }
    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.clear();
    }
    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }
    void outputs(double, const sim::State&, const sim::Inputs&,
                 sim::Outputs& outputs) const override {
        outputs.clear();
    }
};

std::shared_ptr<RegisterDevice> make_device(std::size_t registers) {
    return std::make_shared<RegisterDevice>(
        std::vector<RegisterSpec>(registers));
}

}  // namespace

TEST(register_bank_reset_masks_w1c_and_errors) {
    std::vector<RegisterSpec> specs(5);
    specs[0].reset_value = 0x11;
    specs[1].writable_mask = 0x0000FFFFu;
    specs[2].readable = false;
    specs[3].write_one_clear = true;
    specs[4].read_clear = true;
    RegisterBank bank(specs);
    CHECK_NEAR(bank.read(0), 0x11, 0);
    bank.write(0, 0x22);
    CHECK_NEAR(bank.read(0), 0x22, 0);
    bank.write(1, 0x1FFFF);
    CHECK_NEAR(bank.read(1), 0xFFFF, 0);
    CHECK((bank.error_status() & RegisterBank::kMaskedWrite) != 0u);
    bank.write(2, 0x1);
    CHECK_NEAR(bank.read(2), 0, 0);
    CHECK((bank.error_status() & RegisterBank::kReadProtected) != 0u);
    bank.set_value(3, 0xF0);
    bank.write(3, 0x0F);
    CHECK_NEAR(bank.read(3), 0xF0, 0);
    bank.write(3, 0xF0);
    CHECK_NEAR(bank.read(3), 0x00, 0);
    bank.set_value(4, 0xAB);
    CHECK_NEAR(bank.read(4), 0xAB, 0);
    CHECK_NEAR(bank.read(4), 0x00, 0);
    bank.write(9, 0);
    CHECK((bank.error_status() & RegisterBank::kUnmapped) != 0u);
    bank.clear_errors();
    CHECK_NEAR(bank.error_status(), 0, 0);
    bank.reset();
    CHECK_NEAR(bank.read(0), 0x11, 0);
}

TEST(gpio_direction_inputs_and_stuck_fault) {
    GpioConfig config;
    config.pin_count = 4;
    config.faults = FaultSchedule({
        {PeripheralFaultType::GpioStuckHigh, 0.1, 0.1, 2.0},
    });
    GpioPort gpio(config);
    gpio.write_pin(0, true);
    CHECK(gpio.read_pin(0));
    gpio.set_input(1, true);
    CHECK(gpio.read_pin(1));
    gpio.set_input(2, false);
    CHECK(!gpio.read_pin(2));
    gpio.tick(150'000'000);
    CHECK(gpio.read_pin(2));
    CHECK((gpio.read(GpioPort::kStatus) & GpioPort::kStuckHigh) != 0u);
    gpio.tick(300'000'000);
    CHECK(!gpio.read_pin(2));
    (void)gpio.read(99);
    CHECK((gpio.errors() & RegisterBank::kUnmapped) != 0u);
    gpio.write(GpioPort::kError, 0);
    CHECK((gpio.errors() & RegisterBank::kWriteProtected) != 0u);
}

TEST(adc_timing_results_overrun_and_b9_sensor) {
    AdcConfig config;
    config.channels = 2;
    config.bits = 12;
    config.reference_voltage = 5.0;
    config.conversion_time_ns = 1'000;
    AdcPeripheral adc(config);
    AnalogSensorParameters sp = reference_current_sensor();
    sp.bandwidth_hz = 0.0;
    sp.noise_amplitude = 0.0;
    AnalogSensorModel sensor(sp);
    adc.set_input(0, sensor.evaluate(0.0, 2.5, 0.0).measured_value);
    adc.set_input(1, 5.0);
    adc.start(0);
    adc.tick(999);
    CHECK(adc.busy());
    CHECK_NEAR(adc.result(0), 0, 0);
    adc.tick(1'000);
    CHECK_NEAR(adc.result(0), 2048, 0);
    CHECK(adc.busy());
    adc.tick(2'000);
    CHECK_NEAR(adc.result(1), 4095, 0);
    CHECK(!adc.busy());
    CHECK((adc.status() & AdcPeripheral::kDone) != 0u);
    adc.start(2'000);
    adc.start(2'000);
    CHECK((adc.status() & AdcPeripheral::kOverrun) != 0u);
    adc.tick(4'000);
    adc.set_input(0, 6.0);
    adc.start(5'000);
    adc.tick(5'000 + 1'000);
    CHECK_NEAR(adc.result(0), 4095, 0);
    CHECK((adc.status() & AdcPeripheral::kOverrange) != 0u);
}

TEST(pwm_timing_fault_and_b8_bridge) {
    PwmConfig config;
    config.channels = 1;
    config.frequency_hz = 1'000;
    PwmPeripheral pwm(config);
    pwm.write(PwmPeripheral::kControl, 1);
    pwm.set_duty(0, 2500);
    pwm.tick(0);
    CHECK(pwm.output(0));
    pwm.tick(249'999);
    CHECK(pwm.output(0));
    pwm.tick(250'000);
    CHECK(!pwm.output(0));
    pwm.tick(1'000'000);
    CHECK(pwm.output(0));
    pwm.set_duty(0, 10'001);
    CHECK((pwm.status() & PwmPeripheral::kSaturated) != 0u);

    power::BridgeParameters bridge_parameters;
    bridge_parameters.mode = power::BridgeMode::Averaged;
    bridge_parameters.modulation = power::BridgeModulation::Unipolar;
    bridge_parameters.switch_device = power::reference_ideal_switch();
    bridge_parameters.diode_device = power::reference_ideal_switch();
    power::HBridgeModel bridge(bridge_parameters);
    const power::BridgeResult result =
        bridge.evaluate(0.0, 24.0, 1.0, 2500.0 / 10'000.0, true);
    CHECK_NEAR(result.output_voltage, -12.0, 1e-12);

    config.faults = FaultSchedule({
        {PeripheralFaultType::PwmFault, 0.0, 0.01, 0.0},
    });
    PwmPeripheral faulted(config);
    faulted.write(PwmPeripheral::kControl, 1);
    faulted.set_duty(0, 5000);
    faulted.tick(0);
    CHECK(!faulted.output(0));
    CHECK((faulted.status() & PwmPeripheral::kFault) != 0u);
}

TEST(quadrature_decoder_counts_and_b9_encoder) {
    QuadratureConfig config;
    config.minimum_pulse_ns = 1'000;
    QuadratureDecoder decoder(config);
    decoder.update(false, false, false, 0);
    decoder.update(true, false, false, 2'000);
    decoder.update(true, true, false, 4'000);
    decoder.update(false, true, true, 6'000);
    CHECK_NEAR(decoder.count(), 3, 0);
    CHECK((decoder.status() & QuadratureDecoder::kIndex) != 0u);

    QuadratureDecoder glitchy(config);
    glitchy.update(false, false, false, 0);
    glitchy.update(true, false, false, 500);
    CHECK_NEAR(glitchy.count(), 0, 0);
    CHECK((glitchy.status() & QuadratureDecoder::kGlitch) != 0u);

    EncoderParameters ep = reference_encoder();
    IncrementalEncoderModel encoder(ep);
    QuadratureDecoder integrated(config);
    sim::Outputs outputs(10, 0.0);
    sim::Inputs inputs = {0.0};
    for (int count = 0; count < 4; ++count) {
        sim::State state = {static_cast<double>(count)};
        encoder.outputs(0.0, state, inputs, outputs);
        integrated.update(outputs[2] > 0.5, outputs[3] > 0.5,
                          outputs[4] > 0.5,
                          static_cast<TimeNs>(count) * 2'000);
    }
    CHECK_NEAR(integrated.count(), 3, 0);
}

TEST(watchdog_timeout_and_kick) {
    WatchdogConfig config;
    config.timeout_ns = 1'000;
    WatchdogTimer watchdog(config);
    watchdog.tick(0);
    watchdog.write(WatchdogTimer::kControl, 1);
    watchdog.tick(500);
    CHECK(!watchdog.timed_out());
    watchdog.tick(1'001);
    CHECK(watchdog.timed_out());
    watchdog.write(WatchdogTimer::kControl, 2);
    watchdog.tick(1'500);
    CHECK(!watchdog.timed_out());
    watchdog.tick(2'002);
    CHECK(watchdog.timed_out());
    watchdog.write(WatchdogTimer::kControl, 4);
    watchdog.tick(3'000);
    CHECK(!watchdog.timed_out());
    CHECK(!watchdog.enabled());
}

TEST(uart_timing_fifo_and_line_faults) {
    UartConfig config;
    config.baud_rate = 115'200;
    config.tx_fifo = 2;
    config.rx_fifo = 2;
    UartLink link(config, config);
    UartEndpoint& a = link.a();
    UartEndpoint& b = link.b();
    link.tick(0);
    a.write(UartEndpoint::kData, 0x55);
    link.tick(86'805);
    CHECK_NEAR(static_cast<double>(b.rx_available()), 0, 0);
    link.tick(86'806);
    CHECK_NEAR(static_cast<double>(b.rx_available()), 1, 0);
    CHECK_NEAR(static_cast<double>(b.read(UartEndpoint::kData)), 0x55, 0);

    a.write(UartEndpoint::kData, 0x11);
    b.write(UartEndpoint::kData, 0x22);
    link.tick(200'000);
    CHECK_NEAR(static_cast<double>(a.read(UartEndpoint::kData)), 0x22, 0);
    CHECK_NEAR(static_cast<double>(b.read(UartEndpoint::kData)), 0x11, 0);

    UartConfig one_slot = config;
    one_slot.tx_fifo = 1;
    UartLink overrun(one_slot, one_slot);
    overrun.tick(0);
    overrun.a().write(UartEndpoint::kData, 1);
    overrun.a().write(UartEndpoint::kData, 2);
    CHECK((overrun.a().status() & UartEndpoint::kTxOverrun) != 0u);

    UartConfig framing = config;
    framing.faults = FaultSchedule({
        {PeripheralFaultType::UartFraming, 0.0, 0.01, 0.0},
    });
    UartLink framing_link(framing, config);
    framing_link.tick(0);
    framing_link.a().write(UartEndpoint::kData, 0x33);
    framing_link.tick(86'806);
    CHECK((framing_link.b().status() & UartEndpoint::kFraming) != 0u);
    CHECK_NEAR(static_cast<double>(framing_link.b().rx_available()), 0, 0);

    UartConfig parity = config;
    parity.faults = FaultSchedule({
        {PeripheralFaultType::UartParity, 0.0, 0.01, 0.0},
    });
    UartLink parity_link(parity, config);
    parity_link.tick(0);
    parity_link.a().write(UartEndpoint::kData, 0x55);
    parity_link.tick(86'806);
    CHECK((parity_link.b().status() & UartEndpoint::kParity) != 0u);
    CHECK_NEAR(static_cast<double>(parity_link.b().read(UartEndpoint::kData)),
               0x54, 0);

    UartConfig disconnected = config;
    disconnected.faults = FaultSchedule({
        {PeripheralFaultType::UartDisconnected, 0.0, 0.01, 0.0},
    });
    UartLink lost(disconnected, config);
    lost.tick(0);
    lost.a().write(UartEndpoint::kData, 0x44);
    lost.tick(86'806);
    CHECK((lost.b().status() & UartEndpoint::kDisconnected) != 0u);

    UartConfig mismatch = config;
    mismatch.baud_rate = 9'600;
    CHECK_THROWS_AS(UartLink(config, mismatch), std::invalid_argument);
}

TEST(rs485_half_duplex_collision) {
    UartConfig config;
    config.half_duplex = true;
    UartLink link(config, config);
    link.tick(0);
    link.a().write(UartEndpoint::kControl, 3);
    link.b().write(UartEndpoint::kControl, 3);
    link.a().write(UartEndpoint::kData, 0x11);
    link.b().write(UartEndpoint::kData, 0x22);
    link.tick(200'000);
    CHECK((link.a().status() & UartEndpoint::kCollision) != 0u);
    CHECK((link.b().status() & UartEndpoint::kCollision) != 0u);
    CHECK_NEAR(static_cast<double>(link.a().rx_available()), 0, 0);
    CHECK_NEAR(static_cast<double>(link.b().rx_available()), 0, 0);
}

TEST(spi_register_transfer_busy_mode_and_cs) {
    auto device = make_device(4);
    SpiConfig config;
    config.clock_hz = 1'000'000;
    config.mode = SpiMode::Mode0;
    config.max_bytes = 4;
    SpiBus bus(config);
    bus.add_slave(0, std::make_shared<RegisterSpiSlave>(
                         SpiMode::Mode0, device));
    std::uint8_t tx[2] = {0x01, 0xAB};
    std::uint8_t rx[2] = {0, 0};
    CHECK(bus.transfer(0, tx, rx, 2, 0));
    CHECK_NEAR(static_cast<double>(device->read(1)), 0xAB, 0);
    CHECK(bus.busy(1));
    CHECK(!bus.busy(16'000));
    tx[0] = 0x81;
    tx[1] = 0;
    CHECK(bus.transfer(0, tx, rx, 2, 16'000));
    CHECK_NEAR(static_cast<double>(rx[1]), 0xAB, 0);

    CHECK(!bus.transfer(0, tx, rx, 2, 16'001));
    CHECK((bus.status() & SpiBus::kBusy) != 0u);
    bus.clear_status();
    CHECK(!bus.transfer(9, tx, rx, 2, 200'000));
    CHECK((bus.status() & SpiBus::kChipSelect) != 0u);
    bus.clear_status();
    std::uint8_t five[5] = {0, 0, 0, 0, 0};
    CHECK(!bus.transfer(0, five, rx, 5, 300'000));
    CHECK((bus.status() & SpiBus::kOverrun) != 0u);

    SpiBus wrong_mode(config);
    wrong_mode.add_slave(1, std::make_shared<RegisterSpiSlave>(
                                 SpiMode::Mode2, device));
    CHECK(!wrong_mode.transfer(1, tx, rx, 2, 0));
    CHECK((wrong_mode.status() & SpiBus::kModeMismatch) != 0u);
}

TEST(i2c_register_transfer_nack_busy_and_timeout) {
    auto device = make_device(4);
    I2cConfig config;
    config.clock_hz = 100'000;
    I2cBus bus(config);
    bus.add_slave(std::make_shared<RegisterI2cSlave>(0x20, device));
    std::uint8_t write_data[2] = {0x01, 0xAB};
    CHECK(bus.write(0x20, write_data, 2, 0));
    CHECK_NEAR(static_cast<double>(device->read(1)), 0xAB, 0);
    CHECK(bus.busy(1));
    CHECK(!bus.busy(270'000));
    std::uint8_t pointer[1] = {0x01};
    CHECK(bus.write(0x20, pointer, 1, 270'000));
    std::uint8_t read_data[1] = {0};
    CHECK(bus.read(0x20, read_data, 1, 540'000));
    CHECK_NEAR(static_cast<double>(read_data[0]), 0xAB, 0);
    CHECK(!bus.write(0x21, write_data, 2, 900'000));
    CHECK((bus.status() & I2cBus::kAddressNotFound) != 0u);

    I2cConfig nack = config;
    nack.faults = FaultSchedule({
        {PeripheralFaultType::I2cNack, 0.0, 0.01, 0.0},
    });
    I2cBus nack_bus(nack);
    nack_bus.add_slave(std::make_shared<RegisterI2cSlave>(0x20, device));
    CHECK(!nack_bus.write(0x20, write_data, 2, 0));
    CHECK((nack_bus.status() & I2cBus::kNack) != 0u);

    I2cConfig timeout = config;
    timeout.faults = FaultSchedule({
        {PeripheralFaultType::I2cTimeout, 0.0, 0.01, 0.0},
    });
    I2cBus timeout_bus(timeout);
    timeout_bus.add_slave(std::make_shared<RegisterI2cSlave>(0x20, device));
    CHECK(!timeout_bus.write(0x20, write_data, 2, 0));
    CHECK((timeout_bus.status() & I2cBus::kTimeout) != 0u);
}

TEST(peripheral_scheduler_integrates_with_b6) {
    auto model = std::make_shared<NoopModel>();
    sim::SimulationEngine engine({0, 100'000, 71}, model);
    PeripheralScheduler scheduler;
    UartConfig config;
    UartLink link(config, config);
    scheduler.add([&link](TimeNs now) { link.tick(now); });
    scheduler.attach(engine, 100'000);
    link.a().write(UartEndpoint::kData, 0x42);
    engine.start();
    engine.advance(200'000);
    CHECK_NEAR(static_cast<double>(link.b().rx_available()), 1, 0);
    CHECK_NEAR(static_cast<double>(link.b().read(UartEndpoint::kData)),
               0x42, 0);

    UartLink link_a(config, config);
    UartLink link_b(config, config);
    for (UartLink* instance : {&link_a, &link_b}) {
        instance->a().write(UartEndpoint::kData, 0x7E);
        instance->tick(100'000);
    }
    CHECK_NEAR(static_cast<double>(link_a.b().read(UartEndpoint::kData)),
               static_cast<double>(link_b.b().read(UartEndpoint::kData)),
               0);
}

TEST(deterministic_repeated_peripheral_runs) {
    UartConfig uart_config;
    UartLink uart_a(uart_config, uart_config);
    UartLink uart_b(uart_config, uart_config);
    for (UartLink* link : {&uart_a, &uart_b}) {
        link->tick(0);
        link->a().write(UartEndpoint::kData, 0x5A);
        link->tick(86'806);
    }
    CHECK_NEAR(static_cast<double>(uart_a.b().read(UartEndpoint::kData)),
               static_cast<double>(uart_b.b().read(UartEndpoint::kData)),
               0);

    auto device_a = make_device(4);
    auto device_b = make_device(4);
    SpiConfig spi_config;
    SpiBus spi_a(spi_config);
    SpiBus spi_b(spi_config);
    spi_a.add_slave(0, std::make_shared<RegisterSpiSlave>(
                           SpiMode::Mode0, device_a));
    spi_b.add_slave(0, std::make_shared<RegisterSpiSlave>(
                           SpiMode::Mode0, device_b));
    std::uint8_t tx[2] = {0x02, 0xC3};
    std::uint8_t rx_a[2] = {0, 0};
    std::uint8_t rx_b[2] = {0, 0};
    CHECK(spi_a.transfer(0, tx, rx_a, 2, 0));
    CHECK(spi_b.transfer(0, tx, rx_b, 2, 0));
    CHECK_NEAR(static_cast<double>(device_a->read(2)),
               static_cast<double>(device_b->read(2)), 0);

    AdcConfig adc_config;
    AdcPeripheral adc_a(adc_config);
    AdcPeripheral adc_b(adc_config);
    for (AdcPeripheral* adc : {&adc_a, &adc_b}) {
        adc->set_input(0, 2.5);
        adc->start(0);
        adc->tick(4'000);
    }
    CHECK_NEAR(static_cast<double>(adc_a.result(0)),
               static_cast<double>(adc_b.result(0)), 0);
    CHECK_NEAR(static_cast<double>(adc_a.status()),
               static_cast<double>(adc_b.status()), 0);
}

TEST(peripheral_validation_rejects_invalid_configuration) {
    GpioConfig gpio;
    gpio.pin_count = 0;
    CHECK_THROWS_AS(GpioPort(gpio), std::invalid_argument);
    AdcConfig adc;
    adc.reference_voltage = 0.0;
    CHECK_THROWS_AS(AdcPeripheral(adc), std::invalid_argument);
    PwmConfig pwm;
    pwm.frequency_hz = 0;
    CHECK_THROWS_AS(PwmPeripheral(pwm), std::invalid_argument);
    QuadratureConfig decoder;
    decoder.minimum_pulse_ns = -1;
    CHECK_THROWS_AS(QuadratureDecoder(decoder), std::invalid_argument);
    WatchdogConfig watchdog;
    watchdog.timeout_ns = 0;
    CHECK_THROWS_AS(WatchdogTimer(watchdog), std::invalid_argument);
    I2cConfig i2c;
    i2c.clock_hz = 0;
    CHECK_THROWS_AS(I2cBus(i2c), std::invalid_argument);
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
