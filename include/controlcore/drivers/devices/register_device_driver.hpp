#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <cstdint>

namespace controlcore::drivers {

// Byte-register device driver. It adds no retry policy of its own: the caller
// decides whether a Busy or IoError result is retried, which keeps the policy
// in the control/supervision layer. Read-modify-write is explicit so a driver
// never issues an unrequested write as a side effect of a read.
class RegisterDeviceDriver {
public:
    RegisterDeviceDriver(RegisterBus& bus, std::uint8_t address)
        : bus_(bus), address_(address) {}

    DriverError read(std::uint8_t reg, std::uint8_t& value) {
        return bus_.read(address_, reg, value);
    }

    DriverError write(std::uint8_t reg, std::uint8_t value) {
        return bus_.write(address_, reg, value);
    }

    DriverError update_bits(std::uint8_t reg, std::uint8_t mask,
                            std::uint8_t value) {
        std::uint8_t current = 0;
        const DriverError read_error = read(reg, current);
        if (read_error != DriverError::None) return read_error;
        const std::uint8_t updated =
            static_cast<std::uint8_t>((current & ~mask) | (value & mask));
        return write(reg, updated);
    }

    [[nodiscard]] std::uint8_t address() const noexcept { return address_; }

private:
    RegisterBus& bus_;
    std::uint8_t address_;
};

}  // namespace controlcore::drivers
