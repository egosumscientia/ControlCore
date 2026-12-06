#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace controlcore::peripherals {

struct PwmConfig {
    int channels = 3;
    std::uint64_t frequency_hz = 20'000;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(channels >= 1 && channels <= 16,
                          "PWM channel count must be 1..16");
        require_condition(frequency_hz > 0, "PWM frequency must be positive");
    }
};

// Single-ended PWM source. Complementary outputs and dead time are stage
// concerns; B8 owns the bridge dead-time model.
class PwmPeripheral final : public VirtualDevice {
public:
    enum Register : std::uint32_t { kControl = 0, kStatus = 1,
                                    kDutyBase = 2 };
    enum Status : std::uint32_t {
        kFault = 1u << 0,
        kSaturated = 1u << 1
    };

    explicit PwmPeripheral(PwmConfig config)
        : config_(std::move(config)),
          duty_(static_cast<std::size_t>(config_.channels), 0),
          output_(static_cast<std::size_t>(config_.channels), false) {
        config_.validate();
        period_ns_ = static_cast<TimeNs>(1'000'000'000ULL /
                                         config_.frequency_hz);
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kControl) return control_;
        if (index == kStatus) return status_;
        if (index >= kDutyBase &&
            index < kDutyBase + static_cast<std::uint32_t>(config_.channels)) {
            return duty_[index - kDutyBase];
        }
        if (index == kDutyBase +
                         static_cast<std::uint32_t>(config_.channels)) {
            return errors_;
        }
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kControl) {
            control_ = value & 0x1u;
            return;
        }
        if (index == kStatus) {
            status_ &= ~value;
            return;
        }
        if (index >= kDutyBase &&
            index < kDutyBase + static_cast<std::uint32_t>(config_.channels)) {
            if (value > 10'000u) {
                status_ |= kSaturated;
                value = 10'000u;
            }
            duty_[index - kDutyBase] = value;
            return;
        }
        errors_ |= RegisterBank::kWriteProtected;
    }

    void tick(TimeNs now_ns) override {
        time_s_ = sim::to_seconds(now_ns);
        const bool fault = config_.faults.active(PeripheralFaultType::PwmFault,
                                                 time_s_);
        status_ = (status_ & ~kFault) | (fault ? kFault : 0u);
        const bool enabled = (control_ & 0x1u) != 0u && !fault;
        const TimeNs phase = period_ns_ > 0 ? now_ns % period_ns_ : 0;
        for (std::size_t channel = 0; channel < duty_.size(); ++channel) {
            const TimeNs on_time =
                (period_ns_ * static_cast<TimeNs>(duty_[channel])) / 10'000;
            output_[channel] = enabled && phase < on_time;
        }
    }

    void set_duty(int channel, std::uint32_t duty) {
        if (channel < 0 || channel >= config_.channels) {
            errors_ |= RegisterBank::kUnmapped;
            return;
        }
        write(kDutyBase + static_cast<std::uint32_t>(channel), duty);
    }

    [[nodiscard]] bool output(int channel) const noexcept {
        if (channel < 0 || channel >= config_.channels) return false;
        return output_[static_cast<std::size_t>(channel)];
    }

    [[nodiscard]] std::uint32_t status() const noexcept { return status_; }
    [[nodiscard]] std::uint32_t errors() const noexcept { return errors_; }
    [[nodiscard]] TimeNs period_ns() const noexcept { return period_ns_; }

private:
    PwmConfig config_;
    std::vector<std::uint32_t> duty_;
    std::vector<bool> output_;
    std::uint32_t control_ = 0;
    std::uint32_t status_ = 0;
    std::uint32_t errors_ = 0;
    TimeNs period_ns_ = 1;
    double time_s_ = 0.0;
};

}  // namespace controlcore::peripherals
