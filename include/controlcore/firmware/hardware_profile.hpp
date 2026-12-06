#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::firmware {

// Parametric hardware assignment. Nothing in the portable firmware hard-codes
// an ESP32-S3 pin, channel or bus address: the board profile is validated once
// at boot and passed to the platform adapters. The values below are defaults
// for the B22 reference wiring, not approved electrical documentation.
struct DigitalAssignment {
    int gpio = -1;
    bool active_high = true;

    [[nodiscard]] bool assigned() const noexcept { return gpio >= 0; }
};

struct AnalogAssignment {
    int channel = -1;
    double gain = 1.0;
    double offset = 0.0;
    double minimum_voltage = 0.0;
    double maximum_voltage = 5.0;

    [[nodiscard]] bool assigned() const noexcept { return channel >= 0; }
};

struct PwmAssignment {
    int gpio = -1;
    std::uint32_t frequency_hz = 20'000;
    std::uint16_t resolution_bits = 12;

    [[nodiscard]] bool assigned() const noexcept { return gpio >= 0; }
};

struct EncoderAssignment {
    int pin_a = -1;
    int pin_b = -1;
    int pin_index = -1;
    std::int32_t counts_per_revolution = 4096;

    [[nodiscard]] bool assigned() const noexcept {
        return pin_a >= 0 && pin_b >= 0;
    }
};

struct BusAssignment {
    int controller = -1;  // UART/SPI/I2C peripheral index
    std::uint32_t clock_hz = 0;
    int pin_a = -1;
    int pin_b = -1;
    int pin_c = -1;
    int pin_d = -1;

    [[nodiscard]] bool assigned() const noexcept { return controller >= 0; }
};

struct EthernetAssignment {
    int phy_reset_gpio = -1;
    int mdc_gpio = -1;
    int mdio_gpio = -1;
    std::uint8_t phy_address = 0;
    bool rmii_clock_output = true;

    [[nodiscard]] bool assigned() const noexcept {
        return mdc_gpio >= 0 && mdio_gpio >= 0;
    }
};

// `variant` of the board profile: the same portable firmware may run on the
// ESP32-S3 axis controller, the S7-1200 G2 PLC or the hybrid pair. PLC
// profiles carry no GPIO wiring and declare their buses through the PLC
// process image instead.
enum class BoardKind : std::uint8_t { Esp32S3, PlcS7_1200G2, HybridPair };

struct HardwareProfile {
    std::string name;
    BoardKind kind = BoardKind::Esp32S3;
    DigitalAssignment gate_enable;
    DigitalAssignment fault_input;
    DigitalAssignment watchdog_kick;
    DigitalAssignment brake_release;
    DigitalAssignment direction;
    PwmAssignment pwm;
    AnalogAssignment bus_voltage;
    AnalogAssignment phase_current;
    AnalogAssignment motor_temperature;
    EncoderAssignment encoder;
    BusAssignment uart;
    BusAssignment spi;
    BusAssignment i2c;
    EthernetAssignment ethernet;
    std::uint32_t scan_period_ns = 1'000'000;
    std::uint32_t watchdog_timeout_ns = 50'000'000;

    [[nodiscard]] bool has_gpio_control() const noexcept {
        return kind == BoardKind::Esp32S3;
    }

