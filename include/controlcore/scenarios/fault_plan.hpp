#pragma once

#include "controlcore/scenarios/common.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace controlcore::scenarios {

// Group scenario fault events into the schedules consumed by B8, B9 and B10.
// Each event is validated by its own mechanism; B12 only selects and orders.
[[nodiscard]] inline power::FaultSchedule power_schedule(
    const std::vector<FaultEvent>& events) {
    std::vector<power::FaultSpec> specs;
    for (const FaultEvent& event : events) {
        validate_fault_event(event);
        if (const auto* spec = std::get_if<power::FaultSpec>(&event)) {
            specs.push_back(*spec);
        }
    }
    return power::FaultSchedule(std::move(specs));
}

[[nodiscard]] inline emulation::FaultSchedule emulation_schedule(
    const std::vector<FaultEvent>& events) {
    std::vector<emulation::FaultWindow> windows;
    for (const FaultEvent& event : events) {
        validate_fault_event(event);
        if (const auto* window = std::get_if<emulation::FaultWindow>(&event)) {
            windows.push_back(*window);
        }
    }
    return emulation::FaultSchedule(std::move(windows));
}

[[nodiscard]] inline peripherals::FaultSchedule peripheral_schedule(
    const std::vector<FaultEvent>& events) {
    std::vector<peripherals::FaultWindow> windows;
    for (const FaultEvent& event : events) {
        validate_fault_event(event);
        if (const auto* window =
                std::get_if<peripherals::FaultWindow>(&event)) {
            windows.push_back(*window);
        }
    }
    return peripherals::FaultSchedule(std::move(windows));
}

struct FaultCoverageEntry {
    std::string family;
    std::string fault;
    ScenarioCategory category = ScenarioCategory::Nominal;
    std::vector<std::string> scenarios;
};

