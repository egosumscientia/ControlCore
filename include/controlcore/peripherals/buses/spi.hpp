#pragma once

#include "controlcore/peripherals/common/device.hpp"
#include "controlcore/peripherals/common/faults.hpp"
#include "controlcore/peripherals/common/timing.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>

namespace controlcore::peripherals {

enum class SpiMode { Mode0, Mode1, Mode2, Mode3 };

struct SpiConfig {
    std::uint64_t clock_hz = 1'000'000;
    SpiMode mode = SpiMode::Mode0;
    std::size_t max_bytes = 16;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(clock_hz > 0, "SPI clock must be positive");
        require_condition(max_bytes > 0, "SPI maximum transfer must be positive");
    }
};

class SpiSlave {
public:
    virtual ~SpiSlave() = default;
    [[nodiscard]] virtual SpiMode mode() const noexcept = 0;
    [[nodiscard]] virtual bool present() const noexcept { return true; }
    virtual void select() {}
    virtual void deselect() {}
    virtual void transfer(const std::uint8_t* tx, std::uint8_t* rx,
                          std::size_t bytes) = 0;
};

// Two-byte register transport: tx[0] is address (bit 7 = read), tx[1] is the
// write value or a dummy; rx[1] returns the read value. This is a bus-level
// register interface, not a B11 protocol driver.
class RegisterSpiSlave final : public SpiSlave {
public:
    RegisterSpiSlave(SpiMode mode, std::shared_ptr<VirtualDevice> device)
        : mode_(mode), device_(std::move(device)) {
        if (!device_) throw std::invalid_argument("SPI slave needs a device");
    }

    [[nodiscard]] SpiMode mode() const noexcept override { return mode_; }

    void transfer(const std::uint8_t* tx, std::uint8_t* rx,
                  std::size_t bytes) override {
        for (std::size_t i = 0; i < bytes; ++i) rx[i] = 0;
        if (bytes < 2) return;
        const bool read = (tx[0] & 0x80u) != 0u;
        const std::uint32_t index = tx[0] & 0x7Fu;
        if (read) {
            rx[1] = static_cast<std::uint8_t>(device_->read(index) & 0xFFu);
        } else {
            device_->write(index, tx[1]);
        }
    }

private:
    SpiMode mode_;
    std::shared_ptr<VirtualDevice> device_;
};

class SpiBus {
public:
    enum Status : std::uint32_t {
        kBusy = 1u << 0,
        kModeMismatch = 1u << 1,
        kChipSelect = 1u << 2,
        kOverrun = 1u << 3,
        kNack = 1u << 4
    };

    explicit SpiBus(SpiConfig config) : config_(std::move(config)) {
        config_.validate();
    }

    void add_slave(int chip_select, std::shared_ptr<SpiSlave> slave) {
        if (slave) slaves_[chip_select] = std::move(slave);
    }

    [[nodiscard]] bool transfer(int chip_select, const std::uint8_t* tx,
                                std::uint8_t* rx, std::size_t bytes,
                                TimeNs now_ns) {
        now_ns_ = now_ns;
        if (config_.faults.active(PeripheralFaultType::SpiBusy,
                                  sim::to_seconds(now_ns)) ||
            now_ns < busy_until_ns_) {
            status_ |= kBusy;
            return false;
        }
        const auto it = slaves_.find(chip_select);
        if (it == slaves_.end() || !it->second->present()) {
            status_ |= kChipSelect;
            if (config_.faults.active(PeripheralFaultType::SpiChipSelect,
                                      sim::to_seconds(now_ns))) {
                status_ |= kChipSelect;
            }
            return false;
        }
        if (it->second->mode() != config_.mode ||
            config_.faults.active(PeripheralFaultType::SpiModeMismatch,
                                  sim::to_seconds(now_ns))) {
            status_ |= kModeMismatch;
            return false;
        }
        if (bytes == 0 || bytes > config_.max_bytes ||
            config_.faults.active(PeripheralFaultType::SpiOverrun,
                                  sim::to_seconds(now_ns))) {
            status_ |= kOverrun;
            return false;
        }
        last_duration_ns_ =
            bit_duration_ns(static_cast<std::uint64_t>(bytes) * 8u,
                            config_.clock_hz);
        busy_until_ns_ = now_ns + last_duration_ns_;
        it->second->select();
        it->second->transfer(tx, rx, bytes);
        it->second->deselect();
        return true;
    }

    void tick(TimeNs now_ns) { now_ns_ = now_ns; }

    [[nodiscard]] bool busy(TimeNs now_ns) const noexcept {
        return now_ns < busy_until_ns_;
    }
    [[nodiscard]] TimeNs last_duration_ns() const noexcept {
        return last_duration_ns_;
    }
    [[nodiscard]] std::uint32_t status() const noexcept { return status_; }
    void clear_status() noexcept { status_ = 0; }

private:
    SpiConfig config_;
    std::map<int, std::shared_ptr<SpiSlave>> slaves_;
    std::uint32_t status_ = 0;
    TimeNs busy_until_ns_ = 0;
    TimeNs last_duration_ns_ = 0;
    TimeNs now_ns_ = 0;
};

}  // namespace controlcore::peripherals