    void validate() const {
        if (name.empty()) {
            throw std::invalid_argument("hardware profile requires a name");
        }
        if (scan_period_ns == 0) {
            throw std::invalid_argument(
                "hardware profile requires a positive scan period");
        }
        if (watchdog_timeout_ns <= scan_period_ns) {
            throw std::invalid_argument(
                "watchdog timeout must exceed the scan period");
        }
        if (kind == BoardKind::PlcS7_1200G2) return;
        if (!gate_enable.assigned()) {
            throw std::invalid_argument(
                "gate enable line is required for a hardware axis");
        }
        if (!fault_input.assigned()) {
            throw std::invalid_argument(
                "fault input line is required for a hardware axis");
        }
        if (!direction.assigned()) {
            throw std::invalid_argument(
                "direction line is required for a single-bridge axis");
        }
        if (!pwm.assigned()) {
            throw std::invalid_argument("PWM output is required for a hardware axis");
        }
        if (pwm.frequency_hz < 1'000 || pwm.resolution_bits < 8 ||
            pwm.resolution_bits > 16) {
            throw std::invalid_argument("invalid PWM profile");
        }
        if (!bus_voltage.assigned() || !phase_current.assigned()) {
            throw std::invalid_argument(
                "bus voltage and phase current channels are required");
        }
        if (bus_voltage.maximum_voltage <= bus_voltage.minimum_voltage ||
            phase_current.maximum_voltage <= phase_current.minimum_voltage) {
            throw std::invalid_argument("invalid analog channel range");
        }
        if (bus_voltage.gain == 0.0 || phase_current.gain == 0.0) {
            throw std::invalid_argument("analog gain must not be zero");
        }
        if (!encoder.assigned() || encoder.counts_per_revolution <= 0) {
            throw std::invalid_argument("invalid encoder profile");
        }
        if (!uart.assigned()) {
            throw std::invalid_argument("UART/RS-485 bus is required");
        }
        const auto duplicate = [](int a, int b) {
            return a >= 0 && b >= 0 && a == b;
        };
        if (duplicate(gate_enable.gpio, fault_input.gpio) ||
            duplicate(gate_enable.gpio, pwm.gpio) ||
            duplicate(fault_input.gpio, pwm.gpio)) {
            throw std::invalid_argument("hardware profile assigns a pin twice");
        }
        if (kind == BoardKind::HybridPair && !ethernet.assigned()) {
            throw std::invalid_argument(
                "hybrid pair requires the Ethernet supervision link");
        }
    }
};

// B22 reference profiles. Pin numbers are parameterizable defaults and must
// be confirmed against the board schematic before any physical use.
inline HardwareProfile esp32s3_reference_profile() {
    HardwareProfile profile;
    profile.name = "esp32s3-vnh5019-axis";
    profile.kind = BoardKind::Esp32S3;
    profile.gate_enable = {4, true};
    profile.fault_input = {5, false};
    profile.watchdog_kick = {6, true};
    profile.brake_release = {7, true};
    profile.direction = {13, true};
    profile.pwm = {12, 20'000, 12};
    // Gains convert the conditioned ADC voltage to engineering units.
    profile.bus_voltage = {0, 25.1, 0.0, 0.0, 130.0};
    profile.phase_current = {1, 0.5, 0.0, 0.0, 2.5};
    profile.motor_temperature = {2, 20.0, -20.0, -20.0, 80.0};
    profile.encoder = {15, 16, 17, 4096};
    profile.uart = {1, 115'200, 18, 19, -1, -1};
    // ESP32-S3 has no GPIO 22-25.
    profile.spi = {2, 10'000'000, 21, 47, 48, 14};
    profile.i2c = {0, 400'000, 8, 9, -1, -1};
    // W5500 has no dedicated reset in the reference wiring (POR + SPI reset);
    // MDC/MDIO are retained only to satisfy the generic Ethernet assignment.
    profile.ethernet = {-1, 44, 45, 1, true};
    profile.scan_period_ns = 1'000'000;
    profile.watchdog_timeout_ns = 50'000'000;
    return profile;
}

inline HardwareProfile plc_reference_profile() {
    HardwareProfile profile;
    profile.name = "s7-1200-g2-plc";
    profile.kind = BoardKind::PlcS7_1200G2;
    profile.scan_period_ns = 10'000'000;
    profile.watchdog_timeout_ns = 200'000'000;
    return profile;
}

inline HardwareProfile hybrid_reference_profile() {
    HardwareProfile profile = esp32s3_reference_profile();
    profile.name = "hybrid-plc-esp32s3";
    profile.kind = BoardKind::HybridPair;
    profile.scan_period_ns = 1'000'000;
    profile.watchdog_timeout_ns = 200'000'000;
    return profile;
}

}  // namespace controlcore::firmware
