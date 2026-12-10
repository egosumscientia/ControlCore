#pragma once

#include "controlcore/config/storage.hpp"
#include "controlcore/firmware/services.hpp"
#include "controlcore/hal/hardware.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::firmware {

// Host-side implementations of the same HAL/service contracts used by the
// ESP32-S3 adapter. They exist to execute the portable firmware byte-for-byte
// on the development host and to inject faults deterministically. They are not
// a hardware emulation of the target and make no timing claim.

class HostClock final : public hal::Clock {
public:
    explicit HostClock(hal::TimeNs start_ns = 0) : now_ns_(start_ns) {}
    [[nodiscard]] hal::TimeNs now_ns() const override { return now_ns_; }
    void advance(hal::TimeNs delta_ns) {
        if (delta_ns < 0) throw std::invalid_argument("negative clock step");
        now_ns_ += delta_ns;
    }
    void set(hal::TimeNs now_ns) { now_ns_ = now_ns; }

private:
    hal::TimeNs now_ns_;
};

class HostAnalogInput final : public hal::AnalogInput {
public:
    struct Channel {
        double voltage = 0.0;
        bool valid = true;
        bool fail_start = false;
        bool fail_read = false;
        bool out_of_range = false;
    };

    explicit HostAnalogInput(std::size_t channels = 8)
        : channels_(channels), conversions_(channels, 0) {}

    Channel& channel(int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= channels_.size()) {
            throw std::out_of_range("analog channel");
        }
        return channels_[static_cast<std::size_t>(index)];
    }

    hal::DriverError start_conversion(int channel_index) override {
        Channel& channel = this->channel(channel_index);
        ++conversions_[conversions_index(channel_index)];
        return channel.fail_start ? hal::DriverError::IoError
                                  : hal::DriverError::None;
    }

    hal::DriverError read(int channel_index, hal::AnalogSample& sample) override {
        const Channel& channel = this->channel(channel_index);
        sample = hal::AnalogSample{};
        if (channel.fail_read) return hal::DriverError::IoError;
        sample.voltage = channel.voltage;
        const double normalized = channel.voltage / 5.0;
        sample.raw = static_cast<std::uint32_t>(
            std::clamp(normalized, 0.0, 1.0) * 65535.0);
        sample.out_of_range = channel.out_of_range;
        sample.saturated = channel.out_of_range;
        sample.valid = channel.valid && !channel.out_of_range;
        if (!channel.valid) return hal::DriverError::NotReady;
        return channel.out_of_range ? hal::DriverError::OutOfRange
                                    : hal::DriverError::None;
    }

    [[nodiscard]] std::uint64_t conversions(int channel_index) const {
        return conversions_[conversions_index(channel_index)];
    }

private:
    static std::size_t conversions_index(int channel_index) {
        if (channel_index < 0) {
            throw std::out_of_range("analog channel");
        }
        return static_cast<std::size_t>(channel_index);
    }

    std::vector<Channel> channels_;
    std::vector<std::uint64_t> conversions_;
};

class HostEncoderInput final : public hal::EncoderInput {
public:
    hal::EncoderSample sample;
    hal::DriverError error = hal::DriverError::None;

    hal::DriverError read(hal::EncoderSample& out) override {
        out = sample;
        if (error != hal::DriverError::None) out.valid = false;
        return error;
    }
};

class HostPhaseVoltage final : public hal::PhaseVoltageInput {
public:
    hal::PhaseVoltageSample sample;
    hal::DriverError error = hal::DriverError::None;

    hal::DriverError read(hal::PhaseVoltageSample& out) override {
        out = sample;
        if (error != hal::DriverError::None) out.valid = false;
        return error;
    }
};

class HostPwmOutput final : public drivers::PwmOutput {
public:
    hal::DriverError set_duty_permille(std::uint16_t duty) override {
        if (error != hal::DriverError::None) return error;
        duty_ = duty;
        return hal::DriverError::None;
    }
    hal::DriverError set_enabled(bool enabled) override {
        if (error != hal::DriverError::None) return error;
        enabled_ = enabled;
        return hal::DriverError::None;
    }
    [[nodiscard]] hal::DriverError status() const override { return error; }
    [[nodiscard]] std::uint16_t duty() const noexcept { return duty_; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    hal::DriverError error = hal::DriverError::None;

private:
    std::uint16_t duty_ = 0;
    bool enabled_ = false;
};

class HostDigitalLine final : public drivers::DigitalLine {
public:
    explicit HostDigitalLine(bool active_high = true)
        : active_high_(active_high) {}

