#pragma once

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
#include "controlcore/scenarios/common.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::scenarios {

namespace hw = controlcore::peripherals;

[[nodiscard]] inline hw::UartConfig uart_scenario_config() {
    hw::UartConfig config;
    config.baud_rate = 115'200;
    config.data_bits = 8;
    config.parity = hw::UartParity::None;
    config.stop_bits = 1;
    config.tx_fifo = 8;
    config.rx_fifo = 8;
    config.half_duplex = false;
    config.turnaround_ns = 0;
    return config;
}

[[nodiscard]] inline EvidenceRecord b10_uart_faults() {
    EvidenceBuilder builder("b10_uart_faults",
                            ScenarioCategory::Communication, 71, 1);
    builder.set_requirements({"RF-014"});
    builder.set_hazards({"HZ-014"});

    hw::UartConfig a = uart_scenario_config();
    hw::UartConfig b = uart_scenario_config();
    a.tx_fifo = 2;
    hw::UartLink link(a, b);
    link.a().write(hw::UartEndpoint::kData, 0x11);
    link.a().write(hw::UartEndpoint::kData, 0x22);
    link.a().write(hw::UartEndpoint::kData, 0x33);
    const std::uint32_t overrun_status = link.a().status();
    builder.criterion("uart_tx_overrun",
                      (overrun_status & hw::UartEndpoint::kTxOverrun) != 0u
                          ? 1.0
                          : 0.0,
                      1.0);
    builder.sample(0, {"tx_status", "rx_available"},
                   {static_cast<double>(overrun_status),
                    static_cast<double>(link.b().rx_available())});

    link.tick(1'000'000);
    const std::size_t delivered_before_recovery = link.b().rx_available();
    builder.criterion("uart_overrun_dropped",
                      static_cast<double>(delivered_before_recovery), 2.0);
    link.a().write(hw::UartEndpoint::kData, 0x44);
    link.tick(2'000'000);
    builder.criterion("uart_overrun_recovery",
                      static_cast<double>(link.b().rx_available()), 3.0);
    builder.sample(2'000'000, {"rx_available"},
                   {static_cast<double>(link.b().rx_available())});

    hw::UartConfig half_duplex = uart_scenario_config();
    half_duplex.half_duplex = true;
    hw::UartLink collision_link(half_duplex, half_duplex);
    collision_link.a().set_driver_enable(true);
    collision_link.b().set_driver_enable(true);
    collision_link.a().write(hw::UartEndpoint::kData, 0x55);
    collision_link.b().write(hw::UartEndpoint::kData, 0x66);
    collision_link.tick(10'000'000);
    const std::uint32_t collision_a = collision_link.a().status();
    const std::uint32_t collision_b = collision_link.b().status();
    builder.criterion(
        "uart_collision_a",
        (collision_a & hw::UartEndpoint::kCollision) != 0u ? 1.0 : 0.0,
        1.0);
    builder.criterion(
        "uart_collision_b",
        (collision_b & hw::UartEndpoint::kCollision) != 0u ? 1.0 : 0.0,
        1.0);
    builder.criterion("uart_collision_no_delivery",
                      static_cast<double>(collision_link.a().rx_available() +
                                          collision_link.b().rx_available()),
                      0.0);
    collision_link.a().write(hw::UartEndpoint::kStatus,
                             hw::UartEndpoint::kCollision);
    collision_link.b().write(hw::UartEndpoint::kStatus,
                             hw::UartEndpoint::kCollision);
    collision_link.a().write(hw::UartEndpoint::kData, 0x77);
    collision_link.tick(11'000'000);
    builder.criterion("uart_collision_recovery",
                      static_cast<double>(collision_link.b().rx_available()),
                      1.0);
    builder.sample(11'000'000,
                   {"collision_a", "collision_b", "recovered_rx"},
                   {static_cast<double>(collision_a),
                    static_cast<double>(collision_b),
                    static_cast<double>(
                        collision_link.b().rx_available())});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_spi_faults() {
    EvidenceBuilder builder("b10_spi_faults",
                            ScenarioCategory::Communication, 72, 1);
    builder.set_requirements({"RF-014"});
    builder.set_hazards({"HZ-014"});

    std::vector<hw::RegisterSpec> specs(8);
    auto device = std::make_shared<hw::RegisterDevice>(specs);
    hw::SpiConfig config;
    config.clock_hz = 1'000'000;
    config.mode = hw::SpiMode::Mode0;
    config.max_bytes = 2;
    config.faults = hw::FaultSchedule({hw::FaultWindow{
        hw::PeripheralFaultType::SpiBusy, 0.0, 0.05, 0.0}});
    hw::SpiBus bus(config);
    bus.add_slave(0, std::make_shared<hw::RegisterSpiSlave>(
                         hw::SpiMode::Mode0, device));

    std::uint8_t tx[3] = {0x02, 0xA5, 0x00};
    std::uint8_t rx[3] = {0, 0, 0};
    bus.clear_status();
    const bool busy_transfer = bus.transfer(0, tx, rx, 2, 0);
    builder.criterion("spi_busy", busy_transfer ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "spi_busy_status",
        (bus.status() & hw::SpiBus::kBusy) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_busy_no_write",
                      static_cast<double>(device->read(2)), 0.0);
    bus.clear_status();
    const bool busy_recovery = bus.transfer(0, tx, rx, 2, 100'000'000);
    builder.criterion("spi_busy_recovery", busy_recovery ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_busy_recovery_value",
                      static_cast<double>(device->read(2)), 0xA5);

    auto mismatch_device = std::make_shared<hw::RegisterDevice>(specs);
    bus.add_slave(1, std::make_shared<hw::RegisterSpiSlave>(
                         hw::SpiMode::Mode1, mismatch_device));
    std::uint8_t tx_mode[2] = {0x03, 0x11};
    bus.clear_status();
    const bool mode_transfer = bus.transfer(1, tx_mode, rx, 2, 200'000'000);
    builder.criterion("spi_mode_mismatch", mode_transfer ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "spi_mode_status",
        (bus.status() & hw::SpiBus::kModeMismatch) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_mode_no_write",
                      static_cast<double>(mismatch_device->read(3)), 0.0);
    bus.add_slave(2, std::make_shared<hw::RegisterSpiSlave>(
                         hw::SpiMode::Mode0, mismatch_device));
    bus.clear_status();
    const bool mode_recovery =
        bus.transfer(2, tx_mode, rx, 2, 300'000'000);
    builder.criterion("spi_mode_recovery", mode_recovery ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_mode_recovery_value",
                      static_cast<double>(mismatch_device->read(3)), 0x11);

    bus.clear_status();
    const bool missing_cs = bus.transfer(7, tx, rx, 2, 400'000'000);
    builder.criterion("spi_chip_select", missing_cs ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "spi_chip_select_status",
        (bus.status() & hw::SpiBus::kChipSelect) != 0u ? 1.0 : 0.0, 1.0);

    std::uint8_t tx_overrun[3] = {0x04, 0x5A, 0x00};
    std::uint8_t rx_overrun[3] = {0, 0, 0};
    bus.clear_status();
    const bool overrun_transfer =
        bus.transfer(0, tx_overrun, rx_overrun, 3, 500'000'000);
    builder.criterion("spi_overrun", overrun_transfer ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "spi_overrun_status",
        (bus.status() & hw::SpiBus::kOverrun) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_overrun_no_write",
                      static_cast<double>(device->read(4)), 0.0);
    bus.clear_status();
    const bool overrun_recovery =
        bus.transfer(0, tx_overrun, rx_overrun, 2, 600'000'000);
    builder.criterion("spi_overrun_recovery",
                      overrun_recovery ? 1.0 : 0.0, 1.0);
    builder.criterion("spi_overrun_recovery_value",
                      static_cast<double>(device->read(4)), 0x5A);
    builder.sample(600'000'000, {"reg2", "reg3", "reg4"},
                   {static_cast<double>(device->read(2)),
                    static_cast<double>(device->read(3)),
                    static_cast<double>(device->read(4))});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_i2c_faults() {
    EvidenceBuilder builder("b10_i2c_faults",
                            ScenarioCategory::Communication, 73, 1);
    builder.set_requirements({"RF-014"});
    builder.set_hazards({"HZ-014"});

    std::vector<hw::RegisterSpec> specs(8);
    auto device = std::make_shared<hw::RegisterDevice>(specs);
    hw::I2cConfig config;
    config.clock_hz = 100'000;
    config.timeout_ns = 1'000'000;
    config.faults = hw::FaultSchedule({
        hw::FaultWindow{hw::PeripheralFaultType::I2cBusy, 0.0, 0.05, 0.0},
        hw::FaultWindow{hw::PeripheralFaultType::I2cNack, 0.10, 0.05, 0.0},
        hw::FaultWindow{hw::PeripheralFaultType::I2cTimeout, 0.20, 0.05,
                        0.0}});
    hw::I2cBus bus(config);
    bus.add_slave(std::make_shared<hw::RegisterI2cSlave>(0x20, device));
    std::uint8_t data[2] = {0x02, 0xA5};

    bus.clear_status();
    const bool busy_write = bus.write(0x20, data, 2, 0);
    builder.criterion("i2c_busy", busy_write ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "i2c_busy_status",
        (bus.status() & hw::I2cBus::kBusy) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("i2c_busy_no_write",
                      static_cast<double>(device->read(2)), 0.0);

    bus.clear_status();
    const bool nack_write = bus.write(0x20, data, 2, 100'000'000);
    builder.criterion("i2c_nack", nack_write ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "i2c_nack_status",
        (bus.status() & hw::I2cBus::kNack) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("i2c_nack_no_write",
                      static_cast<double>(device->read(2)), 0.0);

    bus.clear_status();
    const bool timeout_write = bus.write(0x20, data, 2, 200'000'000);
    builder.criterion("i2c_timeout", timeout_write ? 0.0 : 1.0, 1.0);
    builder.criterion(
        "i2c_timeout_status",
        (bus.status() & hw::I2cBus::kTimeout) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("i2c_timeout_no_write",
                      static_cast<double>(device->read(2)), 0.0);

    bus.clear_status();
    const bool recovery = bus.write(0x20, data, 2, 300'000'000);
    builder.criterion("i2c_recovery", recovery ? 1.0 : 0.0, 1.0);
    builder.criterion("i2c_recovery_value",
                      static_cast<double>(device->read(2)), 0xA5);
    builder.sample(300'000'000, {"reg2"},
                   {static_cast<double>(device->read(2))});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_gpio_faults() {
    EvidenceBuilder builder("b10_gpio_faults",
                            ScenarioCategory::Sensory, 74, 1);
    builder.set_requirements({"RF-013"});
    builder.set_hazards({"HZ-013"});

    hw::GpioConfig config;
    config.pin_count = 4;
    config.faults = hw::FaultSchedule({
        hw::FaultWindow{hw::PeripheralFaultType::GpioStuckHigh, 0.10, 0.10,
                        0.0},
        hw::FaultWindow{hw::PeripheralFaultType::GpioStuckLow, 0.30, 0.10,
                        1.0},
        hw::FaultWindow{hw::PeripheralFaultType::GpioShort, 0.50, 0.10, 2.0}});
    hw::GpioPort port(config);
    port.write(hw::GpioPort::kDirection, 0x7u);
    port.write(hw::GpioPort::kData, 0x0u);

    port.tick(150'000'000);
    const std::uint32_t high_data = port.read(hw::GpioPort::kData);
    const std::uint32_t high_status = port.read(hw::GpioPort::kStatus);
    builder.criterion("gpio_stuck_high",
                      (high_data & 0x1u) != 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("gpio_stuck_high_status",
                      (high_status & hw::GpioPort::kStuckHigh) != 0u ? 1.0
                                                                     : 0.0,
                      1.0);

    port.write(hw::GpioPort::kData, 0x2u);
    port.tick(350'000'000);
    const std::uint32_t low_data = port.read(hw::GpioPort::kData);
    const std::uint32_t low_status = port.read(hw::GpioPort::kStatus);
    builder.criterion("gpio_stuck_low",
                      (low_data & 0x2u) == 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("gpio_stuck_low_status",
                      (low_status & hw::GpioPort::kStuckLow) != 0u ? 1.0
                                                                   : 0.0,
                      1.0);

    port.write(hw::GpioPort::kData, 0x4u);
    port.tick(550'000'000);
    const std::uint32_t short_data = port.read(hw::GpioPort::kData);
    const std::uint32_t short_status = port.read(hw::GpioPort::kStatus);
    builder.criterion("gpio_short",
                      (short_data & 0x4u) == 0u ? 1.0 : 0.0, 1.0);
    builder.criterion("gpio_short_status",
                      (short_status & hw::GpioPort::kShort) != 0u ? 1.0 : 0.0,
                      1.0);

    port.write(hw::GpioPort::kData, 0x6u);
    port.tick(700'000'000);
    const std::uint32_t recovered =
        port.read(hw::GpioPort::kData);
    builder.criterion("gpio_recovery",
                      (recovered & 0x6u) == 0x6u ? 1.0 : 0.0, 1.0);
    builder.sample(700'000'000, {"gpio_data"},
                   {static_cast<double>(recovered)});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_adc_faults() {
    EvidenceBuilder builder("b10_adc_faults", ScenarioCategory::Sensory, 75,
                            1);
    builder.set_requirements({"RF-013"});
    builder.set_hazards({"HZ-013"});

    hw::AdcConfig config;
    config.channels = 2;
    config.bits = 12;
    config.reference_voltage = 5.0;
    config.conversion_time_ns = 1'000;
    hw::AdcPeripheral adc(config);

    adc.set_input(0, 6.0);
    adc.start(0);
    adc.tick(2'000);
    builder.criterion("adc_overrange",
                      (adc.status() & hw::AdcPeripheral::kOverrange) != 0u
                          ? 1.0
                          : 0.0,
                      1.0);
    builder.criterion("adc_overrange_result",
                      static_cast<double>(adc.result(0)), 4095.0);

    adc.set_input(0, 2.5);
    adc.start(3'000);
    adc.start(3'000);
    builder.criterion("adc_overrun",
                      (adc.status() & hw::AdcPeripheral::kOverrun) != 0u
                          ? 1.0
                          : 0.0,
                      1.0);
    adc.tick(5'000);
    builder.criterion("adc_overrun_result",
                      static_cast<double>(adc.result(0)), 2048.0);

    adc.write(hw::AdcPeripheral::kStatus, hw::AdcPeripheral::kOverrun);
    adc.start(6'000);
    adc.tick(8'000);
    builder.criterion("adc_recovery",
                      (adc.status() & hw::AdcPeripheral::kOverrun) == 0u
                          ? 1.0
                          : 0.0,
                      1.0);
    builder.criterion("adc_recovery_result",
                      static_cast<double>(adc.result(0)), 2048.0);
    builder.sample(8'000, {"adc_status", "adc_result"},
                   {static_cast<double>(adc.status()),
                    static_cast<double>(adc.result(0))});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_pwm_fault() {
    EvidenceBuilder builder("b10_pwm_fault", ScenarioCategory::Electrical, 76,
                            1);
    builder.set_requirements({"RF-019"});
    builder.set_hazards({"HZ-009"});

    hw::PwmConfig config;
    config.channels = 1;
    config.frequency_hz = 20'000;
    config.faults = hw::FaultSchedule({hw::FaultWindow{
        hw::PeripheralFaultType::PwmFault, 0.10, 0.10, 0.0}});
    hw::PwmPeripheral pwm(config);
    pwm.write(hw::PwmPeripheral::kControl, 1u);
    pwm.set_duty(0, 5'000);
    pwm.tick(0);
    builder.criterion("pwm_nominal_output", pwm.output(0) ? 1.0 : 0.0, 1.0);

    pwm.tick(150'000'000);
    builder.criterion("pwm_fault",
                      (pwm.status() & hw::PwmPeripheral::kFault) != 0u ? 1.0
                                                                      : 0.0,
                      1.0);
    builder.criterion("pwm_fault_output", pwm.output(0) ? 1.0 : 0.0, 0.0);

    pwm.tick(250'000'000);
    builder.criterion("pwm_recovery",
                      (pwm.status() & hw::PwmPeripheral::kFault) == 0u ? 1.0
                                                                      : 0.0,
                      1.0);
    builder.criterion("pwm_recovery_output", pwm.output(0) ? 1.0 : 0.0, 1.0);
    builder.sample(250'000'000, {"pwm_status", "pwm_output"},
                   {static_cast<double>(pwm.status()),
                    pwm.output(0) ? 1.0 : 0.0});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_encoder_glitch() {
    EvidenceBuilder builder("b10_encoder_glitch", ScenarioCategory::Sensory,
                            77, 1);
    builder.set_requirements({"RF-011", "RF-013"});
    builder.set_hazards({"HZ-013"});

    hw::QuadratureConfig config;
    config.minimum_pulse_ns = 0;
    config.faults = hw::FaultSchedule({hw::FaultWindow{
        hw::PeripheralFaultType::EncoderGlitch, 0.10, 0.10, 0.0}});
    hw::QuadratureDecoder decoder(config);
    decoder.update(false, false, false, 0);
    decoder.update(true, false, false, 1'000'000);
    decoder.update(true, true, false, 2'000'000);
    const std::int32_t before = decoder.count();
    builder.criterion("encoder_count_before", before, 2.0);

    decoder.update(false, true, false, 150'000'000);
    builder.criterion("encoder_glitch_count", decoder.count(), 2.0);
    builder.criterion(
        "encoder_glitch",
        (decoder.status() & hw::QuadratureDecoder::kGlitch) != 0u ? 1.0 : 0.0,
        1.0);

    decoder.update(false, false, false, 250'000'000);
    builder.criterion("encoder_recovery_count", decoder.count(), 3.0);
    builder.sample(250'000'000, {"count", "status"},
                   {static_cast<double>(decoder.count()),
                    static_cast<double>(decoder.status())});
    return builder.finish();
}

[[nodiscard]] inline EvidenceRecord b10_watchdog_timeout() {
    EvidenceBuilder builder("b10_watchdog_timeout", ScenarioCategory::Sensory,
                            78, 1);
    builder.set_requirements({"RNF-005", "RF-020"});
    builder.set_hazards({"HZ-016"});

    hw::WatchdogConfig config;
    config.timeout_ns = 10'000'000;
    hw::WatchdogTimer watchdog(config);
    watchdog.write(hw::WatchdogTimer::kControl, 1u);
    watchdog.tick(5'000'000);
    builder.criterion("watchdog_alive", watchdog.timed_out() ? 1.0 : 0.0,
                      0.0);
    watchdog.tick(11'000'000);
    builder.criterion("watchdog_timeout", watchdog.timed_out() ? 1.0 : 0.0,
                      1.0);
    builder.criterion(
        "watchdog_timeout_status",
        (watchdog.read(hw::WatchdogTimer::kStatus) &
         hw::WatchdogTimer::kTimedOut) != 0u
            ? 1.0
            : 0.0,
        1.0);
    watchdog.write(hw::WatchdogTimer::kControl, 2u);
    watchdog.tick(12'000'000);
    builder.criterion("watchdog_recovery", watchdog.timed_out() ? 1.0 : 0.0,
                      0.0);
    builder.criterion("watchdog_still_enabled",
                      watchdog.enabled() ? 1.0 : 0.0, 1.0);
    builder.sample(12'000'000, {"timed_out", "enabled"},
                   {watchdog.timed_out() ? 1.0 : 0.0,
                    watchdog.enabled() ? 1.0 : 0.0});
    return builder.finish();
}

}  // namespace controlcore::scenarios
