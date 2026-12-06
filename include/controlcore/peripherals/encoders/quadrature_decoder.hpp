#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"

#include <cstdint>

namespace controlcore::peripherals {

struct QuadratureConfig {
    TimeNs minimum_pulse_ns = 0;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(minimum_pulse_ns >= 0,
                          "encoder minimum pulse must be non-negative");
    }
};

// Event-driven A/B/Z decoder with 4x counting, glitch rejection and index
// latching. The caller supplies edge times; no implicit sampling is assumed.
class QuadratureDecoder final : public VirtualDevice {
public:
    enum Register : std::uint32_t { kCount = 0, kStatus = 1, kError = 2 };
    enum Status : std::uint32_t {
        kPositive = 1u << 0,
        kNegative = 1u << 1,
        kIndex = 1u << 2,
        kGlitch = 1u << 3,
        kFault = 1u << 4
    };

    explicit QuadratureDecoder(QuadratureConfig config)
        : config_(std::move(config)) {
        config_.validate();
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kCount) {
            return static_cast<std::uint32_t>(count_);
        }
        if (index == kStatus) return status_;
        if (index == kError) return errors_;
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kStatus) {
            status_ &= ~value;
            return;
        }
        errors_ |= RegisterBank::kWriteProtected;
    }

    void tick(TimeNs now_ns) override { now_ns_ = now_ns; }

    void update(bool channel_a, bool channel_b, bool index,
                TimeNs now_ns) {
        time_s_ = sim::to_seconds(now_ns);
        const int state = (channel_a ? 2 : 0) | (channel_b ? 1 : 0);
        if (config_.faults.active(PeripheralFaultType::EncoderGlitch,
                                  time_s_)) {
            status_ |= kGlitch | kFault;
            last_state_ = state;
            last_edge_ns_ = now_ns;
            return;
        }
        if (have_edge_ && config_.minimum_pulse_ns > 0 &&
            now_ns - last_edge_ns_ < config_.minimum_pulse_ns) {
            status_ |= kGlitch;
            return;
        }
        if (have_edge_) {
            // Forward sequence for the B9 encoder: 00, 10, 11, 01.
            const int quadrant = quadrant_of(state);
            const int previous = quadrant_of(last_state_);
            const int delta = (quadrant - previous + 4) % 4;
            if (delta == 1) {
                ++count_;
                status_ |= kPositive;
                status_ &= ~kNegative;
            } else if (delta == 3) {
                --count_;
                status_ |= kNegative;
                status_ &= ~kPositive;
            } else if (delta == 2) {
                status_ |= kGlitch;
            }
        }
        if (index && !last_index_) status_ |= kIndex;
        last_index_ = index;
        last_state_ = state;
        last_edge_ns_ = now_ns;
        have_edge_ = true;
    }

    [[nodiscard]] std::int32_t count() const noexcept { return count_; }
    [[nodiscard]] std::uint32_t status() const noexcept { return status_; }
    [[nodiscard]] std::uint32_t errors() const noexcept { return errors_; }

private:
    [[nodiscard]] static int quadrant_of(int state) noexcept {
        switch (state) {
            case 0: return 0;
            case 2: return 1;
            case 3: return 2;
            case 1: return 3;
        }
        return 0;
    }

    QuadratureConfig config_;
    std::int32_t count_ = 0;
    int last_state_ = 0;
    bool last_index_ = false;
    bool have_edge_ = false;
    TimeNs last_edge_ns_ = 0;
    TimeNs now_ns_ = 0;
    double time_s_ = 0.0;
    std::uint32_t status_ = 0;
    std::uint32_t errors_ = 0;
};

}  // namespace controlcore::peripherals