    hal::DriverError write(bool high) override {
        if (error != hal::DriverError::None) return error;
        level_ = high;
        ++writes_;
        return hal::DriverError::None;
    }
    // HAL lines exchange raw electrical levels. `active()` is a convenience
    // for tests and profile-aware callers only.
    hal::DriverError read(bool& high) override {
        if (error != hal::DriverError::None) return error;
        high = level_;
        return hal::DriverError::None;
    }
    [[nodiscard]] bool level() const noexcept { return level_; }
    [[nodiscard]] bool active() const noexcept {
        return level_ == active_high_;
    }
    [[nodiscard]] std::uint64_t writes() const noexcept { return writes_; }
    hal::DriverError error = hal::DriverError::None;

private:
    bool active_high_;
    bool level_ = false;
    std::uint64_t writes_ = 0;
};

class HostActuation final : public hal::Actuation {
public:
    HostActuation() = default;
    drivers::PwmOutput& pwm() override { return pwm_output_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }
    drivers::DigitalLine* direction_line() override { return &direction_; }
    [[nodiscard]] HostPwmOutput& pwm_output() noexcept { return pwm_output_; }
    [[nodiscard]] HostDigitalLine& enable() noexcept { return enable_; }
    [[nodiscard]] HostDigitalLine& fault() noexcept { return fault_; }
    [[nodiscard]] HostDigitalLine& direction() noexcept { return direction_; }

private:
    HostPwmOutput pwm_output_;
    HostDigitalLine enable_{true};
    HostDigitalLine fault_{true};
    HostDigitalLine direction_{true};
};

class HostByteChannel final : public drivers::ByteChannel {
public:
    hal::DriverError write_byte(std::uint8_t value) override {
        if (injected_error != hal::DriverError::None) return injected_error;
        if (tx_.size() >= 4096) return hal::DriverError::Busy;
        tx_.push_back(value);
        return hal::DriverError::None;
    }
    hal::DriverError read_byte(std::uint8_t& value) override {
        if (injected_error != hal::DriverError::None) return injected_error;
        if (rx_.empty()) return hal::DriverError::NotReady;
        value = rx_.front();
        rx_.erase(rx_.begin());
        return hal::DriverError::None;
    }
    [[nodiscard]] bool tx_idle() const override { return true; }
    [[nodiscard]] hal::DriverError error() const override {
        return injected_error;
    }
    void clear_error() override { injected_error = hal::DriverError::None; }
    void push_rx(std::uint8_t value) { rx_.push_back(value); }
    [[nodiscard]] const std::vector<std::uint8_t>& tx() const noexcept {
        return tx_;
    }
    hal::DriverError injected_error = hal::DriverError::None;

private:
    std::vector<std::uint8_t> tx_;
    std::vector<std::uint8_t> rx_;
};

class HostRegisterBus final : public drivers::RegisterBus {
public:
    HostRegisterBus() = default;
    hal::DriverError read(std::uint8_t address, std::uint8_t reg,
                          std::uint8_t& value) override {
        (void)address;
        if (error != hal::DriverError::None) return error;
        value = memory_[reg];
        return hal::DriverError::None;
    }
    hal::DriverError write(std::uint8_t address, std::uint8_t reg,
                           std::uint8_t value) override {
        (void)address;
        if (error != hal::DriverError::None) return error;
        memory_[reg] = value;
        return hal::DriverError::None;
    }
    hal::DriverError error = hal::DriverError::None;

private:
    std::array<std::uint8_t, 256> memory_{};
};

class HostCommunication final : public hal::Communication {
public:
    drivers::ByteChannel& byte_channel() override { return byte_channel_; }
    drivers::RegisterBus& register_bus() override { return register_bus_; }
    [[nodiscard]] HostByteChannel& bytes() noexcept { return byte_channel_; }
    [[nodiscard]] HostRegisterBus& registers() noexcept { return register_bus_; }

private:
    HostByteChannel byte_channel_;
    HostRegisterBus register_bus_;
};

class HostWatchdog final : public WatchdogTimer {
public:
    explicit HostWatchdog(std::uint32_t timeout_ms = 50)
        : timeout_ms_(timeout_ms) {}
    void kick() override {
        ++kicks_;
        if (expire_on_kick) expired_ = true;
    }
    [[nodiscard]] bool expired() const override { return expired_; }
    [[nodiscard]] std::uint32_t timeout_ms() const override {
        return timeout_ms_;
    }
    [[nodiscard]] std::uint64_t kicks() const noexcept { return kicks_; }
    bool expired_ = false;
    bool expire_on_kick = false;

private:
    std::uint32_t timeout_ms_;
    std::uint64_t kicks_ = 0;
};

class HostNetwork final : public NetworkPort {
public:
    [[nodiscard]] bool link_up() const override { return link_up_; }
    [[nodiscard]] bool peer_alive() const override { return peer_alive_; }
    DriverError send(const std::uint8_t* data, std::size_t size) override {
        (void)data;
        if (!link_up_ || !peer_alive_) return DriverError::IoError;
        sent_ += size;
        return DriverError::None;
    }
    DriverError receive(std::uint8_t* data, std::size_t capacity,
                        std::size_t& received) override {
        (void)data;
        (void)capacity;
        received = 0;
        if (!link_up_ || !peer_alive_) return DriverError::NotReady;
        return DriverError::None;
    }
    bool link_up_ = true;
    bool peer_alive_ = true;
    std::uint64_t sent_ = 0;
};

}  // namespace controlcore::firmware
