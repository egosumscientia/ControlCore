#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"

#include <cstdint>
#include <stdexcept>

namespace controlcore::peripherals {

struct GpioConfig {
    int pin_count = 8;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(pin_count >= 1 && pin_count <= 32,
                          "GPIO pin count must be 1..32");
    }
};

class GpioPort final : public VirtualDevice {
public:
    enum Register : std::uint32_t { kData = 0, kDirection = 1, kStatus = 2,
                                    kError = 3 };
    enum Status : std::uint32_t {
        kStuckHigh = 1u << 0,
        kStuckLow = 1u << 1,
        kShort = 1u << 2
    };

    explicit GpioPort(GpioConfig config)
        : config_(std::move(config)) {
        config_.validate();
        mask_ = config_.pin_count == 32
                    ? 0xFFFFFFFFu
                    : ((1u << config_.pin_count) - 1u);
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kData) {
            std::uint32_t value = 0;
            for (int pin = 0; pin < config_.pin_count; ++pin) {
                if (read_pin(pin)) value |= (1u << pin);
            }
            return value;
        }
        if (index == kDirection) return directions_ & mask_;
        if (index == kStatus) return status_;
        if (index == kError) return errors_;
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kData) {
            outputs_ = (outputs_ & ~mask_) | (value & mask_);
            return;
        }
        if (index == kDirection) {
            directions_ = value & mask_;
            return;
        }
        if (index == kStatus) {
            status_ &= ~value;
            return;
        }
        if (index == kError) {
            errors_ |= RegisterBank::kWriteProtected;
            return;
        }
        errors_ |= RegisterBank::kUnmapped;
    }

    void tick(TimeNs now_ns) override {
        time_s_ = sim::to_seconds(now_ns);
        status_ = 0;
        if (config_.faults.active(PeripheralFaultType::GpioStuckHigh,
                                  time_s_)) {
            status_ |= kStuckHigh;
        }
        if (config_.faults.active(PeripheralFaultType::GpioStuckLow,
                                  time_s_)) {
            status_ |= kStuckLow;
        }
        if (config_.faults.active(PeripheralFaultType::GpioShort, time_s_)) {
            status_ |= kShort;
        }
    }

    void set_input(int pin, bool high) {
        if (pin < 0 || pin >= config_.pin_count) {
            errors_ |= RegisterBank::kUnmapped;
            return;
        }
        if (high) {
            inputs_ |= (1u << pin);
        } else {
            inputs_ &= ~(1u << pin);
        }
    }

    [[nodiscard]] bool read_pin(int pin) const {
        if (pin < 0 || pin >= config_.pin_count) return false;
        double magnitude = 0.0;
        if (config_.faults.active(PeripheralFaultType::GpioStuckHigh,
                                  time_s_, &magnitude) &&
            static_cast<int>(magnitude) == pin) {
            return true;
        }
        if (config_.faults.active(PeripheralFaultType::GpioStuckLow,
                                  time_s_, &magnitude) &&
            static_cast<int>(magnitude) == pin) {
            return false;
        }
        if (config_.faults.active(PeripheralFaultType::GpioShort, time_s_,
                                  &magnitude) &&
            static_cast<int>(magnitude) == pin) {
            return false;
        }
        if ((directions_ & (1u << pin)) != 0u) {
            return (outputs_ & (1u << pin)) != 0u;
        }
        return (inputs_ & (1u << pin)) != 0u;
    }

    void write_pin(int pin, bool high) {
        if (pin < 0 || pin >= config_.pin_count) {
            errors_ |= RegisterBank::kUnmapped;
            return;
        }
        directions_ |= (1u << pin);
        if (high) {
            outputs_ |= (1u << pin);
        } else {
            outputs_ &= ~(1u << pin);
        }
    }

    [[nodiscard]] std::uint32_t status() const noexcept { return status_; }
    [[nodiscard]] std::uint32_t errors() const noexcept { return errors_; }
    [[nodiscard]] int pin_count() const noexcept { return config_.pin_count; }

private:
    GpioConfig config_;
    std::uint32_t mask_ = 0;
    std::uint32_t directions_ = 0;
    std::uint32_t outputs_ = 0;
    std::uint32_t inputs_ = 0;
    std::uint32_t status_ = 0;
    std::uint32_t errors_ = 0;
    double time_s_ = 0.0;
};

}  // namespace controlcore::peripherals
