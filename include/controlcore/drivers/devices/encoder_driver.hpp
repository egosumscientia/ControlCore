#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace controlcore::drivers {

// Register profile of a quadrature decoder. The default masks match the B10
// VirtualDevice decoder; a physical decoder profile can be configured in B24
// without changing the driver.
struct EncoderRegisterMap {
    std::uint16_t count_register = 0;
    std::uint16_t status_register = 1;
    std::uint32_t positive_mask = 1u << 0;
    std::uint32_t negative_mask = 1u << 1;
    std::uint32_t index_mask = 1u << 2;
    std::uint32_t glitch_mask = 1u << 3;
    std::uint32_t fault_mask = 1u << 4;
};

struct EncoderProfile {
    std::int32_t counts_per_revolution = 4000;
    bool invert_direction = false;
    EncoderRegisterMap registers;

    void validate() const {
        if (counts_per_revolution <= 0) {
            throw std::invalid_argument(
                "encoder counts per revolution must be positive");
        }
    }
};

struct EncoderSample {
    DriverError error = DriverError::None;
    std::int32_t count = 0;
    std::int32_t delta = 0;
    int direction = 0;
    bool index = false;
    bool valid = false;
    double position_rad = 0.0;
};

// Reads an incremental encoder through a register channel. Speed measurement
// (M/T method, validity windows) belongs to B14/CMP-006; this driver only
// returns an integrity-checked position sample.
class EncoderDriver {
public:
    EncoderDriver(RegisterChannel& channel, EncoderProfile profile = {})
        : channel_(channel), profile_(profile) {
        profile_.validate();
    }

    DriverError sample(EncoderSample& result) {
        result = EncoderSample{};
        std::uint32_t raw_count = 0;
        DriverError error =
            channel_.read(profile_.registers.count_register, raw_count);
        if (error != DriverError::None) {
            result.error = error;
            return error;
        }
        std::uint32_t status = 0;
        error = channel_.read(profile_.registers.status_register, status);
        if (error != DriverError::None) {
            result.error = error;
            return error;
        }

        const std::int32_t count = static_cast<std::int32_t>(raw_count);
        std::int32_t delta = 0;
        if (have_sample_) {
            delta = static_cast<std::int32_t>(
                static_cast<std::uint32_t>(count) -
                static_cast<std::uint32_t>(last_count_));
        }
        have_sample_ = true;
        last_count_ = count;

        if (profile_.invert_direction) {
            delta = -delta;
        }
        const double counts =
            static_cast<double>(profile_.invert_direction ? -count : count);
        const bool glitch =
            (status & profile_.registers.glitch_mask) != 0u;
        const bool fault = (status & profile_.registers.fault_mask) != 0u;

        result.count = profile_.invert_direction ? -count : count;
        result.delta = delta;
        result.direction = delta > 0 ? 1 : (delta < 0 ? -1 : 0);
        result.index = (status & profile_.registers.index_mask) != 0u;
        result.valid = !glitch && !fault;
        result.position_rad =
            counts * 2.0 * 3.14159265358979323846 /
            static_cast<double>(profile_.counts_per_revolution);
        if (!result.valid) result.error = DriverError::IntegrityError;
        return result.error;
    }

    [[nodiscard]] const EncoderProfile& profile() const noexcept {
        return profile_;
    }

private:
    RegisterChannel& channel_;
    EncoderProfile profile_;
    std::int32_t last_count_ = 0;
    bool have_sample_ = false;
};

}  // namespace controlcore::drivers
