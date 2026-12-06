#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace controlcore::drivers {

struct AnalogSensorRegisterMap {
    std::uint16_t control_register = 0;
    std::uint16_t status_register = 1;
    std::uint16_t first_result_register = 2;
    std::uint32_t enable_bit = 1u << 0;
    std::uint32_t start_bit = 1u << 1;
    std::uint32_t busy_mask = 1u << 0;
    std::uint32_t done_mask = 1u << 1;
    std::uint32_t overrun_mask = 1u << 2;
    std::uint32_t overrange_mask = 1u << 3;
    std::uint32_t fault_mask = 1u << 4;
};

// ADC channel plus the linear transfer profile of the analog front end. Gain
// and offset are physical-units-per-volt calibration parameters; they are
// virtual reference values until B22 selects hardware.
struct AnalogSensorProfile {
    int channel = 0;
    int bits = 12;
    double reference_voltage = 5.0;
    double gain = 1.0;
    double offset = 0.0;
    std::uint64_t conversion_timeout_ns = 5'000'000;
    AnalogSensorRegisterMap registers;

    void validate() const {
        if (channel < 0) {
            throw std::invalid_argument("ADC channel must be non-negative");
        }
        if (bits < 8 || bits > 24) {
            throw std::invalid_argument("ADC bits must be 8..24");
        }
        if (!(reference_voltage > 0.0) || !std::isfinite(gain) ||
            !std::isfinite(offset)) {
            throw std::invalid_argument("invalid analog sensor profile");
        }
        if (conversion_timeout_ns == 0) {
            throw std::invalid_argument(
                "ADC conversion timeout must be positive");
        }
    }
};

struct AnalogSensorSample {
    DriverError error = DriverError::None;
    std::uint32_t raw = 0;
    double voltage = 0.0;
    double value = 0.0;
    bool valid = false;
    bool out_of_range = false;
};

class AnalogSensorDriver {
public:
    AnalogSensorDriver(RegisterChannel& channel,
                       AnalogSensorProfile profile = {})
        : channel_(channel), profile_(profile) {
        profile_.validate();
    }

    DriverError start(DriverTimeNs now_ns) {
        if (converting_) return DriverError::Busy;
        const std::uint32_t control =
            profile_.registers.enable_bit | profile_.registers.start_bit;
        const DriverError error =
            channel_.write(profile_.registers.control_register, control);
        if (error != DriverError::None) return error;
        converting_ = true;
        start_ns_ = now_ns;
        return DriverError::None;
    }

    DriverError poll(DriverTimeNs now_ns, AnalogSensorSample& result) {
        result = AnalogSensorSample{};
        if (!converting_) {
            result.error = DriverError::NotReady;
            return DriverError::NotReady;
        }
        std::uint32_t status = 0;
        DriverError error =
            channel_.read(profile_.registers.status_register, status);
        if (error != DriverError::None) {
            converting_ = false;
            result.error = error;
            return error;
        }
        if ((status & (profile_.registers.fault_mask |
                       profile_.registers.overrun_mask)) != 0u) {
            converting_ = false;
            result.error = DriverError::IntegrityError;
            return result.error;
        }
        if ((status & profile_.registers.done_mask) != 0u) {
            std::uint32_t raw = 0;
            error = channel_.read(
                static_cast<std::uint16_t>(
                    profile_.registers.first_result_register +
                    profile_.channel),
                raw);
            converting_ = false;
            if (error != DriverError::None) {
                result.error = error;
                return error;
            }
            const double full_scale =
                static_cast<double>((1u << static_cast<unsigned>(profile_.bits)) - 1u);
            result.raw = raw;
            result.voltage = static_cast<double>(raw) *
                             profile_.reference_voltage / full_scale;
            result.value =
                result.voltage * profile_.gain + profile_.offset;
            result.out_of_range =
                (status & profile_.registers.overrange_mask) != 0u;
            result.valid = !result.out_of_range;
            result.error = result.out_of_range ? DriverError::OutOfRange
                                               : DriverError::None;
            return result.error;
        }
        if (now_ns - start_ns_ >= profile_.conversion_timeout_ns) {
            converting_ = false;
            result.error = DriverError::Timeout;
            return DriverError::Timeout;
        }
        result.error = DriverError::NotReady;
        return DriverError::NotReady;
    }

    void cancel() noexcept { converting_ = false; }
    [[nodiscard]] bool busy() const noexcept { return converting_; }

private:
    RegisterChannel& channel_;
    AnalogSensorProfile profile_;
    DriverTimeNs start_ns_ = 0;
    bool converting_ = false;
};

}  // namespace controlcore::drivers
