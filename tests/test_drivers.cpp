#include "controlcore/drivers/adapters/b10_adapters.hpp"
#include "controlcore/drivers/common/transport.hpp"
#include "controlcore/drivers/devices/analog_sensor_driver.hpp"
#include "controlcore/drivers/devices/encoder_driver.hpp"
#include "controlcore/drivers/devices/power_stage_driver.hpp"
#include "controlcore/drivers/devices/register_device_driver.hpp"
#include "controlcore/drivers/modbus/modbus_rtu.hpp"
#include "controlcore/emulation/sensors/analog_sensor.hpp"
#include "controlcore/peripherals/adc/adc.hpp"
#include "controlcore/peripherals/buses/i2c.hpp"
#include "controlcore/peripherals/buses/spi.hpp"
#include "controlcore/peripherals/buses/uart.hpp"
#include "controlcore/peripherals/common/registers.hpp"
#include "controlcore/peripherals/encoders/quadrature_decoder.hpp"
#include "controlcore/peripherals/gpio/gpio.hpp"
#include "controlcore/peripherals/pwm/pwm.hpp"
#include "controlcore/power/common/semiconductor.hpp"
#include "controlcore/power/h_bridges/h_bridge.hpp"

#include <cmath>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::drivers;
using namespace controlcore::drivers::modbus;
namespace b10 = controlcore::drivers::b10;
namespace peripherals = controlcore::peripherals;
namespace emulation = controlcore::emulation;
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

peripherals::UartConfig make_uart_config() {
    peripherals::UartConfig config;
    config.baud_rate = 115'200;
    config.data_bits = 8;
    config.parity = peripherals::UartParity::Even;
    config.stop_bits = 1;
    config.tx_fifo = 64;
    config.rx_fifo = 64;
    config.half_duplex = true;
    config.turnaround_ns = 0;
    return config;
}

std::vector<std::uint8_t> make_frame(std::uint8_t unit,
                                     std::uint8_t function,
                                     const std::vector<std::uint8_t>& payload) {
    std::vector<std::uint8_t> frame;
    frame.push_back(unit);
    frame.push_back(function);
    frame.insert(frame.end(), payload.begin(), payload.end());
    append_crc(frame);
    return frame;
}

class VectorByteChannel final : public ByteChannel {
public:
    DriverError write_byte(std::uint8_t value) override {
        tx.push_back(value);
        return DriverError::None;
    }
    DriverError read_byte(std::uint8_t& value) override {
        if (rx.empty()) return DriverError::NotReady;
        value = rx.front();
        rx.pop_front();
        return DriverError::None;
    }
    [[nodiscard]] bool tx_idle() const override { return true; }
    [[nodiscard]] DriverError error() const override {
        return DriverError::None;
    }
    void clear_error() override {}

    std::deque<std::uint8_t> rx;
    std::deque<std::uint8_t> tx;
};

struct ModbusRig {
    peripherals::UartConfig a_config = make_uart_config();
    peripherals::UartConfig b_config = make_uart_config();
    peripherals::UartLink link{a_config, b_config};
    b10::UartByteChannel master_channel{link.a()};
    b10::UartByteChannel slave_channel{link.b()};
    MemoryRegisterTable table{controlcore_map::kInputCount,
                              controlcore_map::kHoldingCount};
    ModbusRtuSlave slave{1, table};
    ModbusRtuMaster master{};
    DriverTimeNs now = 0;

    ModbusRig() {
        link.a().set_driver_enable(true);
        link.b().set_driver_enable(true);
    }

    void step() {
        link.tick(now);
        slave.poll(slave_channel, now);
        master.poll(master_channel, now);
        now += 100'000;
    }

    void run(std::size_t max_steps = 20'000) {
        for (std::size_t i = 0; i < max_steps; ++i) {
            const TransactionState state = master.state();
            if (state == TransactionState::Complete ||
                state == TransactionState::Failed) {
                return;
            }
            step();
        }
    }
};

}  // namespace

