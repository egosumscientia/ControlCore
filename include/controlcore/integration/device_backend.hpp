#pragma once

#include "controlcore/communication/process_image.hpp"
#include "controlcore/integration/family_bench.hpp"
#include "controlcore/state/state_machine.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace controlcore::integration {

// HIL seam. The firmware/platform link commands an axis only through this
// contract. A real device or an HIL rig replaces the virtual adapter without
// touching the scan, command or protection code. No hardware adapter is
// implemented here: B24/B25 remain software-scope until B23 exists.
enum class DeviceKind : std::uint8_t { VirtualBench, HardwareInTheLoop, Real };

struct DeviceMeasurement {
    bool available = false;
    state::State state = state::State::Boot;
    double speed_rpm = 0.0;
    double current_a = 0.0;
    double position_rad = 0.0;
    double bus_voltage_v = 0.0;
    double motor_temperature_c = 0.0;
    bool protection_trip = false;
    bool protection_latched = false;
    bool family_latched = false;
    std::uint16_t fault_flags = 0;
};

class AxisDeviceBackend {
public:
    virtual ~AxisDeviceBackend() = default;

    [[nodiscard]] virtual DeviceKind kind() const = 0;
    [[nodiscard]] virtual const char* name() const = 0;
    [[nodiscard]] virtual bool available() const = 0;
    // True when the backend owns its time base (virtual plant). A real/HIL
    // device advances externally and returns false.
    [[nodiscard]] virtual bool owns_time() const = 0;

    virtual void enable() = 0;
    virtual void start_speed(double rpm) = 0;
    virtual void stop() = 0;
    virtual void reset() = 0;
    virtual void disable() = 0;

    // Fault injection is a virtual-only capability. A real backend returns
    // false instead of pretending to inject a physical fault.
    virtual bool inject_fault(const std::string& fault, bool active) = 0;

    [[nodiscard]] virtual DeviceMeasurement measure() const = 0;
    virtual void advance_ms(int milliseconds) = 0;
};

// Adapter over the existing B6-B8/B14-B16 FamilyBench. It adds no control or
// protection logic; every command and measurement is delegated.
class VirtualBenchDevice final : public AxisDeviceBackend {
public:
    explicit VirtualBenchDevice(FamilyBench& bench) : bench_(bench) {}

    [[nodiscard]] DeviceKind kind() const override {
        return DeviceKind::VirtualBench;
    }
    [[nodiscard]] const char* name() const override { return "virtual-bench"; }
    [[nodiscard]] bool available() const override { return true; }
    [[nodiscard]] bool owns_time() const override { return true; }

    void enable() override { bench_.enable(); }
    void start_speed(double rpm) override { bench_.start_speed(rpm); }
    void stop() override { bench_.stop(); }
    void reset() override { bench_.reset(); }
    void disable() override { bench_.disable(); }

    bool inject_fault(const std::string& fault, bool active) override {
        if (fault == "bus_undervoltage") {
            bench_.inject_bus_voltage(active ? 5.0 : 24.0);
        } else if (fault == "bus_overvoltage") {
            bench_.inject_bus_voltage(active ? 32.0 : 24.0);
        } else if (fault == "motor_overtemperature") {
            bench_.inject_motor_temperature(active ? 140.0 : 25.0);
        } else if (fault == "phase_loss") {
            bench_.inject_phase_loss(active ? 0 : -1);
        } else if (fault == "encoder_loss") {
            bench_.inject_encoder_loss(active);
        } else {
            return false;
        }
        return true;
    }

    [[nodiscard]] DeviceMeasurement measure() const override {
        const FamilyBenchSnapshot snapshot = bench_.snapshot();
        DeviceMeasurement result;
        result.available = true;
        result.state = snapshot.state;
        result.speed_rpm = snapshot.speed_rpm;
        result.current_a = snapshot.current_a;
        result.position_rad = snapshot.position_rad;
        result.bus_voltage_v = snapshot.bus_voltage_v;
        result.motor_temperature_c = snapshot.motor_temperature_c;
        result.protection_trip = snapshot.protection_trip;
        result.protection_latched = snapshot.protection_latched;
        result.family_latched = snapshot.family_latched;
        using namespace communication::process_image;
        if (result.protection_trip) result.fault_flags |= kFaultProtection;
        if (result.protection_latched) {
            result.fault_flags |= kFaultProtectionLatched;
        }
        if (result.family_latched) result.fault_flags |= kFaultFamily;
        if (snapshot.state == state::State::Fault) {
            result.fault_flags |= kFaultState;
        }
        return result;
    }

    void advance_ms(int milliseconds) override {
        bench_.advance_ms(milliseconds);
    }

    [[nodiscard]] FamilyBench& bench() noexcept { return bench_; }

private:
    FamilyBench& bench_;
};

}  // namespace controlcore::integration
