#pragma once

#include "controlcore/peripherals/common/device.hpp"

#include <cstdint>

namespace controlcore::peripherals {

struct WatchdogConfig {
    TimeNs timeout_ns = 10'000'000;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(timeout_ns > 0, "watchdog timeout must be positive");
    }
};

class WatchdogTimer final : public VirtualDevice {
public:
    enum Register : std::uint32_t { kControl = 0, kStatus = 1, kError = 2 };
    enum Status : std::uint32_t {
        kTimedOut = 1u << 0,
        kEnabled = 1u << 1
    };

    explicit WatchdogTimer(WatchdogConfig config)
        : config_(std::move(config)) {
        config_.validate();
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kControl) return enabled_ ? 1u : 0u;
        if (index == kStatus) {
            return (timed_out_ ? kTimedOut : 0u) |
                   (enabled_ ? kEnabled : 0u);
        }
        if (index == kError) return errors_;
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kControl) {
            if ((value & 0x4u) != 0u) {
                enabled_ = false;
                timed_out_ = false;
                return;
            }
            if ((value & 0x1u) != 0u) {
                if (!enabled_) last_kick_ns_ = now_ns_;
                enabled_ = true;
            }
            if ((value & 0x2u) != 0u) {
                last_kick_ns_ = now_ns_;
                timed_out_ = false;
            }
            return;
        }
        if (index == kStatus) {
            timed_out_ = false;
            return;
        }
        errors_ |= RegisterBank::kWriteProtected;
    }

    void tick(TimeNs now_ns) override {
        now_ns_ = now_ns;
        if (enabled_ && now_ns - last_kick_ns_ > config_.timeout_ns) {
            timed_out_ = true;
        }
    }

    [[nodiscard]] bool timed_out() const noexcept { return timed_out_; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }

private:
    WatchdogConfig config_;
    bool enabled_ = false;
    bool timed_out_ = false;
    TimeNs last_kick_ns_ = 0;
    TimeNs now_ns_ = 0;
    std::uint32_t errors_ = 0;
};

}  // namespace controlcore::peripherals
