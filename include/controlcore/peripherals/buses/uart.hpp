#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"
#include "controlcore/peripherals/common/timing.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <stdexcept>
#include <utility>

namespace controlcore::peripherals {

enum class UartParity { None, Even, Odd };

struct UartConfig {
    std::uint64_t baud_rate = 115'200;
    int data_bits = 8;
    UartParity parity = UartParity::None;
    int stop_bits = 1;
    int tx_fifo = 8;
    int rx_fifo = 8;
    bool half_duplex = false;       // RS-485 style
    TimeNs turnaround_ns = 0;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(baud_rate > 0, "UART baud rate must be positive");
        (void)uart_frame_bits(data_bits, parity != UartParity::None,
                              stop_bits);
        require_condition(tx_fifo >= 1 && rx_fifo >= 1,
                          "UART FIFO depth must be positive");
        require_nonnegative(turnaround_ns, "UART turnaround");
    }

    [[nodiscard]] int frame_bits() const {
        return uart_frame_bits(data_bits, parity != UartParity::None,
                               stop_bits);
    }

    [[nodiscard]] TimeNs frame_ns() const {
        return bit_duration_ns(static_cast<std::uint64_t>(frame_bits()),
                               baud_rate);
    }
};

class UartEndpoint final : public VirtualDevice {
public:
    enum Register : std::uint32_t { kData = 0, kStatus = 1, kControl = 2,
                                    kError = 3 };
    enum Status : std::uint32_t {
        kTxFull = 1u << 0,
        kRxEmpty = 1u << 1,
        kTxOverrun = 1u << 2,
        kRxOverrun = 1u << 3,
        kFraming = 1u << 4,
        kParity = 1u << 5,
        kDisconnected = 1u << 6,
        kCollision = 1u << 7,
        kTxBlocked = 1u << 8,
        kTxBusy = 1u << 9
    };

    explicit UartEndpoint(UartConfig config)
        : config_(std::move(config)) {
        config_.validate();
        frame_ns_ = config_.frame_ns();
        control_ = 1u;  // enabled
    }

    void connect(UartEndpoint& peer) noexcept { peer_ = &peer; }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        if (index == kData) {
            if (rx_.empty()) {
                status_ |= kRxEmpty;
                return 0;
            }
            const std::uint8_t value = rx_.front();
            rx_.pop_front();
            return value;
        }
        if (index == kStatus) return status_value();
        if (index == kControl) return control_;
        if (index == kError) return errors_;
        errors_ |= RegisterBank::kUnmapped;
        return 0;
    }

    void write(std::uint32_t index, std::uint32_t value) override {
        if (index == kData) {
            if (!(control_ & 0x1u)) {
                status_ |= kTxBlocked;
                return;
            }
            if (config_.half_duplex && !(control_ & 0x2u)) {
                status_ |= kTxBlocked;
                return;
            }
            if (static_cast<int>(tx_.size()) >= config_.tx_fifo) {
                status_ |= kTxOverrun;
                return;
            }
            const TimeNs start =
                std::max(now_ns_, next_tx_free_ns_ + config_.turnaround_ns);
            const TimeNs complete = start + frame_ns_;
            tx_.push_back({static_cast<std::uint8_t>(value & 0xFFu), start,
                           complete});
            next_tx_free_ns_ = complete;
            return;
        }
        if (index == kStatus) {
            status_ &= ~value;
            return;
        }
        if (index == kControl) {
            control_ = value & 0x3u;
            return;
        }
        if (index == kError) {
            errors_ &= ~value;
            return;
        }
        errors_ |= RegisterBank::kWriteProtected;
    }

    void tick(TimeNs now_ns) override {
        now_ns_ = now_ns;
        time_s_ = sim::to_seconds(now_ns);
        if (peer_ == nullptr) {
            status_ |= kDisconnected;
            return;
        }
        if (config_.half_duplex) {
            if ((status_ & kCollision) != 0u) tx_.clear();
            if (!tx_.empty() && peer_->has_pending_tx() &&
                driver_enabled() && peer_->driver_enabled()) {
                status_ |= kCollision;
                peer_->status_ |= kCollision;
                tx_.clear();
                peer_->tx_.clear();
                return;
            }
            if (!tx_.empty() && !driver_enabled()) {
                status_ |= kTxBlocked;
                return;
            }
        }
        while (!tx_.empty() && tx_.front().complete <= now_ns_) {
            const Frame frame = tx_.front();
            tx_.pop_front();
            deliver(frame);
        }
    }

    void set_driver_enable(bool enabled) {
        if (enabled) {
            control_ |= 0x2u;
        } else {
            control_ &= ~0x2u;
        }
    }

    [[nodiscard]] bool driver_enabled() const noexcept {
        return (control_ & 0x2u) != 0u;
    }

    [[nodiscard]] bool has_pending_tx() const noexcept { return !tx_.empty(); }
    [[nodiscard]] std::size_t rx_available() const noexcept {
        return rx_.size();
    }
    [[nodiscard]] std::uint32_t status() const noexcept {
        return status_value();
    }
    [[nodiscard]] std::uint32_t errors() const noexcept { return errors_; }
    [[nodiscard]] const UartConfig& parameters() const noexcept {
        return config_;
    }

