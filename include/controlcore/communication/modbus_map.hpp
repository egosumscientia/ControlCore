#pragma once

#include "controlcore/communication/task.hpp"
#include "controlcore/drivers/modbus/modbus_rtu.hpp"
#include "controlcore/hal/hardware.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace controlcore::communication {

// Activity supervisor for the approved Modbus register profile. It treats a
// successful read as state synchronization: after a loss, the master must read
// the input registers before a command write is accepted. This is the Modbus
// expression of B19's controlled reconnection and prevents automatic
// resumption of remote commands.
class ModbusLinkMonitor {
public:
    explicit ModbusLinkMonitor(TimeNs stale_timeout_ns = 200'000'000)
        : stale_timeout_ns_(stale_timeout_ns) {
        if (stale_timeout_ns_ <= 0) {
            throw std::invalid_argument(
                "Modbus stale timeout must be positive");
        }
    }

    void read(TimeNs now_ns) {
        activity(now_ns);
        synchronized_ = true;
    }
    void write(TimeNs now_ns) { activity(now_ns); }

    void tick(TimeNs now_ns) {
        if (active_ && now_ns - last_activity_ns_ > stale_timeout_ns_) {
            active_ = false;
            synchronized_ = false;
            loss_pending_ = true;
            ++losses_;
        }
    }

    [[nodiscard]] bool take_loss_event() noexcept {
        const bool value = loss_pending_;
        loss_pending_ = false;
        return value;
    }
    [[nodiscard]] bool take_recovery_event() noexcept {
        const bool value = recovery_pending_;
        recovery_pending_ = false;
        return value;
    }

    [[nodiscard]] bool active() const noexcept { return active_; }
    [[nodiscard]] bool synchronized() const noexcept { return synchronized_; }
    [[nodiscard]] TimeNs last_activity_ns() const noexcept {
        return last_activity_ns_;
    }
    [[nodiscard]] std::uint64_t loss_count() const noexcept { return losses_; }

private:
    void activity(TimeNs now_ns) {
        if (!active_) {
            if (last_activity_ns_ != 0) recovery_pending_ = true;
            active_ = true;
        }
        last_activity_ns_ = now_ns;
    }

    TimeNs stale_timeout_ns_;
    TimeNs last_activity_ns_ = 0;
    bool active_ = false;
    bool synchronized_ = false;
    bool loss_pending_ = false;
    bool recovery_pending_ = false;
    std::uint64_t losses_ = 0;
};

// Adapter between the B11 Modbus slave and the B16/B17/B18 integration. Only
// the approved 9-input / 5-holding map is exposed. Command and reference
// writes are operational. Acceleration, deceleration and mode writes are
// rejected because they are B17 configuration parameters and cannot satisfy
// the B17 authorization and audit matrix over raw Modbus.
class ModbusRegisterAdapter final : public drivers::modbus::RegisterTable {
public:
    ModbusRegisterAdapter(CommunicationTask& communication, hal::Clock& clock,
                          TimeNs stale_timeout_ns = 200'000'000)
        : communication_(communication),
          clock_(clock),
          monitor_(stale_timeout_ns) {}

    void tick(TimeNs now_ns) {
        monitor_.tick(now_ns);
        if (monitor_.take_loss_event()) {
            communication_.transport_loss(now_ns, "modbus");
        }
        if (monitor_.take_recovery_event()) {
            communication_.transport_recovery(now_ns, "modbus");
        }
    }

