#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <cstdint>

namespace controlcore::hal {

// L1 hardware abstraction. It reuses the simulation-independent driver
// contracts already used by B11 and adds only acquisition, timing and the
// aggregate context required by the L2 core. No simulator header is included.
using DriverError = drivers::DriverError;
using TimeNs = std::int64_t;

class Clock {
public:
    virtual ~Clock() = default;
    [[nodiscard]] virtual TimeNs now_ns() const = 0;
};

struct AnalogSample {
    std::uint32_t raw = 0;
    double voltage = 0.0;
    bool valid = false;
    bool saturated = false;
    bool out_of_range = false;
};

struct EncoderSample {
    std::int32_t count = 0;
    std::int32_t delta = 0;
    int direction = 0;
    bool index = false;
    bool valid = false;
};

class AnalogInput {
public:
    virtual ~AnalogInput() = default;
    virtual DriverError start_conversion(int channel) = 0;
    virtual DriverError read(int channel, AnalogSample& sample) = 0;
};

// Optional three-phase terminal-voltage acquisition. The voltages are the
// phase-to-neutral (or virtual-neutral) values used by the sensorless BLDC
// zero-crossing detector. A board without this front end leaves the context
// pointer null; the consumer must then declare the estimate unavailable.
struct PhaseVoltageSample {
    double voltage[3] = {0.0, 0.0, 0.0};
    bool valid = false;
};

class PhaseVoltageInput {
public:
    virtual ~PhaseVoltageInput() = default;
    virtual DriverError read(PhaseVoltageSample& sample) = 0;
};

class EncoderInput {
public:
    virtual ~EncoderInput() = default;
    virtual DriverError read(EncoderSample& sample) = 0;
};

class Actuation {
public:
    virtual ~Actuation() = default;
    virtual drivers::PwmOutput& pwm() = 0;
    virtual drivers::DigitalLine& enable_line() = 0;
    virtual drivers::DigitalLine& fault_line() = 0;
    // Optional direction line for single-bridge DC drives (VNH5019 DIR).
    // Multi-phase stages keep their direction in the commutation outputs and
    // return nullptr.
    virtual drivers::DigitalLine* direction_line() { return nullptr; }
};

class Communication {
public:
    virtual ~Communication() = default;
    virtual drivers::ByteChannel& byte_channel() = 0;
    virtual drivers::RegisterBus& register_bus() = 0;
};

struct HardwareContext {
    Clock* clock = nullptr;
    AnalogInput* analog = nullptr;
    EncoderInput* encoder = nullptr;
    Actuation* actuation = nullptr;
    Communication* communication = nullptr;
    PhaseVoltageInput* phase_voltage = nullptr;
};

}  // namespace controlcore::hal