private:
    struct Frame {
        std::uint8_t value = 0;
        TimeNs start = 0;
        TimeNs complete = 0;
    };

    [[nodiscard]] std::uint32_t status_value() const noexcept {
        std::uint32_t value = status_;
        if (static_cast<int>(tx_.size()) >= config_.tx_fifo) value |= kTxFull;
        if (rx_.empty()) value |= kRxEmpty;
        if (!tx_.empty()) value |= kTxBusy;
        return value;
    }

    void deliver(const Frame& frame) {
        const double completion_s = sim::to_seconds(frame.complete);
        const bool disconnected =
            config_.faults.active(PeripheralFaultType::UartDisconnected,
                                  completion_s) ||
            peer_->config_.faults.active(
                PeripheralFaultType::UartDisconnected, completion_s);
        if (disconnected) {
            peer_->status_ |= kDisconnected;
            return;
        }
        if (config_.faults.active(PeripheralFaultType::UartFraming,
                                  completion_s)) {
            peer_->status_ |= kFraming;
            return;
        }
        std::uint8_t value = frame.value;
        if (config_.faults.active(PeripheralFaultType::UartParity,
                                  completion_s)) {
            peer_->status_ |= kParity;
            value ^= 0x01u;
        }
        if (static_cast<int>(peer_->rx_.size()) >= peer_->config_.rx_fifo) {
            peer_->status_ |= kRxOverrun;
            return;
        }
        peer_->rx_.push_back(value);
    }

    UartConfig config_;
    UartEndpoint* peer_ = nullptr;
    std::deque<Frame> tx_;
    std::deque<std::uint8_t> rx_;
    std::uint32_t control_ = 1;
    std::uint32_t status_ = 0;
    std::uint32_t errors_ = 0;
    TimeNs frame_ns_ = 1;
    TimeNs now_ns_ = 0;
    TimeNs next_tx_free_ns_ = 0;
    double time_s_ = 0.0;
};

// Point-to-point UART or half-duplex RS-485 link. Both endpoints must use the
// same frame format; mismatches are rejected rather than silently corrupted.
class UartLink {
public:
    UartLink(UartConfig a, UartConfig b)
        : a_(std::move(a)), b_(std::move(b)) {
        if (a_.parameters().baud_rate != b_.parameters().baud_rate ||
            a_.parameters().data_bits != b_.parameters().data_bits ||
            a_.parameters().parity != b_.parameters().parity ||
            a_.parameters().stop_bits != b_.parameters().stop_bits ||
            a_.parameters().half_duplex != b_.parameters().half_duplex) {
            throw std::invalid_argument("UART endpoints have different formats");
        }
        a_.connect(b_);
        b_.connect(a_);
    }

    void tick(TimeNs now_ns) {
        a_.tick(now_ns);
        b_.tick(now_ns);
    }

    [[nodiscard]] UartEndpoint& a() noexcept { return a_; }
    [[nodiscard]] UartEndpoint& b() noexcept { return b_; }

private:
    UartEndpoint a_;
    UartEndpoint b_;
};

}  // namespace controlcore::peripherals
