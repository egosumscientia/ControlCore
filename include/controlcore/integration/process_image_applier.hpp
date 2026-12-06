#pragma once

#include "controlcore/communication/process_image.hpp"

#include <algorithm>
#include <cstdint>

namespace controlcore::integration {

// The single mapping from the process-image command word to device commands.
// The virtual platform and the firmware/HIL link both use this rule; neither
// re-implements the edge semantics. Commands are applied on a rising edge so a
// stale enable/start word cannot re-trigger a stopped axis.
template <class Device>
class ProcessImageApplier {
public:
    void apply(std::uint16_t command_word, std::uint16_t speed_word,
               Device& device) {
        using namespace communication::process_image;
        const bool enable = (command_word & kCommandEnable) != 0;
        const bool start = (command_word & kCommandStart) != 0;
        const bool stop = (command_word & kCommandStop) != 0;
        const bool reset = (command_word & kCommandReset) != 0;

        if (reset && !reset_previous_) device.reset();
        if (stop && !stop_previous_) device.stop();
        if (enable && !enable_previous_) device.enable();
        if (start && !start_previous_) {
            const bool negative = (speed_word & 0x8000u) != 0;
            const double magnitude =
                static_cast<double>(speed_word & 0x7FFFu) / 10.0;
            device.start_speed(negative ? -magnitude : magnitude);
        }
        reset_previous_ = reset;
        stop_previous_ = stop;
        enable_previous_ = enable;
        start_previous_ = start;
    }

    void reset_edges() noexcept {
        reset_previous_ = false;
        stop_previous_ = false;
        enable_previous_ = false;
        start_previous_ = false;
    }

private:
    bool enable_previous_ = false;
    bool start_previous_ = false;
    bool stop_previous_ = false;
    bool reset_previous_ = false;
};

}  // namespace controlcore::integration