TEST(modbus_crc_and_controlcore_register_map) {
    const std::uint8_t check[] = {'1', '2', '3', '4', '5',
                                  '6', '7', '8', '9'};
    CHECK_NEAR(crc16(check, sizeof(check)), 0x4B37, 0);
    const std::uint8_t frame[] = {1, 3, 0, 0, 0, 10};
    CHECK_NEAR(crc16(frame, sizeof(frame)), 0xCDC5, 0);
    CHECK_NEAR(controlcore_map::encode_signed(-3000),
               static_cast<std::uint16_t>(-3000), 0);
    CHECK_NEAR(controlcore_map::decode_signed(
                   controlcore_map::encode_signed(-3000)),
               -3000, 0);
    CHECK_NEAR(controlcore_map::kInputCount, 9, 0);
    CHECK_NEAR(controlcore_map::kHoldingCount, 5, 0);
}

TEST(modbus_master_reads_input_and_holding_registers) {
    ModbusRig rig;
    rig.table.set_input(
        static_cast<std::uint16_t>(controlcore_map::Input::SpeedRpm),
        controlcore_map::encode_signed(1500));
    rig.table.set_input(
        static_cast<std::uint16_t>(controlcore_map::Input::Current), 210);
    rig.table.set_holding(
        static_cast<std::uint16_t>(controlcore_map::Holding::ReferenceRpm),
        1234);

    CHECK(rig.master.begin_read_input_registers(1, 0, 9) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    CHECK(rig.master.error() == ModbusError::None);
    CHECK_NEAR(rig.master.attempts(), 1, 0);
    CHECK_NEAR(rig.master.registers().size(), 9, 0);
    CHECK_NEAR(rig.master.registers()[2], 1500, 0);
    CHECK_NEAR(rig.master.registers()[4], 210, 0);

    CHECK(rig.master.begin_read_holding_registers(1, 0, 5) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    CHECK_NEAR(rig.master.registers()[1], 1234, 0);
    CHECK(rig.slave.frames_processed() >= 2u);
    CHECK(rig.slave.crc_errors() == 0u);
}

TEST(modbus_master_writes_single_and_multiple_registers) {
    ModbusRig rig;
    CHECK(rig.master.begin_write_single_register(1, 1, 1200) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    std::uint16_t value = 0;
    CHECK(rig.table.read_holding(1, value));
    CHECK_NEAR(value, 1200, 0);

    const std::uint16_t values[] = {1100, 1000, 3};
    CHECK(rig.master.begin_write_multiple_registers(1, 1, values, 3) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    CHECK(rig.table.read_holding(1, value));
    CHECK_NEAR(value, 1100, 0);
    CHECK(rig.table.read_holding(3, value));
    CHECK_NEAR(value, 3, 0);

    CHECK(rig.master.begin_read_holding_registers(1, 0, 5) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    CHECK_NEAR(rig.master.registers()[2], 1000, 0);
}

TEST(modbus_slave_exceptions_broadcast_and_address_filter) {
    MemoryRegisterTable table(9, 5);
    ModbusRtuSlave slave(1, table);
    VectorByteChannel channel;

    const auto feed = [&channel](const std::vector<std::uint8_t>& frame) {
        channel.rx.insert(channel.rx.end(), frame.begin(), frame.end());
    };

    feed(make_frame(1, 0x03, {0, 0, 0, 10}));
    slave.poll(channel, 1'000'000);
    CHECK_NEAR(channel.tx.size(), 5, 0);
    CHECK_NEAR(channel.tx[1], 0x83, 0);
    CHECK_NEAR(channel.tx[2],
               static_cast<std::uint8_t>(ExceptionCode::IllegalDataAddress),
               0);
    channel.tx.clear();

    feed(make_frame(1, 0x03, {0xFF, 0xFF, 0, 2}));
    slave.poll(channel, 1'500'000);
    CHECK_NEAR(channel.tx.size(), 5, 0);
    CHECK_NEAR(channel.tx[2],
               static_cast<std::uint8_t>(ExceptionCode::IllegalDataAddress),
               0);
    channel.tx.clear();

    feed(make_frame(1, 0x07, {}));
    slave.poll(channel, 2'000'000);
    slave.poll(channel, 4'000'000);
    CHECK_NEAR(channel.tx.size(), 5, 0);
    CHECK_NEAR(channel.tx[2],
               static_cast<std::uint8_t>(ExceptionCode::IllegalFunction), 0);
    channel.tx.clear();

    feed(make_frame(0, 0x06, {0, 0, 0, 77}));
    slave.poll(channel, 5'000'000);
    CHECK(channel.tx.empty());
    std::uint16_t value = 0;
    CHECK(table.read_holding(0, value));
    CHECK_NEAR(value, 77, 0);

    feed(make_frame(2, 0x03, {0, 0, 0, 1}));
    slave.poll(channel, 6'000'000);
    CHECK(channel.tx.empty());
    CHECK(slave.responses_queued() >= 2u);
}

TEST(modbus_timeout_exhausts_three_attempts) {
    ModbusRig rig;
    CHECK(rig.master.begin_read_input_registers(2, 0, 1) ==
          DriverError::None);
    rig.run(10'000);
    CHECK(rig.master.state() == TransactionState::Failed);
    CHECK(rig.master.error() == ModbusError::Timeout);
    CHECK_NEAR(rig.master.attempts(), 3, 0);
    CHECK(rig.now >= 150'000'000);
}

TEST(modbus_crc_error_retries_and_recovers) {
    VectorByteChannel channel;
    ModbusRtuMaster master;
    CHECK(master.begin_read_input_registers(1, 0, 1) == DriverError::None);
    master.poll(channel, 0);
    CHECK_NEAR(channel.tx.size(), 8, 0);

    std::vector<std::uint8_t> response = make_frame(1, 0x04, {2, 0, 42});
    response[4] ^= 0x01u;
    channel.rx.insert(channel.rx.end(), response.begin(), response.end());
    master.poll(channel, 1);
    CHECK_NEAR(master.attempts(), 2, 0);
    CHECK(master.state() == TransactionState::Sending);

    channel.tx.clear();
    master.poll(channel, 2);
    CHECK_NEAR(channel.tx.size(), 8, 0);
    std::vector<std::uint8_t> valid = make_frame(1, 0x04, {2, 0, 42});
    channel.rx.insert(channel.rx.end(), valid.begin(), valid.end());
    master.poll(channel, 3);
    CHECK(master.state() == TransactionState::Complete);
    CHECK(master.error() == ModbusError::None);
    CHECK_NEAR(master.registers()[0], 42, 0);
}

TEST(modbus_exception_response_is_not_retried) {
    ModbusRig rig;
    CHECK(rig.master.begin_read_holding_registers(1, 10, 1) ==
          DriverError::None);
    rig.run();
    CHECK(rig.master.state() == TransactionState::Complete);
    CHECK(rig.master.error() == ModbusError::ExceptionResponse);
    CHECK(rig.master.exception() == ExceptionCode::IllegalDataAddress);
    CHECK_NEAR(rig.master.attempts(), 1, 0);
}

TEST(modbus_sequence_is_deterministic) {
    const auto run_sequence = [](ModbusRig& rig) {
        rig.table.set_input(2, controlcore_map::encode_signed(-1234));
        rig.table.set_input(4, 321);
        CHECK(rig.master.begin_read_input_registers(1, 0, 9) ==
              DriverError::None);
        rig.run();
        const std::vector<std::uint16_t> inputs = rig.master.registers();
        const std::uint16_t values[] = {100, 200, 300};
        CHECK(rig.master.begin_write_multiple_registers(1, 0, values, 3) ==
              DriverError::None);
        rig.run();
        std::uint16_t holding = 0;
        CHECK(rig.table.read_holding(2, holding));
        return std::vector<std::uint16_t>{
            inputs[2], inputs[4], holding,
            static_cast<std::uint16_t>(rig.now / 100'000),
            static_cast<std::uint16_t>(rig.slave.frames_processed())};
    };

    ModbusRig first;
    ModbusRig second;
    const std::vector<std::uint16_t> a = run_sequence(first);
    const std::vector<std::uint16_t> b = run_sequence(second);
    CHECK(a == b);
}

TEST(power_stage_driver_forces_safe_state_on_fault) {
    peripherals::GpioConfig gpio_config;
    gpio_config.pin_count = 4;
    peripherals::GpioPort gpio(gpio_config);
    peripherals::PwmConfig pwm_config;
    pwm_config.channels = 2;
    peripherals::PwmPeripheral pwm(pwm_config);
    b10::PwmPeripheralOutput pwm_output(pwm, 0);
    b10::GpioDigitalLine enable_line(gpio, 0, true);
    b10::GpioDigitalLine fault_line(gpio, 1, false);

    PowerStageProfile profile;
    profile.fault_active_low = true;
    PowerStageDriver driver(pwm_output, enable_line, fault_line, profile);
    gpio.set_input(1, true);

    CHECK(driver.update() == DriverError::None);
    CHECK(driver.set_duty(500) == DriverError::None);
    CHECK_NEAR(pwm.read(peripherals::PwmPeripheral::kDutyBase), 5000, 0);
    CHECK(driver.enable() == DriverError::None);
    CHECK(driver.enabled());
    CHECK_NEAR(pwm.read(peripherals::PwmPeripheral::kControl), 1, 0);
    CHECK((gpio.read(peripherals::GpioPort::kData) & 1u) != 0u);

    gpio.set_input(1, false);
    CHECK(driver.update() == DriverError::ProtectionActive);
    CHECK(driver.fault_latched());
    CHECK(!driver.enabled());
    CHECK_NEAR(pwm.read(peripherals::PwmPeripheral::kControl), 0, 0);
    CHECK_NEAR(pwm.read(peripherals::PwmPeripheral::kDutyBase), 0, 0);
    CHECK((gpio.read(peripherals::GpioPort::kData) & 1u) == 0u);
    CHECK(driver.enable() == DriverError::ProtectionActive);
    CHECK(driver.clear_fault() == DriverError::ProtectionActive);

    gpio.set_input(1, true);
    CHECK(driver.clear_fault() == DriverError::None);
    CHECK(!driver.fault_latched());
    CHECK(!driver.enabled());
    CHECK_NEAR(driver.duty(), 0, 0);
    CHECK(driver.set_duty(200) == DriverError::None);
    CHECK(driver.enable() == DriverError::None);
    CHECK(driver.set_duty(1001) == DriverError::OutOfRange);
    CHECK_NEAR(driver.duty(), 200, 0);

    power::BridgeParameters bridge_parameters;
    bridge_parameters.mode = power::BridgeMode::Averaged;
    bridge_parameters.modulation = power::BridgeModulation::Unipolar;
    bridge_parameters.switching.frequency_hz = 20'000.0;
    bridge_parameters.switching.dead_time_s = 0.0;
    bridge_parameters.switch_device = power::reference_ideal_switch();
    bridge_parameters.diode_device = power::reference_ideal_switch();
    power::HBridgeModel bridge(bridge_parameters);
    const power::BridgeResult bridge_result =
        bridge.evaluate(0.0, 24.0, 1.0, 0.75, true);
    CHECK(bridge_result.enabled);
    CHECK_NEAR(bridge_result.output_voltage, 12.0, 1e-12);
}

TEST(encoder_driver_reports_delta_direction_index_and_fault) {
    peripherals::QuadratureDecoder decoder(
        peripherals::QuadratureConfig{});
    b10::RegisterDeviceChannel channel(decoder);
    EncoderDriver driver(channel);
    EncoderSample sample;

    decoder.update(false, false, false, 0);
    decoder.update(true, false, false, 1'000);
    decoder.update(true, true, false, 2'000);
    decoder.update(false, true, false, 3'000);
    CHECK(driver.sample(sample) == DriverError::None);
    CHECK(sample.valid);
    CHECK_NEAR(sample.count, 3, 0);
    CHECK_NEAR(sample.delta, 0, 0);
    CHECK_NEAR(sample.position_rad, 3.0 * 2.0 * 3.14159265358979323846 / 4000.0,
               1e-12);

    decoder.update(false, false, false, 4'000);
    decoder.update(true, false, false, 5'000);
    decoder.update(true, true, false, 6'000);
    CHECK(driver.sample(sample) == DriverError::None);
    CHECK_NEAR(sample.delta, 3, 0);
    CHECK_NEAR(sample.direction, 1, 0);

    decoder.update(false, true, true, 7'000);
    CHECK(driver.sample(sample) == DriverError::None);
    CHECK(sample.index);
    CHECK_NEAR(sample.count, 7, 0);

    peripherals::QuadratureConfig fault_config;
    fault_config.faults = peripherals::FaultSchedule(
        {peripherals::FaultWindow{peripherals::PeripheralFaultType::EncoderGlitch,
                                  10.0, 0.0, 0.0}});
    peripherals::QuadratureDecoder faulty_decoder(fault_config);
    b10::RegisterDeviceChannel faulty_channel(faulty_decoder);
    EncoderDriver faulty_driver(faulty_channel);
    faulty_decoder.update(true, false, false, 10'000'000'000ULL);
    EncoderSample faulty_sample;
    CHECK(faulty_driver.sample(faulty_sample) ==
          DriverError::IntegrityError);
    CHECK(!faulty_sample.valid);

    EncoderProfile inverted_profile;
    inverted_profile.invert_direction = true;
    EncoderDriver inverted(channel, inverted_profile);
    CHECK(inverted.sample(sample) == DriverError::None);
    decoder.update(false, false, false, 8'000);
    CHECK(inverted.sample(sample) == DriverError::None);
    CHECK_NEAR(sample.count, -8, 0);
    CHECK_NEAR(sample.delta, -1, 0);
    CHECK_NEAR(sample.direction, -1, 0);
}

TEST(analog_sensor_driver_converts_and_reports_errors) {
    emulation::AnalogSensorParameters sensor_parameters;
    sensor_parameters.quantity = emulation::SensorQuantity::Voltage;
    sensor_parameters.name = "bus";
    sensor_parameters.unit = "V";
    sensor_parameters.gain = 1.0;
    sensor_parameters.bandwidth_hz = 0.0;
    sensor_parameters.minimum = -30.0;
    sensor_parameters.maximum = 30.0;
    sensor_parameters.noise_amplitude = 0.0;
    emulation::AnalogSensorModel sensor(sensor_parameters);
    const double measured = sensor.evaluate(0.0, 2.5, 0.0).measured_value;

    peripherals::AdcConfig adc_config;
    adc_config.channels = 4;
    adc_config.bits = 12;
    adc_config.reference_voltage = 5.0;
    adc_config.conversion_time_ns = 1'000;
    peripherals::AdcPeripheral adc(adc_config);
    b10::RegisterDeviceChannel channel(adc);
    AnalogSensorProfile profile;
    profile.channel = 0;
    profile.bits = 12;
    profile.reference_voltage = 5.0;
    profile.gain = 1.0;
    AnalogSensorDriver driver(channel, profile);

    adc.set_input(0, measured);
    CHECK(driver.start(0) == DriverError::None);
    CHECK(driver.start(1) == DriverError::Busy);
    adc.tick(4'000);
    AnalogSensorSample sample;
    CHECK(driver.poll(4'000, sample) == DriverError::None);
    CHECK(sample.valid);
    CHECK_NEAR(sample.voltage, 2.5, 1e-3);
    CHECK_NEAR(sample.value, 2.5, 1e-3);

    adc.set_input(0, 6.0);
    CHECK(driver.start(3'000) == DriverError::None);
    adc.tick(8'000);
    CHECK(driver.poll(8'000, sample) == DriverError::OutOfRange);
    CHECK(sample.out_of_range);
    CHECK(!sample.valid);

    adc.set_input(0, 1.0);
    CHECK(driver.start(7'000) == DriverError::None);
    CHECK(driver.poll(7'000 + 5'000'000, sample) == DriverError::Timeout);
    CHECK(driver.poll(8'000'000, sample) == DriverError::NotReady);
}

TEST(spi_and_i2c_register_device_drivers) {
    std::vector<peripherals::RegisterSpec> specs(8);
    auto spi_device = std::make_shared<peripherals::RegisterDevice>(specs);
    peripherals::SpiConfig spi_config;
    spi_config.clock_hz = 1'000'000;
    spi_config.mode = peripherals::SpiMode::Mode0;
    peripherals::SpiBus spi(spi_config);
    spi.add_slave(0, std::make_shared<peripherals::RegisterSpiSlave>(
                        peripherals::SpiMode::Mode0, spi_device));
    b10::SpiRegisterBus spi_bus(spi);
    RegisterDeviceDriver spi_driver(spi_bus, 0);
    std::uint8_t value = 0;
    spi_bus.set_time_ns(0);
    CHECK(spi_driver.write(2, 0xA5) == DriverError::None);
    spi_bus.set_time_ns(100'000);
    CHECK(spi_driver.read(2, value) == DriverError::None);
    CHECK_NEAR(value, 0xA5, 0);
    spi_bus.set_time_ns(300'000);
    CHECK(spi_driver.update_bits(2, 0x0F, 0x03) == DriverError::None);
    spi_bus.set_time_ns(500'000);
    CHECK(spi_driver.read(2, value) == DriverError::None);
    CHECK_NEAR(value, 0xA3, 0);
    CHECK(spi_driver.write(0x80, 0) == DriverError::OutOfRange);
    RegisterDeviceDriver absent_spi(spi_bus, 1);
    spi_bus.set_time_ns(700'000);
    CHECK(absent_spi.read(0, value) == DriverError::NotReady);

    auto i2c_device = std::make_shared<peripherals::RegisterDevice>(specs);
    peripherals::I2cConfig i2c_config;
    i2c_config.clock_hz = 100'000;
    i2c_config.timeout_ns = 1'000'000;
    peripherals::I2cBus i2c(i2c_config);
    i2c.add_slave(std::make_shared<peripherals::RegisterI2cSlave>(
        0x20, i2c_device));
    b10::I2cRegisterBus i2c_bus(i2c);
    RegisterDeviceDriver i2c_driver(i2c_bus, 0x20);
    i2c_bus.set_time_ns(0);
    CHECK(i2c_driver.write(3, 0x5A) == DriverError::None);
    i2c_bus.set_time_ns(1'000'000);
    CHECK(i2c_driver.read(3, value) == DriverError::None);
    CHECK_NEAR(value, 0x5A, 0);
    i2c_bus.set_time_ns(2'000'000);
    CHECK(i2c_driver.update_bits(3, 0xF0, 0x10) == DriverError::None);
    i2c_bus.set_time_ns(3'000'000);
    CHECK(i2c_driver.read(3, value) == DriverError::None);
    CHECK_NEAR(value, 0x1A, 0);
    RegisterDeviceDriver absent_i2c(i2c_bus, 0x21);
    i2c_bus.set_time_ns(4'000'000);
    CHECK(absent_i2c.read(0, value) == DriverError::NotReady);
}

TEST(driver_validation_rejects_invalid_profiles) {
    PowerStageProfile power_profile;
    power_profile.maximum_duty_permille = 0;
    CHECK_THROWS_AS(power_profile.validate(), std::invalid_argument);
    EncoderProfile encoder_profile;
    encoder_profile.counts_per_revolution = 0;
    CHECK_THROWS_AS(encoder_profile.validate(), std::invalid_argument);
    AnalogSensorProfile sensor_profile;
    sensor_profile.bits = 7;
    CHECK_THROWS_AS(sensor_profile.validate(), std::invalid_argument);
    ModbusMasterConfig master_config;
    master_config.response_timeout_ns = 0;
    CHECK_THROWS_AS(master_config.validate(), std::invalid_argument);
    ModbusSlaveConfig slave_config;
    slave_config.inter_frame_gap_ns = 0;
    CHECK_THROWS_AS(slave_config.validate(), std::invalid_argument);
    MemoryRegisterTable table(9, 5);
    CHECK_THROWS_AS(ModbusRtuSlave(1, table, slave_config),
                    std::invalid_argument);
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