// Every fault type exposed by B8, B9 and B10. Entries without a B12 scenario
// are available through the same fault plan but are only mechanism-verified by
// the owning block's unit tests; they remain system-level coverage gaps.
[[nodiscard]] inline std::vector<FaultCoverageEntry> coverage_catalog() {
    using C = ScenarioCategory;
    return {
        {"power", "OpenSwitch", C::Electrical,
         {"electrical_open_switch_diode"}},
        {"power", "ShortedSwitch", C::Electrical,
         {"electrical_switch_short_transient"}},
        {"power", "OpenDiode", C::Electrical,
         {"electrical_open_switch_diode"}},
        {"power", "PhaseLoss", C::Electrical,
         {"electrical_phase_loss_branch_short"}},
        {"power", "BranchShort", C::Electrical,
         {"electrical_phase_loss_branch_short"}},
        {"power", "PowerLoss", C::Electrical,
         {"electrical_power_loss_persistent"}},
        {"emulation", "SensorDisconnected", C::Sensory,
         {"sensory_sensor_disconnected"}},
        {"emulation", "SensorStuck", C::Sensory,
         {"sensory_sensor_stuck_and_out_of_range"}},
        {"emulation", "SensorOutOfRange", C::Sensory,
         {"sensory_sensor_stuck_and_out_of_range"}},
        {"emulation", "SensorGainError", C::Sensory,
         {"sensory_analog_faults"}},
        {"emulation", "SensorOffsetError", C::Sensory,
         {"sensory_analog_faults"}},
        {"emulation", "SensorNoise", C::Sensory,
         {"sensory_analog_faults"}},
        {"emulation", "EncoderDisconnected", C::Sensory,
         {"sensory_encoder_disconnect"}},
        {"emulation", "EncoderStuck", C::Sensory,
         {"sensory_encoder_signal_faults"}},
        {"emulation", "EncoderLossOfA", C::Sensory,
         {"sensory_encoder_signal_faults"}},
        {"emulation", "EncoderLossOfB", C::Sensory,
         {"sensory_encoder_signal_faults"}},
        {"emulation", "EncoderIndexMissing", C::Sensory,
         {"sensory_encoder_signal_faults"}},
        {"emulation", "LoadJam", C::Mechanical,
         {"mechanical_load_jam_transient"}},
        {"emulation", "LoadLossOfLoad", C::Mechanical,
         {"mechanical_load_loss_persistent"}},
        {"emulation", "LoadStuck", C::Mechanical,
         {"sensory_load_stuck"}},
        {"emulation", "LoadOpen", C::Electrical,
         {"sensory_load_open_short"}},
        {"emulation", "LoadShort", C::Electrical,
         {"sensory_load_open_short"}},
        {"emulation", "BrakeStuckEngaged", C::Mechanical,
         {"mechanical_brake_stuck"}},
        {"emulation", "BrakeStuckReleased", C::Mechanical,
         {"sensory_brake_faults"}},
        {"emulation", "BrakeCoilOpen", C::Mechanical,
         {"sensory_brake_faults"}},
        {"emulation", "BrakeCoilShort", C::Mechanical,
         {"sensory_brake_faults"}},
        {"emulation", "ActuatorStuck", C::Mechanical,
         {"mechanical_actuator_stuck"}},
        {"emulation", "ActuatorOpen", C::Mechanical,
         {"mechanical_actuator_open"}},
        {"emulation", "ActuatorShort", C::Mechanical,
         {"mechanical_actuator_short"}},
        {"emulation", "ActuatorDegraded", C::Mechanical,
         {"mechanical_actuator_degraded"}},
        {"peripheral", "UartFraming", C::Communication,
         {"comm_uart_framing_transient"}},
        {"peripheral", "UartParity", C::Communication,
         {"comm_uart_parity_transient"}},
        {"peripheral", "UartOverrun", C::Communication,
         {"b10_uart_faults"}},
        {"peripheral", "UartDisconnected", C::Communication,
         {"comm_uart_disconnect_transient",
          "comm_uart_disconnect_persistent"}},
        {"peripheral", "UartCollision", C::Communication,
         {"b10_uart_faults"}},
        {"peripheral", "SpiBusy", C::Communication,
         {"b10_spi_faults"}},
        {"peripheral", "SpiModeMismatch", C::Communication,
         {"b10_spi_faults"}},
        {"peripheral", "SpiChipSelect", C::Communication,
         {"b10_spi_faults"}},
        {"peripheral", "SpiOverrun", C::Communication,
         {"b10_spi_faults"}},
        {"peripheral", "I2cNack", C::Communication,
         {"b10_i2c_faults"}},
        {"peripheral", "I2cBusy", C::Communication,
         {"b10_i2c_faults"}},
        {"peripheral", "I2cTimeout", C::Communication,
         {"b10_i2c_faults"}},
        {"peripheral", "GpioStuckHigh", C::Sensory,
         {"b10_gpio_faults"}},
        {"peripheral", "GpioStuckLow", C::Sensory,
         {"b10_gpio_faults"}},
        {"peripheral", "GpioShort", C::Sensory,
         {"b10_gpio_faults"}},
        {"peripheral", "AdcOverrange", C::Sensory,
         {"b10_adc_faults"}},
        {"peripheral", "AdcOverrun", C::Sensory,
         {"b10_adc_faults"}},
        {"peripheral", "PwmFault", C::Electrical,
         {"b10_pwm_fault"}},
        {"peripheral", "EncoderGlitch", C::Sensory,
         {"b10_encoder_glitch"}},
        {"peripheral", "WatchdogTimeout", C::Sensory,
         {"b10_watchdog_timeout"}},
    };
}

struct CoverageSummary {
    std::size_t total = 0;
    std::size_t with_scenario = 0;
    std::size_t mechanism_only = 0;
    std::size_t by_category[7] = {};
};

[[nodiscard]] inline CoverageSummary coverage_summary() {
    CoverageSummary summary;
    for (const FaultCoverageEntry& entry : coverage_catalog()) {
        ++summary.total;
        if (entry.scenarios.empty()) {
            ++summary.mechanism_only;
        } else {
            ++summary.with_scenario;
        }
        ++summary.by_category[static_cast<std::size_t>(entry.category)];
    }
    return summary;
}

}  // namespace controlcore::scenarios
