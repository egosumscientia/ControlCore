#pragma once

#include "controlcore/drivers/common/transport.hpp"
#include "controlcore/peripherals/buses/i2c.hpp"
#include "controlcore/peripherals/buses/spi.hpp"
#include "controlcore/peripherals/buses/uart.hpp"
#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/gpio/gpio.hpp"
#include "controlcore/peripherals/pwm/pwm.hpp"

#include <cstdint>
#include <stdexcept>

namespace controlcore::drivers::b10 {

// Adapters that bind simulation-independent drivers to the B10 virtual
// peripherals. The driver cores include none of these headers, so B24 can
// replace them with a physical HAL without changing the drivers.

class UartByteChannel final : public ByteChannel {
public:
    explicit UartByteChannel(peripherals::UartEndpoint& endpoint)
        : endpoint_(endpoint) {}

    DriverError write_byte(std::uint8_t value) override {
        using Endpoint = peripherals::UartEndpoint;
        endpoint_.write(Endpoint::kStatus,
                        Endpoint::kTxOverrun | Endpoint::kTxBlocked);
        endpoint_.write(Endpoint::kData, value);
        const std::uint32_t status = endpoint_.status();
        if ((status & Endpoint::kTxOverrun) != 0u) {
            return DriverError::Busy;
        }
        // Disconnected is a latched receive-side condition. It is reported by
        // error() but must not block local transmission, or a transient loss
        // would permanently prevent the responder from answering a retry.
        if ((status & Endpoint::kTxBlocked) != 0u) {
            return DriverError::IoError;
        }
        return DriverError::None;
    }

    DriverError read_byte(std::uint8_t& value) override {
        using Endpoint = peripherals::UartEndpoint;
        endpoint_.write(Endpoint::kStatus, Endpoint::kRxEmpty);
        // RxEmpty also reflects the current FIFO state. Checking it before the
        // read avoids discarding the byte that empties the FIFO.
        if ((endpoint_.status() & Endpoint::kRxEmpty) != 0u) {
            return DriverError::NotReady;
        }
        const std::uint32_t byte = endpoint_.read(Endpoint::kData);
        value = static_cast<std::uint8_t>(byte & 0xFFu);
        return DriverError::None;
    }

    [[nodiscard]] bool tx_idle() const override {
        return (endpoint_.status() & peripherals::UartEndpoint::kTxBusy) == 0u;
    }

    [[nodiscard]] DriverError error() const override {
        using Endpoint = peripherals::UartEndpoint;
        const std::uint32_t mask = Endpoint::kRxOverrun |
                                   Endpoint::kFraming | Endpoint::kParity |
                                   Endpoint::kDisconnected |
                                   Endpoint::kCollision;
        return (endpoint_.status() & mask) != 0u ? DriverError::IoError
                                                 : DriverError::None;
    }

    void clear_error() override {
        using Endpoint = peripherals::UartEndpoint;
        endpoint_.write(Endpoint::kStatus,
                        Endpoint::kRxOverrun | Endpoint::kFraming |
                            Endpoint::kParity | Endpoint::kDisconnected |
                            Endpoint::kCollision | Endpoint::kTxOverrun |
                            Endpoint::kTxBlocked);
    }

private:
    peripherals::UartEndpoint& endpoint_;
};

class RegisterDeviceChannel final : public RegisterChannel {
public:
    explicit RegisterDeviceChannel(peripherals::VirtualDevice& device)
        : device_(device) {}

    DriverError read(std::uint16_t index,
                     std::uint32_t& value) override {
        value = device_.read(index);
        return DriverError::None;
    }

    DriverError write(std::uint16_t index, std::uint32_t value) override {
        device_.write(index, value);
        return DriverError::None;
    }

private:
    peripherals::VirtualDevice& device_;
};

class PwmPeripheralOutput final : public PwmOutput {
public:
    PwmPeripheralOutput(peripherals::PwmPeripheral& pwm, int channel)
        : pwm_(pwm), channel_(channel) {
        if (channel < 0) {
            throw std::invalid_argument("PWM channel must be non-negative");
        }
    }

    DriverError set_duty_permille(std::uint16_t duty) override {
        if (duty > 1000) return DriverError::OutOfRange;
        pwm_.set_duty(channel_, static_cast<std::uint32_t>(duty) * 10u);
        return status();
    }

    DriverError set_enabled(bool enabled) override {
        if (enabled && status() == DriverError::ProtectionActive) {
            return DriverError::ProtectionActive;
        }
        pwm_.write(peripherals::PwmPeripheral::kControl,
                   enabled ? 1u : 0u);
        return DriverError::None;
    }

