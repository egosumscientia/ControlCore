#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace controlcore::peripherals {

struct AdcConfig {
    int channels = 4;
    int bits = 12;
    double reference_voltage = 5.0;
    TimeNs conversion_time_ns = 1'000;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(channels >= 1 && channels <= 32,
                          "ADC channel count must be 1..32");
        require_condition(bits >= 8 && bits <= 24, "ADC bits must be 8..24");
        require_positive(reference_voltage, "ADC reference voltage");
        require_condition(conversion_time_ns > 0,
                          "ADC conversion time must be positive");
    }
};

class AdcPeripheral final : public VirtualDevice {
public:
    enum Register : std::uint32_t {
        kControl = 0,
        kStatus = 1,
        kResultBase = 2
    };
    enum Status : std::uint32_t {
        kBusy = 1u << 0,
        kDone = 1u << 1,
        kOverrun = 1u << 2,
        kOverrange = 1u << 3,
        kFault = 1u << 4
    };

    explicit AdcPeripheral(AdcConfig config)
        : config_(std::move(config)),
          inputs_(static_cast<std::size_t>(config_.channels), 0.0),
          results_(static_cast<std::size_t>(config_.channels), 0) {
        config_.validate();
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kControl) return control_;
        if (index == kStatus) return status_;
        if (index >= kResultBase &&
            index < kResultBase + static_cast<std::uint32_t>(config_.channels)) {
            return results_[index - kResultBase];
        }
        if (index == kResultBase +
                         static_cast<std::uint32_t>(config_.channels)) {
            return errors_;
        }
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kControl) {
            control_ = value & 0x3u;
            if ((value & 0x2u) != 0u && (value & 0x1u) != 0u) {
                start(now_ns_);
            }
            return;
        }
        if (index == kStatus) {
            status_ &= ~value;
            return;
        }
        errors_ |= RegisterBank::kWriteProtected;
    }

    void tick(TimeNs now_ns) override {
        now_ns_ = now_ns;
        time_s_ = sim::to_seconds(now_ns);
        while (converting_ && now_ns >= next_ready_ns_) {
            convert_channel(channel_index_);
            ++channel_index_;
            if (channel_index_ >= config_.channels) {
                converting_ = false;
                status_ |= kDone;
                status_ &= ~kBusy;
            } else {
                next_ready_ns_ += config_.conversion_time_ns;
            }
        }
    }

    void start(TimeNs now_ns) {
        now_ns_ = now_ns;
        if (converting_) {
            status_ |= kOverrun;
            return;
        }
        if (config_.faults.active(PeripheralFaultType::AdcOverrun, time_s_)) {
            status_ |= kOverrun;
        }
        converting_ = true;
        channel_index_ = 0;
        next_ready_ns_ = now_ns + config_.conversion_time_ns;
        status_ = (status_ & ~(kDone | kOverrange)) | kBusy;
    }

    void set_input(int channel, double volts) {
        if (channel < 0 || channel >= config_.channels) {
            errors_ |= RegisterBank::kUnmapped;
            return;
        }
        inputs_[static_cast<std::size_t>(channel)] = volts;
    }

    [[nodiscard]] std::uint32_t result(int channel) const noexcept {
        if (channel < 0 || channel >= config_.channels) return 0;
        return results_[static_cast<std::size_t>(channel)];
    }

    [[nodiscard]] std::uint32_t status() const noexcept { return status_; }
    [[nodiscard]] std::uint32_t errors() const noexcept { return errors_; }
    [[nodiscard]] bool busy() const noexcept { return converting_; }

private:
    void convert_channel(int channel) {
        const double input = inputs_[static_cast<std::size_t>(channel)];
        bool overrange = config_.faults.active(
            PeripheralFaultType::AdcOverrange, time_s_);
        if (input < 0.0 || input > config_.reference_voltage) {
            overrange = true;
        }
        if (overrange) status_ |= kOverrange;
        const double limited = std::clamp(input, 0.0,
                                          config_.reference_voltage);
        const double full_scale =
            static_cast<double>((1u << config_.bits) - 1u);
        const double raw =
            std::round(limited / config_.reference_voltage * full_scale);
        results_[static_cast<std::size_t>(channel)] =
            static_cast<std::uint32_t>(std::clamp(raw, 0.0, full_scale));
    }

    AdcConfig config_;
    std::vector<double> inputs_;
    std::vector<std::uint32_t> results_;
    std::uint32_t control_ = 0;
    std::uint32_t status_ = 0;
    std::uint32_t errors_ = 0;
    bool converting_ = false;
    int channel_index_ = 0;
    TimeNs next_ready_ns_ = 0;
    TimeNs now_ns_ = 0;
    double time_s_ = 0.0;
};

}  // namespace controlcore::peripherals
