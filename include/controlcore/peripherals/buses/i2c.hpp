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

struct I2cConfig {
    std::uint64_t clock_hz = 100'000;
    TimeNs timeout_ns = 1'000'000;
    FaultSchedule faults;
    ParameterMetadata metadata;

    void validate() const {
        require_condition(clock_hz > 0, "I2C clock must be positive");
        require_condition(timeout_ns > 0, "I2C timeout must be positive");
    }
};

class I2cSlave {
public:
    virtual ~I2cSlave() = default;
    [[nodiscard]] virtual std::uint8_t address() const noexcept = 0;
    virtual bool on_address(bool read) = 0;
    virtual bool on_write(std::uint8_t value) = 0;
    virtual std::uint8_t on_read() = 0;
    virtual void on_stop() {}
};

// Register-pointer device: a write transaction sets the pointer with the first
// data byte and writes subsequent bytes; a read transaction reads at the
// pointer and auto-increments. Bus-level interface, not a B11 driver.
class RegisterI2cSlave final : public I2cSlave {
public:
    RegisterI2cSlave(std::uint8_t address,
                     std::shared_ptr<VirtualDevice> device)
        : address_(address), device_(std::move(device)) {
        if (!device_) throw std::invalid_argument("I2C slave needs a device");
    }

    [[nodiscard]] std::uint8_t address() const noexcept override {
        return address_;
    }

    bool on_address(bool read) override {
        read_phase_ = read;
        first_write_ = !read;
        return true;
    }

    bool on_write(std::uint8_t value) override {
        if (first_write_) {
            pointer_ = value;
            first_write_ = false;
        } else {
            device_->write(pointer_, value);
            ++pointer_;
        }
        return true;
    }

    std::uint8_t on_read() override {
        const std::uint8_t value =
            static_cast<std::uint8_t>(device_->read(pointer_) & 0xFFu);
        ++pointer_;
        return value;
    }

    void on_stop() override {
        read_phase_ = false;
        first_write_ = false;
    }

private:
    std::uint8_t address_;
    std::shared_ptr<VirtualDevice> device_;
    std::uint32_t pointer_ = 0;
    bool read_phase_ = false;
    bool first_write_ = false;
};

class I2cBus {
public:
    enum Status : std::uint32_t {
        kBusy = 1u << 0,
        kNack = 1u << 1,
        kTimeout = 1u << 2,
        kAddressNotFound = 1u << 3
    };

    explicit I2cBus(I2cConfig config) : config_(std::move(config)) {
        config_.validate();
    }

    void add_slave(std::shared_ptr<I2cSlave> slave) {
        if (slave) slaves_[slave->address()] = std::move(slave);
    }

    [[nodiscard]] bool write(std::uint8_t address, const std::uint8_t* data,
                             std::size_t bytes, TimeNs now_ns) {
        if (!begin(address, false, now_ns)) return false;
        for (std::size_t i = 0; i < bytes; ++i) {
            if (!slaves_[address]->on_write(data[i])) {
                status_ |= kNack;
                end_transaction(address, bytes, now_ns);
                return false;
            }
        }
        end_transaction(address, bytes, now_ns);
        return true;
    }

    [[nodiscard]] bool read(std::uint8_t address, std::uint8_t* data,
                            std::size_t bytes, TimeNs now_ns) {
        if (!begin(address, true, now_ns)) return false;
        for (std::size_t i = 0; i < bytes; ++i) {
            data[i] = slaves_[address]->on_read();
        }
        end_transaction(address, bytes, now_ns);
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
    [[nodiscard]] bool begin(std::uint8_t address, bool read,
                             TimeNs now_ns) {
        now_ns_ = now_ns;
        if (now_ns < busy_until_ns_) {
            status_ |= kBusy;
            return false;
        }
        if (config_.faults.active(PeripheralFaultType::I2cBusy,
                                  sim::to_seconds(now_ns))) {
            status_ |= kBusy;
            return false;
        }
        if (config_.faults.active(PeripheralFaultType::I2cTimeout,
                                  sim::to_seconds(now_ns))) {
            status_ |= kTimeout;
            return false;
        }
        const auto it = slaves_.find(address);
        if (it == slaves_.end()) {
            status_ |= kAddressNotFound;
            return false;
        }
        if (!it->second->on_address(read)) {
            status_ |= kNack;
            return false;
        }
        if (config_.faults.active(PeripheralFaultType::I2cNack,
                                  sim::to_seconds(now_ns))) {
            status_ |= kNack;
            it->second->on_stop();
            return false;
        }
        return true;
    }

    void end_transaction(std::uint8_t address, std::size_t bytes,
                         TimeNs now_ns) {
        slaves_[address]->on_stop();
        last_duration_ns_ = bit_duration_ns(
            static_cast<std::uint64_t>(1 + bytes) * 9u, config_.clock_hz);
        busy_until_ns_ = now_ns + last_duration_ns_;
    }

    I2cConfig config_;
    std::map<std::uint8_t, std::shared_ptr<I2cSlave>> slaves_;
    std::uint32_t status_ = 0;
    TimeNs busy_until_ns_ = 0;
    TimeNs last_duration_ns_ = 0;
    TimeNs now_ns_ = 0;
};

}  // namespace controlcore::peripherals