    bool read_input(std::uint16_t address, std::uint16_t& value) override {
        const TimeNs now_ns = clock_.now_ns();
        monitor_.read(now_ns);
        const integration::MeasurementSnapshot& measurement =
            communication_.measurements();
        const protection::ProtectionOutput& status = communication_.status();
        switch (static_cast<drivers::modbus::controlcore_map::Input>(
            address)) {
            case drivers::modbus::controlcore_map::Input::State:
                value = static_cast<std::uint16_t>(
                    communication_.state());
                return true;
            case drivers::modbus::controlcore_map::Input::Fault:
                value = status.latched
                            ? static_cast<std::uint16_t>(status.latched_id)
                            : static_cast<std::uint16_t>(status.fault_code);
                return true;
            case drivers::modbus::controlcore_map::Input::SpeedRpm:
                value = encode(measurement.speed_rpm);
                return true;
            case drivers::modbus::controlcore_map::Input::ReferenceRpm:
                value = encode(measurement.reference_rpm);
                return true;
            case drivers::modbus::controlcore_map::Input::Current:
                value = encode(measurement.current_a * 100.0);
                return true;
            case drivers::modbus::controlcore_map::Input::Voltage:
                value = encode(measurement.bus_voltage_v * 100.0);
                return true;
            case drivers::modbus::controlcore_map::Input::Temperature:
                value = encode(measurement.motor_temperature_c * 10.0);
                return true;
            case drivers::modbus::controlcore_map::Input::Duty:
                value = encode(measurement.duty * 10000.0);
                return true;
            case drivers::modbus::controlcore_map::Input::Sequence:
                value = command_sequence_ > 0xFFFFu
                            ? 0xFFFFu
                            : static_cast<std::uint16_t>(command_sequence_);
                return true;
        }
        return false;
    }

    bool read_holding(std::uint16_t address, std::uint16_t& value) override {
        switch (static_cast<drivers::modbus::controlcore_map::Holding>(
            address)) {
            case drivers::modbus::controlcore_map::Holding::Command:
                value = command_code_;
                return true;
            case drivers::modbus::controlcore_map::Holding::ReferenceRpm:
                value = reference_register_;
                return true;
            case drivers::modbus::controlcore_map::Holding::Acceleration:
            case drivers::modbus::controlcore_map::Holding::Deceleration:
            case drivers::modbus::controlcore_map::Holding::Mode:
                value = 0;
                return true;
        }
        return false;
    }

    [[nodiscard]] bool writable_holding(std::uint16_t address) const override {
        return address == static_cast<std::uint16_t>(
                              drivers::modbus::controlcore_map::Holding::Command) ||
               address == static_cast<std::uint16_t>(
                              drivers::modbus::controlcore_map::Holding::ReferenceRpm);
    }

    bool write_holding(std::uint16_t address, std::uint16_t value) override {
        const TimeNs now_ns = clock_.now_ns();
        monitor_.write(now_ns);
        if (address == static_cast<std::uint16_t>(
                           drivers::modbus::controlcore_map::Holding::ReferenceRpm)) {
            reference_register_ = value;
            return true;
        }
        if (address != static_cast<std::uint16_t>(
                            drivers::modbus::controlcore_map::Holding::Command)) {
            return false;
        }
        command_code_ = value;
        if (value == 0) return true;
        if (value > 5) return false;
        if (!monitor_.synchronized()) return false;

        const state::CommandType type = command_type(value);
        const double reference = static_cast<double>(
            drivers::modbus::controlcore_map::decode_signed(
                reference_register_));
        const state::CommandOutcome outcome =
            communication_.submit_remote_command(type, reference,
                                                 ++command_sequence_, now_ns);
        return outcome.validated;
    }

    [[nodiscard]] const ModbusLinkMonitor& monitor() const noexcept {
        return monitor_;
    }
    [[nodiscard]] std::uint32_t command_sequence() const noexcept {
        return command_sequence_;
    }

private:
    [[nodiscard]] static std::uint16_t encode(double value) {
        if (!std::isfinite(value)) return 0;
        const double rounded = std::round(value);
        const double clamped = std::clamp(
            rounded, static_cast<double>(std::numeric_limits<std::int16_t>::min()),
            static_cast<double>(std::numeric_limits<std::int16_t>::max()));
        return drivers::modbus::controlcore_map::encode_signed(
            static_cast<std::int16_t>(clamped));
    }

    [[nodiscard]] static state::CommandType command_type(
        std::uint16_t value) {
        switch (value) {
            case 1: return state::CommandType::Enable;
            case 2: return state::CommandType::Start;
            case 3: return state::CommandType::Stop;
            case 4: return state::CommandType::Disable;
            case 5: return state::CommandType::Reset;
        }
        return state::CommandType::Stop;
    }

    CommunicationTask& communication_;
    hal::Clock& clock_;
    ModbusLinkMonitor monitor_;
    std::uint16_t command_code_ = 0;
    std::uint16_t reference_register_ = 0;
    std::uint32_t command_sequence_ = 0;
};

}  // namespace controlcore::communication
