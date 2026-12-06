#pragma once

#include "controlcore/integration/control_task.hpp"

#include <cmath>
#include <cstdint>

namespace controlcore_test {

namespace drivers = controlcore::drivers;
namespace hal = controlcore::hal;
namespace integration = controlcore::integration;
namespace motion = controlcore::motion;
namespace protection = controlcore::protection;
namespace state = controlcore::state;

class FakePwm final : public drivers::PwmOutput {
public:
    drivers::DriverError set_duty_permille(std::uint16_t duty) override {
        duty_permille = duty;
        return drivers::DriverError::None;
    }
    drivers::DriverError set_enabled(bool value) override {
        enabled = value;
        return drivers::DriverError::None;
    }
    [[nodiscard]] drivers::DriverError status() const override {
        return drivers::DriverError::None;
    }
    std::uint16_t duty_permille = 500;
    bool enabled = false;
};

class FakeLine final : public drivers::DigitalLine {
public:
    explicit FakeLine(bool initial) : value(initial) {}
    drivers::DriverError write(bool high) override {
        value = high;
        return drivers::DriverError::None;
    }
    drivers::DriverError read(bool& high) override {
        high = value;
        return drivers::DriverError::None;
    }
    bool value;
};

class FakeActuation final : public hal::Actuation {
public:
    FakeActuation() : enable(false), fault(false) {}
    drivers::PwmOutput& pwm() override { return pwm_output; }
    drivers::DigitalLine& enable_line() override { return enable; }
    drivers::DigitalLine& fault_line() override { return fault; }
    FakePwm pwm_output;
    FakeLine enable;
    FakeLine fault;
};

class FakeAnalog final : public hal::AnalogInput {
public:
    drivers::DriverError start_conversion(int) override {
        return drivers::DriverError::None;
    }
    drivers::DriverError read(int channel, hal::AnalogSample& sample) override {
        sample = hal::AnalogSample{};
        sample.valid = true;
        switch (channel) {
            case 0: sample.voltage = bus; break;
            case 1: sample.voltage = current; break;
            case 2: sample.voltage = motor_temperature; break;
            case 3: sample.voltage = power_temperature; break;
            default: sample.valid = false; break;
        }
        return drivers::DriverError::None;
    }
    double bus = 24.0;
    double current = 2.0;
    double motor_temperature = 25.0;
    double power_temperature = 35.0;
};

class FakeEncoder final : public hal::EncoderInput {
public:
    drivers::DriverError read(hal::EncoderSample& sample) override {
        sample = hal::EncoderSample{};
        sample.count = count;
        sample.delta = count - last_count;
        last_count = count;
        sample.direction = sample.delta > 0 ? 1 : (sample.delta < 0 ? -1 : 0);
        sample.valid = true;
        return drivers::DriverError::None;
    }
    void advance(double dt_s) {
        time_s += dt_s;
        count = static_cast<std::int32_t>(
            std::llround(speed_rpm / 60.0 * 4000.0 * time_s));
    }
    double speed_rpm = 20.0;
    double time_s = 0.0;
    std::int32_t count = 0;
    std::int32_t last_count = 0;
};

inline integration::SupervisionSensorConfig sensor_config() {
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;
    return sensors;
}

inline protection::SensorHealthConfig health_config() {
    protection::SensorHealthConfig health;
    health.enable_current_coherence = false;
    return health;
}

struct ControlRig {
    ControlRig()
        : task(encoder, actuation, analog, motion::SpeedLoopConfig{},
               motion::MtConfig{}, {}, sensor_config(), health_config(), {},
               1'000'000) {}

    void step(int milliseconds, double speed_rpm = 20.0) {
        encoder.speed_rpm = speed_rpm;
        for (int i = 0; i < milliseconds; ++i) {
            encoder.advance(0.001);
            now += 1'000'000;
            (void)task.update(now);
        }
    }

    state::CommandOutcome submit(state::CommandType type,
                                 std::uint32_t sequence,
                                 double reference_rpm = 0.0) {
        state::Command command;
        command.type = type;
        command.source = state::CommandSource::Local;
        command.authorized = true;
        command.sequence = sequence;
        command.timestamp_ns = now;
        command.reference_rpm = reference_rpm;
        return task.submit_command(command, now);
    }

    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    integration::ControlTask task;
    state::TimeNs now = 0;
};

}  // namespace controlcore_test
