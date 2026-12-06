#pragma once

#include "parameters.hpp"

#include <cstdint>
#include <stdexcept>

namespace controlcore::peripherals {

// Integer nanosecond duration of a number of bits at a bus clock. Rounding up
// avoids reporting a completion earlier than the physical frame.
[[nodiscard]] inline TimeNs bit_duration_ns(std::uint64_t bits,
                                             std::uint64_t clock_hz) {
    if (clock_hz == 0) {
        throw std::invalid_argument("bus clock must be positive");
    }
    const std::uint64_t nanoseconds =
        (bits * 1'000'000'000ULL + clock_hz - 1) / clock_hz;
    return static_cast<TimeNs>(nanoseconds);
}

[[nodiscard]] inline int uart_frame_bits(int data_bits, bool parity,
                                         int stop_bits) {
    if (data_bits < 5 || data_bits > 9) {
        throw std::invalid_argument("UART data bits must be 5..9");
    }
    if (stop_bits < 1 || stop_bits > 2) {
        throw std::invalid_argument("UART stop bits must be 1 or 2");
    }
    return 1 + data_bits + (parity ? 1 : 0) + stop_bits;
}

}  // namespace controlcore::peripherals
