#pragma once

#include "controlcore/core/kernel.hpp"
#include "controlcore/drivers/adapters/b10_adapters.hpp"
#include "controlcore/drivers/devices/encoder_driver.hpp"
#include "controlcore/hal/hardware.hpp"
#include "controlcore/peripherals/adc/adc.hpp"
#include "controlcore/peripherals/buses/uart.hpp"
#include "controlcore/peripherals/encoders/quadrature_decoder.hpp"
#include "controlcore/peripherals/gpio/gpio.hpp"
#include "controlcore/peripherals/pwm/pwm.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::integration {

// B6 clock adapter. The core receives only the HAL Clock contract.
class EngineClock final : public hal::Clock {
public:
    explicit EngineClock(const sim::SimulationEngine& engine)
        : engine_(engine) {}

    [[nodiscard]] hal::TimeNs now_ns() const override {
        return static_cast<hal::TimeNs>(engine_.time_ns());
    }

private:
    const sim::SimulationEngine& engine_;
};

// B10 ADC adapter. Conversion completion remains a B10 tick responsibility.
class B10AdcInput final : public hal::AnalogInput {
public:
    B10AdcInput(peripherals::AdcPeripheral& adc, int bits,
                double reference_voltage)
        : adc_(adc), bits_(bits), reference_voltage_(reference_voltage) {
        if (bits_ < 8 || bits_ > 24 || !(reference_voltage_ > 0.0)) {
            throw std::invalid_argument("invalid ADC adapter profile");
        }
    }

    hal::DriverError start_conversion(int) override {
        adc_.write(peripherals::AdcPeripheral::kControl, 0x3u);
        return hal::DriverError::None;
    }

    hal::DriverError read(int channel, hal::AnalogSample& sample) override {
        sample = hal::AnalogSample{};
        const std::uint32_t status =
            adc_.read(peripherals::AdcPeripheral::kStatus);
        if ((status & (peripherals::AdcPeripheral::kFault |
                       peripherals::AdcPeripheral::kOverrun)) != 0u) {
            return hal::DriverError::IntegrityError;
        }
        const bool done =
            (status & peripherals::AdcPeripheral::kDone) != 0u;
        sample.out_of_range =
            (status & peripherals::AdcPeripheral::kOverrange) != 0u;
        sample.saturated = sample.out_of_range;
        if (!done) return hal::DriverError::NotReady;
        sample.raw = adc_.result(channel);
        const double full_scale =
            static_cast<double>((1u << static_cast<unsigned>(bits_)) - 1u);
        sample.voltage = static_cast<double>(sample.raw) *
                         reference_voltage_ / full_scale;
        sample.valid = !sample.out_of_range;
        return sample.out_of_range ? hal::DriverError::OutOfRange
                                   : hal::DriverError::None;
    }

private:
    peripherals::AdcPeripheral& adc_;
    int bits_;
    double reference_voltage_;
};

// B10 decoder + B11 driver adapter for the HAL encoder contract.
class B10EncoderInput final : public hal::EncoderInput {
public:
    explicit B10EncoderInput(peripherals::QuadratureDecoder& decoder)
        : channel_(decoder), driver_(channel_) {}

    hal::DriverError read(hal::EncoderSample& sample) override {
        drivers::EncoderSample value;
        const hal::DriverError error = driver_.sample(value);
        sample.count = value.count;
        sample.delta = value.delta;
        sample.direction = value.direction;
        sample.index = value.index;
        sample.valid = value.valid;
        return error;
    }

private:
    drivers::b10::RegisterDeviceChannel channel_;
    drivers::EncoderDriver driver_;
};

// B10 PWM/GPIO adapter for the HAL actuation contract.
class B10Actuation final : public hal::Actuation {
public:
    B10Actuation(peripherals::PwmPeripheral& pwm, int channel,
                 peripherals::GpioPort& enable_port, int enable_pin,
                 peripherals::GpioPort& fault_port, int fault_pin)
        : pwm_(pwm, channel),
          enable_(enable_port, enable_pin, true),
          fault_(fault_port, fault_pin, false) {}

    drivers::PwmOutput& pwm() override { return pwm_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }

private:
    drivers::b10::PwmPeripheralOutput pwm_;
    drivers::b10::GpioDigitalLine enable_;
    drivers::b10::GpioDigitalLine fault_;
};

// B10 UART + register bus adapter for the HAL communication contract.
class B10Communication final : public hal::Communication {
public:
    B10Communication(peripherals::UartEndpoint& uart,
                     drivers::RegisterBus& register_bus)
        : uart_(uart), register_bus_(register_bus) {}

    drivers::ByteChannel& byte_channel() override { return uart_; }
    drivers::RegisterBus& register_bus() override { return register_bus_; }

private:
    drivers::b10::UartByteChannel uart_;
    drivers::RegisterBus& register_bus_;
};

// Drives the kernel from a B6 engine at the engine's own step. The kernel must
// be constructed with the same start/step and initialized before engine.start().
inline void attach_kernel_to_engine(sim::SimulationEngine& engine,
                                    core::Kernel& kernel,
                                    sim::TimeNs engine_step_ns) {
    if (kernel.executor().step_ns() != engine_step_ns) {
        throw std::invalid_argument(
            "core step does not match the B6 simulation step");
    }
    if (kernel.executor().start_ns() != engine.time_ns()) {
        throw std::invalid_argument(
            "core start does not match the B6 simulation start");
    }
    const sim::TimeNs start_ns = engine.time_ns();
    engine.add_periodic_task(
        "core_kernel", engine_step_ns, 0, 0,
        [&kernel, start_ns](sim::SimulationEngine& running) {
            if (running.time_ns() != start_ns) kernel.step();
        });
}

}  // namespace controlcore::integration