    [[nodiscard]] DriverError status() const override {
        return (pwm_.status() & peripherals::PwmPeripheral::kFault) != 0u
                   ? DriverError::ProtectionActive
                   : DriverError::None;
    }

private:
    peripherals::PwmPeripheral& pwm_;
    int channel_;
};

class GpioDigitalLine final : public DigitalLine {
public:
    GpioDigitalLine(peripherals::GpioPort& port, int pin, bool output)
        : port_(port), pin_(pin), output_(output) {
        if (pin < 0) {
            throw std::invalid_argument("GPIO pin must be non-negative");
        }
        std::uint32_t direction =
            port_.read(peripherals::GpioPort::kDirection);
        if (output_) {
            direction |= (1u << pin_);
        } else {
            direction &= ~(1u << pin_);
        }
        port_.write(peripherals::GpioPort::kDirection, direction);
    }

    DriverError write(bool high) override {
        if (!output_) return DriverError::Unsupported;
        const std::uint32_t data = port_.read(peripherals::GpioPort::kData);
        const std::uint32_t mask = 1u << pin_;
        port_.write(peripherals::GpioPort::kData,
                    high ? (data | mask) : (data & ~mask));
        return DriverError::None;
    }

    DriverError read(bool& high) override {
        const std::uint32_t data =
            port_.read(peripherals::GpioPort::kData);
        high = (data & (1u << pin_)) != 0u;
        return DriverError::None;
    }

private:
    peripherals::GpioPort& port_;
    int pin_;
    bool output_;
};

class SpiRegisterBus final : public RegisterBus {
public:
    explicit SpiRegisterBus(peripherals::SpiBus& bus) : bus_(bus) {}

    DriverError read(std::uint8_t address, std::uint8_t reg,
                     std::uint8_t& value) override {
        if (reg >= 0x80u) return DriverError::OutOfRange;
        std::uint8_t tx[2] = {
            static_cast<std::uint8_t>(reg | 0x80u), 0};
        std::uint8_t rx[2] = {0, 0};
        bus_.clear_status();
        if (!bus_.transfer(address, tx, rx, 2, now_ns_)) {
            return map_status();
        }
        value = rx[1];
        now_ns_ += bus_.last_duration_ns();
        return DriverError::None;
    }

    DriverError write(std::uint8_t address, std::uint8_t reg,
                      std::uint8_t value) override {
        if (reg >= 0x80u) return DriverError::OutOfRange;
        std::uint8_t tx[2] = {reg, value};
        std::uint8_t rx[2] = {0, 0};
        bus_.clear_status();
        if (!bus_.transfer(address, tx, rx, 2, now_ns_)) {
            return map_status();
        }
        now_ns_ += bus_.last_duration_ns();
        return DriverError::None;
    }

    void set_time_ns(DriverTimeNs now_ns) noexcept { now_ns_ = now_ns; }

private:
    [[nodiscard]] DriverError map_status() const {
        const std::uint32_t status = bus_.status();
        if ((status & peripherals::SpiBus::kBusy) != 0u) {
            return DriverError::Busy;
        }
        if ((status & peripherals::SpiBus::kChipSelect) != 0u) {
            return DriverError::NotReady;
        }
        return DriverError::IoError;
    }

    peripherals::SpiBus& bus_;
    DriverTimeNs now_ns_ = 0;
};

class I2cRegisterBus final : public RegisterBus {
public:
    explicit I2cRegisterBus(peripherals::I2cBus& bus) : bus_(bus) {}

    DriverError read(std::uint8_t address, std::uint8_t reg,
                     std::uint8_t& value) override {
        bus_.clear_status();
        if (!bus_.write(address, &reg, 1, now_ns_)) {
            return map_status();
        }
        const peripherals::TimeNs read_time =
            now_ns_ + bus_.last_duration_ns();
        if (!bus_.read(address, &value, 1, read_time)) {
            return map_status();
        }
        now_ns_ = read_time + bus_.last_duration_ns();
        return DriverError::None;
    }

    DriverError write(std::uint8_t address, std::uint8_t reg,
                      std::uint8_t value) override {
        std::uint8_t data[2] = {reg, value};
        bus_.clear_status();
        if (!bus_.write(address, data, 2, now_ns_)) {
            return map_status();
        }
        now_ns_ += bus_.last_duration_ns();
        return DriverError::None;
    }

    void set_time_ns(DriverTimeNs now_ns) noexcept { now_ns_ = now_ns; }

private:
    [[nodiscard]] DriverError map_status() const {
        const std::uint32_t status = bus_.status();
        if ((status & peripherals::I2cBus::kBusy) != 0u) {
            return DriverError::Busy;
        }
        if ((status & (peripherals::I2cBus::kAddressNotFound |
                       peripherals::I2cBus::kNack)) != 0u) {
            return DriverError::NotReady;
        }
        if ((status & peripherals::I2cBus::kTimeout) != 0u) {
            return DriverError::Timeout;
        }
        return DriverError::IoError;
    }

    peripherals::I2cBus& bus_;
    DriverTimeNs now_ns_ = 0;
};

}  // namespace controlcore::drivers::b10
