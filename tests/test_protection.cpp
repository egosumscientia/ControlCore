#include "controlcore/core/kernel.hpp"
#include "controlcore/integration/supervised_motion_task.hpp"
#include "controlcore/integration/virtual_hal.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/protection/limits.hpp"
#include "controlcore/protection/family_guard.hpp"
#include "controlcore/protection/supervisor.hpp"
#include "controlcore/scenarios/fault_library.hpp"
#include "controlcore/scenarios/library.hpp"
#include "controlcore/scenarios/runner.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace core = controlcore::core;
namespace protection = controlcore::protection;
namespace control = controlcore::control;
namespace integration = controlcore::integration;
namespace motion = controlcore::motion;
namespace motors = controlcore::motors;
namespace hal = controlcore::hal;
namespace drivers = controlcore::drivers;
namespace scenarios = controlcore::scenarios;
namespace sim = controlcore::sim;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase {
    std::string name;
    std::function<void()> fn;
};
std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}
struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                          \
    void name();                                                            \
    static Registrar registrar_##name(#name, name);                         \
    void name()

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                             \
    do {                                                                    \
        ++g_checks;                                                         \
        const double a_ = (actual);                                         \
        const double e_ = (expected);                                       \
        if (std::abs(a_ - e_) > (tolerance)) {                              \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_          \
                      << ", expected " << e_ << " +/- " << (tolerance)      \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_THROWS_AS(expression, exception_type)                         \
    do {                                                                    \
        ++g_checks;                                                         \
        bool threw_ = false;                                                \
        try {                                                               \
            (void)(expression);                                             \
        } catch (const exception_type&) {                                   \
            threw_ = true;                                                  \
        } catch (...) {                                                     \
        }                                                                   \
        if (!threw_) {                                                      \
            std::cerr << "Expected " #exception_type " from " #expression   \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

using Inputs = protection::SupervisionInputs;
using TimeNs = protection::TimeNs;
using Id = protection::ProtectionId;

Inputs nominal_inputs(TimeNs now_ns = 0) {
    Inputs in;
    in.now_ns = now_ns;
    in.current_valid = true;
    in.current_a = 2.0;
    in.bus_valid = true;
    in.bus_voltage_v = 24.0;
    in.bus_derivative_valid = true;
    in.bus_derivative_v_s = 0.0;
    in.motor_temperature_valid = true;
    in.motor_temperature_c = 25.0;
    in.power_temperature_valid = true;
    in.power_temperature_c = 25.0;
    in.speed_valid = true;
    in.speed_rpm = 1000.0;
    in.acceleration_valid = true;
    in.measured_acceleration_rpm_s = 0.0;
    in.reference_rpm = 1000.0;
    in.profile_accel_rpm_s = 1000.0;
    in.power_enabled_feedback = true;
    in.enable_readback_ok = true;
    return in;
}

struct Rig {
    Rig() : inputs(nominal_inputs(0)) { supervisor.update(inputs); }

    void step(int milliseconds,
              const std::function<void(Inputs&)>& mutate = {}) {
        for (int i = 0; i < milliseconds; ++i) {
            now += 1'000'000;
            inputs.now_ns = now;
            if (mutate) mutate(inputs);
            (void)supervisor.update(inputs);
        }
    }

    [[nodiscard]] const protection::ProtectionOutput& out() const {
        return supervisor.output();
    }

    protection::ProtectionSupervisor supervisor;
    Inputs inputs;
    TimeNs now = 0;
};

// ---- fake HAL for the integration task --------------------------------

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
    bool enabled = true;
};

class FakeLine final : public drivers::DigitalLine {
public:
    explicit FakeLine(bool initial) : value(initial) {}
    drivers::DriverError write(bool high) override {
        if (!(stuck_high && !high)) value = high;
        return drivers::DriverError::None;
    }
    drivers::DriverError read(bool& high) override {
        if (fail_read) return drivers::DriverError::IoError;
        high = value;
        return drivers::DriverError::None;
    }
    bool value;
    bool fail_read = false;
    bool stuck_high = false;
};

class FakeActuation final : public hal::Actuation {
public:
    FakeActuation() : enable(true), fault(false) {}
    drivers::PwmOutput& pwm() override { return pwm_output; }
    drivers::DigitalLine& enable_line() override { return enable; }
    drivers::DigitalLine& fault_line() override { return fault; }
    FakePwm pwm_output;
    FakeLine enable;
    FakeLine fault;
};

class FakeAnalog final : public hal::AnalogInput {
public:
    drivers::DriverError start_conversion(int channel) override {
        if (channel >= 0 && channel < static_cast<int>(starts.size())) {
            ++starts[static_cast<std::size_t>(channel)];
        }
        return channel == fail_start_channel ? drivers::DriverError::IoError
                                             : drivers::DriverError::None;
    }
    drivers::DriverError read(int channel, hal::AnalogSample& sample) override {
        if (channel >= 0 && channel < static_cast<int>(reads.size())) {
            ++reads[static_cast<std::size_t>(channel)];
        }
        sample = hal::AnalogSample{};
        if (channel == stale_channel) {
            return drivers::DriverError::NotReady;
        }
        sample.valid = true;
        switch (channel) {
            case 0: sample.voltage = bus; break;
            case 1: sample.voltage = current; break;
            case 2: sample.voltage = motor_temperature; break;
            case 3: sample.voltage = power_temperature; break;
            default: sample.valid = false; break;
        }
        sample.raw = static_cast<std::uint32_t>(
            static_cast<std::int32_t>(std::llround(sample.voltage * 1000.0)));
        return drivers::DriverError::None;
    }
    double bus = 24.0;
    double current = 2.0;
    double motor_temperature = 25.0;
    double power_temperature = 25.0;
    int stale_channel = -1;
    int fail_start_channel = -1;
    std::array<std::uint32_t, 4> starts{};
    std::array<std::uint32_t, 4> reads{};
};

class FakeEncoder final : public hal::EncoderInput {
public:
    drivers::DriverError read(hal::EncoderSample& sample) override {
        sample = hal::EncoderSample{};
        sample.count = count;
        sample.delta = count - last_count;
        last_count = count;
        sample.valid = true;
        return drivers::DriverError::None;
    }
    std::int32_t count = 0;
    std::int32_t last_count = 0;
};

// ---- closed-loop B6/B7 rig --------------------------------------------

constexpr double kRpmToRadLocal = 6.28318530717958647692 / 60.0;

class EnginePwm final : public drivers::PwmOutput {
public:
    EnginePwm(sim::SimulationEngine& engine, std::size_t input_index,
              double bus_voltage)
        : engine_(engine), input_index_(input_index), bus_(bus_voltage) {}
    drivers::DriverError set_duty_permille(std::uint16_t duty) override {
        const double signed_duty = static_cast<double>(duty) / 500.0 - 1.0;
        engine_.set_input(input_index_, signed_duty * bus_);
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
    bool enabled = true;

private:
    sim::SimulationEngine& engine_;
    std::size_t input_index_;
    double bus_;
};

class PlantActuation final : public hal::Actuation {
public:
    PlantActuation(EnginePwm& pwm, FakeLine& enable, FakeLine& fault)
        : pwm_(pwm), enable_(enable), fault_(fault) {}
    drivers::PwmOutput& pwm() override { return pwm_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }

private:
    EnginePwm& pwm_;
    FakeLine& enable_;
    FakeLine& fault_;
};

class PlantEncoder final : public hal::EncoderInput {
public:
    PlantEncoder(const sim::SimulationEngine& engine, std::size_t state_index,
                 int counts_per_revolution)
        : engine_(engine),
          state_index_(state_index),
          counts_per_revolution_(counts_per_revolution) {}
    drivers::DriverError read(hal::EncoderSample& sample) override {
        const double position = engine_.state()[state_index_];
        sample = hal::EncoderSample{};
        sample.count = static_cast<std::int32_t>(
            std::llround(position * counts_per_revolution_ /
                         (2.0 * 3.14159265358979323846)));
        sample.delta = sample.count - last_count_;
        last_count_ = sample.count;
        sample.direction = sample.delta > 0 ? 1 : (sample.delta < 0 ? -1 : 0);
        sample.valid = true;
        return drivers::DriverError::None;
    }

private:
    const sim::SimulationEngine& engine_;
    std::size_t state_index_;
    int counts_per_revolution_;
    std::int32_t last_count_ = 0;
};

class EngineAnalog final : public hal::AnalogInput {
public:
    EngineAnalog(const sim::SimulationEngine& engine,
                 std::size_t current_state, std::size_t temperature_state)
        : engine_(engine),
          current_state_(current_state),
          temperature_state_(temperature_state) {}
    drivers::DriverError start_conversion(int) override {
        return drivers::DriverError::None;
    }
    drivers::DriverError read(int channel, hal::AnalogSample& sample) override {
        sample = hal::AnalogSample{};
        sample.valid = true;
        switch (channel) {
            case 0: sample.voltage = 24.0; break;
            case 1:
                sample.voltage = override_current_valid
                                     ? override_current
                                     : engine_.state()[current_state_];
                break;
            case 2:
                sample.voltage =
                    engine_.state()[temperature_state_] - 273.15;
                break;
            case 3: sample.voltage = 35.0; break;
            default: sample.valid = false; break;
        }
        sample.raw = static_cast<std::uint32_t>(
            static_cast<std::int32_t>(std::llround(sample.voltage * 1000.0)));
        return drivers::DriverError::None;
    }
    bool override_current_valid = false;
    double override_current = 0.0;

private:
    const sim::SimulationEngine& engine_;
    std::size_t current_state_;
    std::size_t temperature_state_;
};

// ---- B12 scenario adapter ---------------------------------------------

struct ScenarioResult {
    bool applicable = false;
    bool latched = false;
    Id latched_id = Id::None;
    protection::FaultCode fault_code = protection::FaultCode::None;
    std::size_t updates = 0;
};

std::size_t find_output(const sim::ModelSchema& schema,
                        const std::string& name) {
    for (std::size_t i = 0; i < schema.outputs.size(); ++i) {
        if (schema.outputs[i].name == name) return i;
    }
    return static_cast<std::size_t>(-1);
}

std::size_t find_input(const sim::ModelSchema& schema,
                       const std::string& name) {
    for (std::size_t i = 0; i < schema.inputs.size(); ++i) {
        if (schema.inputs[i].name == name) return i;
    }
    return static_cast<std::size_t>(-1);
}

std::size_t find_state(const sim::ModelSchema& schema,
                       const std::string& name) {
    for (std::size_t i = 0; i < schema.states.size(); ++i) {
        if (schema.states[i].name == name) return i;
    }
    return static_cast<std::size_t>(-1);
}

struct ScenarioObserver {
    explicit ScenarioObserver(const scenarios::ScenarioSpec&)
        : supervisor(protection::ProtectionThresholds{}) {}

    void initialize(const sim::SimulationEngine& engine) {
        const sim::ModelSchema& schema = engine.schema();
        bus_index = find_output(schema, "bus_voltage");
        current_index = find_output(schema, "motor_armature_current");
        if (current_index == npos) {
            current_index = find_output(schema, "armature_current");
        }
        if (current_index == npos) {
            current_index = find_output(schema, "current_measured_value");
        }
        speed_index = find_output(schema, "motor_rotor_speed");
        if (speed_index == npos) speed_index = find_output(schema, "rotor_speed");
        temperature_index =
            find_output(schema, "motor_winding_temperature");
        if (temperature_index == npos) {
            temperature_index = find_output(schema, "winding_temperature");
        }
        if (temperature_index == npos) {
            temperature_index =
                find_output(schema, "temperature_measured_value");
        }
        encoder_valid_index = find_output(schema, "encoder_valid");
        current_valid_index = find_output(schema, "current_valid");
        voltage_valid_index = find_output(schema, "voltage_valid");
        temperature_valid_index = find_output(schema, "temperature_valid");
        stage_enable_index = find_input(schema, "stage_enable");
        applicable = bus_index != npos || current_index != npos ||
                     speed_index != npos || temperature_index != npos;
    }

    void operator()(sim::SimulationEngine& engine) {
        if (!applicable) return;
        if (engine.time_ns() < next_update_ns) return;
        next_update_ns = engine.time_ns() + 1'000'000;
        const sim::ModelSchema& schema = engine.schema();
        const auto& outputs = engine.outputs();
        const auto& inputs = engine.inputs();

        Inputs in;
        in.now_ns = static_cast<TimeNs>(engine.time_ns());
        in.motor_temperature_valid = false;
        in.power_temperature_valid = false;

        if (bus_index != npos) {
            in.bus_voltage_v = outputs[bus_index];
            in.bus_valid = std::isfinite(in.bus_voltage_v);
        } else {
            // These scenarios do not model the DC bus; a nominal virtual bus
            // keeps the protection under test independent of an absent signal.
            in.bus_voltage_v = 24.0;
            in.bus_valid = true;
        }
        if (voltage_valid_index != npos) {
            in.bus_valid = outputs[voltage_valid_index] >= 0.5;
        }
        in.bus_derivative_valid = true;
        in.bus_derivative_v_s = 0.0;

        if (current_index != npos) {
            in.current_a = outputs[current_index];
            in.current_valid = std::isfinite(in.current_a);
        }
        if (current_valid_index != npos) {
            in.current_valid = outputs[current_valid_index] >= 0.5;
        }

        if (speed_index != npos) {
            const double rad_s = outputs[speed_index];
            in.speed_rpm = rad_s * (60.0 / 6.28318530717958647692);
            in.speed_valid = std::isfinite(in.speed_rpm);
            in.acceleration_valid = false;
        }
        if (encoder_valid_index != npos) {
            in.speed_valid = outputs[encoder_valid_index] >= 0.5;
        }
        if (in.speed_valid) {
            last_reference_rpm = in.speed_rpm;
        }
        in.reference_rpm = last_reference_rpm;
        in.profile_accel_rpm_s = 6000.0;

        if (temperature_index != npos) {
            double value = outputs[temperature_index];
            if (schema.outputs[temperature_index].unit == "K") {
                value -= 273.15;
            }
            in.motor_temperature_c = value;
            in.motor_temperature_valid = std::isfinite(value);
        }
        if (temperature_valid_index != npos) {
            in.motor_temperature_valid =
                outputs[temperature_valid_index] >= 0.5;
        }
        // The plant scenarios do not model the power-stage temperature. A
        // constant valid bench stimulus is used only by this test adapter.
        in.power_temperature_c = 35.0;
        in.power_temperature_valid = true;

        if (stage_enable_index != npos) {
            in.power_enabled_feedback = inputs[stage_enable_index] >= 0.5;
        } else {
            in.power_enabled_feedback = true;
        }
        in.enable_readback_ok = true;

        last = supervisor.update(in);
        ++updates;
    }

    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    protection::ProtectionSupervisor supervisor;
    std::size_t bus_index = npos;
    std::size_t current_index = npos;
    std::size_t speed_index = npos;
    std::size_t temperature_index = npos;
    std::size_t encoder_valid_index = npos;
    std::size_t current_valid_index = npos;
    std::size_t voltage_valid_index = npos;
    std::size_t temperature_valid_index = npos;
    std::size_t stage_enable_index = npos;
    bool applicable = false;
    TimeNs next_update_ns = 0;
    double last_reference_rpm = 0.0;
    std::size_t updates = 0;
    protection::ProtectionOutput last{};
};

ScenarioResult run_scenario_with_protection(
    const scenarios::ScenarioSpec& spec) {
    ScenarioObserver observer(spec);
    bool initialized = false;
    const scenarios::EvidenceRecord record =
        scenarios::run_scenario(spec, [&](sim::SimulationEngine& engine) {
            if (!initialized) {
                observer.initialize(engine);
                initialized = true;
            }
            observer(engine);
        });
    ScenarioResult result;
    result.applicable = observer.applicable;
    result.latched = observer.last.latched || observer.supervisor.output().latched;
    result.latched_id = observer.supervisor.output().latched_id;
    result.fault_code = observer.supervisor.output().fault_code;
    result.updates = observer.updates;
    (void)record;
    return result;
}

struct HealthScenarioResult {
    protection::SampleStatus current = protection::SampleStatus::Disabled;
    protection::SampleStatus bus = protection::SampleStatus::Disabled;
    protection::SampleStatus motor_temperature =
        protection::SampleStatus::Disabled;
};

HealthScenarioResult run_health_scenario(const scenarios::ScenarioSpec& spec) {
    protection::SensorHealthMonitor monitor;
    std::size_t bus_index = static_cast<std::size_t>(-1);
    std::size_t current_index = static_cast<std::size_t>(-1);
    std::size_t current_valid_index = static_cast<std::size_t>(-1);
    std::size_t speed_index = static_cast<std::size_t>(-1);
    std::size_t temperature_index = static_cast<std::size_t>(-1);
    std::size_t temperature_valid_index = static_cast<std::size_t>(-1);
    bool initialized = false;
    TimeNs next_update_ns = 0;

    const scenarios::EvidenceRecord record =
        scenarios::run_scenario(spec, [&](sim::SimulationEngine& engine) {
            if (!initialized) {
                initialized = true;
                const sim::ModelSchema& schema = engine.schema();
                bus_index = find_output(schema, "bus_voltage");
                current_index =
                    find_output(schema, "current_measured_value");
                if (current_index == static_cast<std::size_t>(-1)) {
                    current_index = find_output(schema,
                                                "motor_armature_current");
                }
                if (current_index == static_cast<std::size_t>(-1)) {
                    current_index =
                        find_output(schema, "armature_current");
                }
                current_valid_index = find_output(schema, "current_valid");
                speed_index = find_output(schema, "motor_rotor_speed");
                if (speed_index == static_cast<std::size_t>(-1)) {
                    speed_index = find_output(schema, "rotor_speed");
                }
                temperature_index =
                    find_output(schema, "temperature_measured_value");
                if (temperature_index == static_cast<std::size_t>(-1)) {
                    temperature_index =
                        find_output(schema, "motor_winding_temperature");
                }
                if (temperature_index == static_cast<std::size_t>(-1)) {
                    temperature_index =
                        find_output(schema, "winding_temperature");
                }
                temperature_valid_index =
                    find_output(schema, "temperature_valid");
            }
            if (engine.time_ns() < next_update_ns) return;
            next_update_ns = engine.time_ns() + 1'000'000;
            const sim::ModelSchema& schema = engine.schema();
            const auto& outputs = engine.outputs();

            protection::SampleView bus;
            bus.value = 24.0;
            bus.raw = 24000;
            bus.valid = true;
            if (bus_index != static_cast<std::size_t>(-1)) {
                bus.value = outputs[bus_index];
                bus.raw = static_cast<std::uint32_t>(static_cast<std::int32_t>(
                    std::llround(bus.value * 1000.0)));
            }

            double speed_rpm = 0.0;
            if (speed_index != static_cast<std::size_t>(-1)) {
                speed_rpm = outputs[speed_index] * 60.0 /
                            (2.0 * 3.14159265358979323846);
            }

            protection::SampleView current;
            if (current_index != static_cast<std::size_t>(-1)) {
                current.value = outputs[current_index];
                current.raw = static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(
                        std::llround(current.value * 1000.0)));
            }
            current.valid = true;
            if (current_valid_index != static_cast<std::size_t>(-1)) {
                current.valid =
                    outputs[current_valid_index] >= 0.5;
            }

            protection::SampleView temperature;
            temperature.valid = false;
            if (temperature_index != static_cast<std::size_t>(-1)) {
                temperature.value = outputs[temperature_index];
                if (schema.outputs[temperature_index].unit == "K") {
                    temperature.value -= 273.15;
                }
                temperature.raw = static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(
                        std::llround(temperature.value * 1000.0)));
                temperature.valid = true;
            }
            if (temperature_valid_index != static_cast<std::size_t>(-1)) {
                temperature.valid =
                    outputs[temperature_valid_index] >= 0.5;
            }

            protection::SampleView power;
            power.value = 35.0;
            power.raw = 35000;
            power.valid = true;

            const TimeNs now =
                static_cast<TimeNs>(engine.time_ns());
            monitor.update_bus(now, true, bus);
            monitor.update_current(now, true, current, true, bus.value, true,
                                   speed_rpm, 0.0, true);
            monitor.update_motor_temperature(now, true, temperature);
            monitor.update_power_temperature(now, true, power);
        });
    (void)record;
    HealthScenarioResult result;
    result.current = monitor.current().status;
    result.bus = monitor.bus().status;
    result.motor_temperature = monitor.motor_temperature().status;
    return result;
}

}  // namespace

TEST(limits_and_hysteresis) {
    protection::ProtectionThresholds thresholds;
    CHECK(thresholds.oc_preventive_time_ns == 100'000'000);
    CHECK(thresholds.oc_instantaneous_time_ns == 5'000'000);
    CHECK(thresholds.overvoltage_time_ns == 10'000'000);
    CHECK(thresholds.undervoltage_time_ns == 50'000'000);
    CHECK_NEAR(protection::clear_high(5.5), 5.39, 1e-12);
    CHECK_NEAR(protection::clear_low(20.4), 20.808, 1e-12);

    protection::ProtectionThresholds bad = thresholds;
    bad.oc_timed_a = 5.0;
    CHECK_THROWS_AS(bad.validate(), std::invalid_argument);
}

TEST(overcurrent_preventive_timed_and_instantaneous) {
    {
        Rig rig;
        rig.inputs.current_a = 5.6;
        rig.step(99);
        CHECK(!rig.out().current_limited);
        rig.step(1);
        CHECK(rig.out().current_limited);
        CHECK(!rig.out().latched);
        CHECK(rig.out().response == protection::Response::Limit);
        CHECK(rig.out().motion_permitted);
        rig.inputs.current_a = 5.45;
        rig.step(1);
        CHECK(rig.out().current_limited);
        rig.inputs.current_a = 5.30;
        rig.step(1);
        CHECK(!rig.out().current_limited);
    }
    {
        Rig rig;
        rig.inputs.current_a = 7.6;
        rig.step(99);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched);
        CHECK(rig.out().latched_id == Id::OvercurrentTimed);
        CHECK(rig.out().response == protection::Response::ControlledStop);
        CHECK(rig.out().controlled_stop);
        CHECK(!rig.out().disable_power);
    }
    {
        Rig rig;
        rig.inputs.current_a = 10.1;
        rig.step(4);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched);
        CHECK(rig.out().latched_id == Id::OvercurrentInstantaneous);
        CHECK(rig.out().response == protection::Response::ImmediateDisable);
        CHECK(rig.out().disable_power);
        CHECK(!rig.out().motion_permitted);
        CHECK(!rig.out().power_enable_permitted);
        CHECK(rig.out().fault_code == protection::FaultCode::Overcurrent);
    }
    {
        Rig rig;
        rig.inputs.current_a = 25.0;
        rig.step(5);
        CHECK(rig.out().fault_code == protection::FaultCode::ShortCircuit);
        rig.inputs.current_a = 2.0;
        rig.step(1);
        CHECK(rig.out().fault_code == protection::FaultCode::ShortCircuit);
    }
}

TEST(voltage_and_power_loss_timing) {
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 27.7;
        rig.step(9);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::Overvoltage);
        CHECK(rig.out().disable_power);
    }
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 20.3;
        rig.step(49);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::Undervoltage);
    }
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 12.0;
        rig.inputs.bus_derivative_v_s = -3000.0;
        rig.step(9);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::PowerLoss);
        CHECK(rig.out().fault_code == protection::FaultCode::PowerLoss);

        rig.inputs.bus_voltage_v = 24.0;
        rig.inputs.bus_derivative_v_s = 0.0;
        rig.step(499);
        CHECK(!rig.out().reset_available);
        rig.step(1);
        CHECK(rig.out().bus_stable);
        CHECK(rig.out().reset_available);
        const bool reset = rig.supervisor.reset(rig.inputs);
        CHECK(reset);
        CHECK(!rig.out().latched);
        CHECK(rig.out().power_enable_permitted);
        CHECK(!rig.out().disable_power);
    }
}

TEST(thermal_warnings_stops_and_reset) {
    {
        Rig rig;
        rig.inputs.motor_temperature_c = 100.1;
        rig.step(99);
        CHECK(!rig.out().warning);
        rig.step(1);
        CHECK(rig.out().warning);
        CHECK(!rig.out().latched);
        CHECK(rig.out().response == protection::Response::Alarm);
        rig.inputs.motor_temperature_c = 99.0;
        rig.step(1);
        CHECK(rig.out().warning);
        rig.inputs.motor_temperature_c = 97.0;
        rig.step(1);
        CHECK(!rig.out().warning);
    }
    {
        Rig rig;
        rig.inputs.motor_temperature_c = 115.1;
        rig.step(99);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::MotorOvertemperatureStop);
        CHECK(rig.out().response == protection::Response::ControlledStop);
        rig.inputs.motor_temperature_c = 90.0;
        rig.step(100);
        CHECK(rig.out().reset_available);
        CHECK(rig.supervisor.reset(rig.inputs));
    }
    {
        Rig rig;
        rig.inputs.power_temperature_c = 80.1;
        rig.step(100);
        CHECK(rig.out().warning);
        rig.inputs.power_temperature_c = 95.1;
        rig.step(100);
        CHECK(rig.out().latched_id == Id::PowerOvertemperatureStop);
    }
}

TEST(stall_load_loss_acceleration_and_reversal) {
    {
        Rig rig;
        rig.inputs.speed_rpm = 0.0;
        rig.inputs.current_a = 6.0;
        rig.inputs.reference_rpm = 1000.0;
        rig.step(499);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::Stall);
        CHECK(rig.out().response == protection::Response::ImmediateDisable);
    }
    {
        Rig rig;
        rig.inputs.speed_rpm = 1200.0;
        rig.inputs.current_a = 0.5;
        rig.inputs.reference_rpm = 1000.0;
        rig.step(199);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::LoadLoss);
        CHECK(rig.out().response == protection::Response::ControlledStop);
    }
    {
        Rig rig;
        rig.inputs.measured_acceleration_rpm_s = 2100.0;
        rig.step(99);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::Acceleration);
    }
    {
        Rig rig;
        rig.inputs.speed_rpm = -100.0;
        rig.step(99);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::Reversal);
    }
}

TEST(feedback_loss_and_unknown_speed) {
    {
        Rig rig;
        rig.inputs.speed_valid = false;
        rig.inputs.reference_rpm = 1000.0;
        rig.step(19);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::FeedbackLoss);
        CHECK(rig.out().disable_power);
        CHECK(!rig.out().speed_known);
        CHECK(!rig.out().stop_confirmed);
        CHECK(rig.out().fault_code == protection::FaultCode::Encoder);
        CHECK(!rig.supervisor.reset(rig.inputs));
        rig.inputs.speed_valid = true;
        rig.inputs.speed_rpm = 1000.0;
        rig.step(1);
        CHECK(rig.supervisor.reset(rig.inputs));
    }
    {
        Rig rig;
        rig.inputs.speed_valid = false;
        rig.inputs.reference_rpm = 0.0;
        rig.inputs.power_enabled_feedback = false;
        rig.step(1000);
        CHECK(!rig.out().latched);
    }
    {
        Rig rig;
        rig.inputs.encoder_error = true;
        rig.step(20);
        CHECK(rig.out().latched_id == Id::FeedbackLoss);
    }
}

TEST(stop_confirmation_and_timeout) {
    {
        Rig rig;
        rig.inputs.current_a = 7.6;
        rig.step(100);
        CHECK(rig.out().latched_id == Id::OvercurrentTimed);
        rig.inputs.current_a = 2.0;
        rig.inputs.speed_rpm = 20.0;
        rig.step(1);
        CHECK(rig.out().disable_power);
        rig.inputs.power_enabled_feedback = false;
        rig.step(199);
        CHECK(!rig.out().stop_confirmed);
        rig.step(1);
        CHECK(rig.out().stop_confirmed);
        CHECK(rig.out().latched);
        CHECK(rig.out().disable_power);
    }
    {
        Rig rig;
        rig.inputs.current_a = 7.6;
        rig.step(100);
        rig.inputs.current_a = 2.0;
        rig.inputs.speed_rpm = 100.0;
        rig.step(499);
        CHECK(!rig.out().stop_not_confirmed);
        rig.step(1);
        CHECK(rig.out().stop_not_confirmed);
        CHECK(rig.out().latched_id == Id::StopNotConfirmed);
        CHECK(rig.out().response == protection::Response::ImmediateDisable);
        CHECK(rig.out().disable_power);
    }
    {
        Rig rig;
        rig.inputs.speed_rpm = 20.0;
        rig.inputs.external_stop_request = true;
        rig.step(1);
        CHECK(rig.out().controlled_stop);
        CHECK(rig.out().disable_power);
        rig.inputs.power_enabled_feedback = false;
        rig.step(200);
        CHECK(rig.out().stop_confirmed);
        CHECK(!rig.out().latched);
        CHECK(rig.out().power_enable_permitted);
        CHECK(!rig.out().disable_power);
        rig.inputs.external_stop_request = false;
        rig.step(1);
        CHECK(!rig.out().stop_confirmed);
        rig.inputs.external_stop_request = true;
        rig.step(1);
        CHECK(rig.out().controlled_stop);
    }
}

TEST(reset_requires_cleared_conditions_and_stays_latched) {
    Rig rig;
    rig.inputs.current_a = 10.1;
    rig.step(5);
    CHECK(rig.out().latched_id == Id::OvercurrentInstantaneous);
    rig.inputs.bus_voltage_v = 28.0;
    rig.step(10);
    CHECK(rig.out().latched_id == Id::OvercurrentInstantaneous);
    rig.inputs.current_a = 6.0;
    rig.step(100);
    CHECK(rig.out().latched_id == Id::OvercurrentInstantaneous);
    CHECK(!rig.supervisor.reset(rig.inputs));
    rig.inputs.current_a = 2.0;
    rig.inputs.bus_voltage_v = 24.0;
    rig.step(500);
    CHECK(rig.out().reset_available);
    CHECK(rig.supervisor.reset(rig.inputs));
    CHECK(!rig.out().latched);
    CHECK(rig.out().motion_permitted);
    CHECK(rig.out().power_enable_permitted);
    CHECK(!rig.supervisor.reset(rig.inputs));
}

TEST(startup_envelope_latches_and_rearm_requires_evidence) {
    const auto startup_inputs = [](Inputs& in) {
        in.startup.active = true;
        in.startup.maximum_time_s = 100.0;
        in.startup.maximum_displacement_rad = 100.0;
        in.startup.maximum_speed_rad_s = 12.0;
        in.startup.maximum_acceleration_rad_s2 = 100.0;
        in.startup.acquisition_time_s = 0.6;
        in.startup.stall_speed_rad_s = 0.5;
        in.startup.reversal_speed_rad_s = 0.5;
    };
    {
        Rig rig;
        startup_inputs(rig.inputs);
        rig.inputs.startup.elapsed_s = 1.5;
        rig.inputs.startup.maximum_time_s = 1.0;
        rig.step(1);
        CHECK(rig.out().latched_id == Id::StartupFault);
        CHECK(rig.out().fault_code == protection::FaultCode::Timeout);
        CHECK(rig.out().disable_power);
    }
    {
        Rig rig;
        startup_inputs(rig.inputs);
        rig.inputs.startup.displacement_valid = true;
        rig.inputs.startup.displacement_rad = 100.5;
        rig.step(1);
        CHECK(rig.out().latched_id == Id::StartupFault);
        CHECK(rig.out().fault_code == protection::FaultCode::Corruption);
    }
    {
        Rig rig;
        startup_inputs(rig.inputs);
        rig.inputs.startup.speed_valid = true;
        rig.inputs.startup.speed_rad_s = 13.0;
        rig.step(1);
        CHECK(rig.out().latched_id == Id::StartupFault);
    }
    {
        Rig rig;
        startup_inputs(rig.inputs);
        rig.inputs.startup.fault =
            protection::StartupFaultReason::EstimateLost;
        rig.step(1);
        CHECK(rig.out().latched_id == Id::StartupFault);
        CHECK(rig.out().fault_code == protection::FaultCode::SensorInvalid);
    }
    {
        // A start that moves backwards is a reversal. With the start still
        // active and the same evidence, an explicit reset is refused: the
        // start activity alone is not a clearance.
        Rig rig;
        startup_inputs(rig.inputs);
        rig.inputs.startup.commanded_speed_rad_s = 1.0;
        rig.inputs.startup.speed_valid = true;
        rig.inputs.startup.speed_rad_s = -1.0;
        rig.step(101);
        CHECK(rig.out().latched_id == Id::Reversal);
        CHECK(!rig.supervisor.reset(rig.inputs));
        rig.inputs.startup.speed_rad_s = 1.0;
        rig.step(1);
        CHECK(rig.supervisor.reset(rig.inputs));
        CHECK(!rig.out().latched);
    }
}

TEST(preventive_limit_duty_bounds) {
    Rig rig;
    rig.inputs.speed_rpm = 3000.0;
    rig.inputs.reference_rpm = 3000.0;
    rig.inputs.current_a = 5.6;
    rig.step(100);
    CHECK(rig.out().current_limited);
    CHECK_NEAR(rig.out().duty_lower, 0.445, 1e-3);
    CHECK_NEAR(rig.out().duty_upper, 0.995, 1e-3);
    CHECK(rig.out().duty_lower < rig.out().duty_upper);
}

TEST(sensor_invalid_inputs_inhibit_enabling) {
    {
        Rig rig;
        rig.inputs.current_valid = false;
        rig.step(1);
        CHECK(!rig.out().supervision_valid);
        CHECK(!rig.out().motion_permitted);
        CHECK(!rig.out().power_enable_permitted);
        rig.step(18);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::SensorInvalid);
        CHECK(rig.out().fault_code == protection::FaultCode::SensorInvalid);
    }
    {
        Rig rig;
        rig.inputs.bus_valid = false;
        rig.step(1);
        CHECK(!rig.out().motion_permitted);
        CHECK(!rig.out().power_enable_permitted);
        rig.step(19);
        CHECK(rig.out().latched_id == Id::SensorInvalid);
    }
}

TEST(thermal_observability_loss_and_conditional_reset) {
    {
        Rig rig;
        rig.inputs.motor_temperature_valid = false;
        rig.step(1);
        CHECK(!rig.out().latched);
        CHECK(!rig.out().supervision_valid);
        CHECK(!rig.out().motion_permitted);
        CHECK(!rig.out().power_enable_permitted);
        rig.step(98);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::MotorTemperatureInvalid);
        CHECK(rig.out().response == protection::Response::ControlledStop);
        CHECK(rig.out().fault_code == protection::FaultCode::SensorInvalid);
        rig.inputs.speed_rpm = 20.0;
        rig.step(1);
        CHECK(rig.out().disable_power);
        rig.inputs.power_enabled_feedback = false;
        rig.step(200);
        CHECK(rig.out().stop_confirmed);
        CHECK(!rig.supervisor.reset(rig.inputs));
        rig.inputs.motor_temperature_valid = true;
        rig.inputs.motor_temperature_c = 110.0;
        rig.step(1);
        CHECK(!rig.out().reset_available);
        CHECK(!rig.supervisor.reset(rig.inputs));
        rig.inputs.motor_temperature_c = 90.0;
        rig.step(1);
        CHECK(rig.out().reset_available);
        CHECK(rig.supervisor.reset(rig.inputs));
        CHECK(!rig.out().latched);
        CHECK(rig.out().supervision_valid);
        CHECK(rig.out().power_enable_permitted);
    }
    {
        Rig rig;
        rig.inputs.power_temperature_valid = false;
        rig.step(1);
        CHECK(!rig.out().supervision_valid);
        CHECK(!rig.out().power_enable_permitted);
        rig.step(99);
        CHECK(rig.out().latched_id == Id::PowerTemperatureInvalid);
        rig.inputs.speed_rpm = 20.0;
        rig.step(1);
        rig.inputs.power_enabled_feedback = false;
        rig.step(200);
        CHECK(rig.out().stop_confirmed);
        CHECK(!rig.supervisor.reset(rig.inputs));
        rig.inputs.power_temperature_valid = true;
        rig.inputs.power_temperature_c = 90.0;
        rig.step(1);
        CHECK(!rig.out().reset_available);
        rig.inputs.power_temperature_c = 70.0;
        rig.step(1);
        CHECK(rig.out().reset_available);
        CHECK(rig.supervisor.reset(rig.inputs));
    }
}

TEST(internal_fault_and_enable_readback) {
    {
        Rig rig;
        rig.inputs.internal_fault = true;
        rig.step(19);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::InternalFault);
        CHECK(rig.out().fault_code == protection::FaultCode::Corruption);
    }
    {
        Rig rig;
        rig.inputs.enable_readback_ok = false;
        rig.step(20);
        CHECK(rig.out().latched_id == Id::EnableReadback);
        CHECK(rig.out().disable_power);
    }
}

TEST(supervised_motion_task_disables_and_resets) {
    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;

    integration::SupervisedMotionTask task(
        encoder, actuation, analog, motion::SpeedLoopConfig{},
        motion::MtConfig{}, protection::ProtectionThresholds{}, sensors);

    protection::TimeNs now = 0;
    (void)task.update(now);
    analog.current = 10.1;
    for (int i = 0; i < 7; ++i) {
        now += 1'000'000;
        (void)task.update(now);
    }
    CHECK(task.status().latched);
    CHECK(task.status().latched_id == Id::OvercurrentInstantaneous);
    CHECK(!actuation.pwm_output.enabled);
    CHECK(!actuation.enable.value);
    CHECK(actuation.fault.value);
    CHECK(actuation.pwm_output.duty_permille == 500);
    CHECK(task.set_target_rpm(1000.0) ==
          drivers::DriverError::ProtectionActive);

    analog.current = 2.0;
    for (int i = 0; i < 500; ++i) {
        now += 1'000'000;
        (void)task.update(now);
    }
    CHECK(task.status().reset_available);
    CHECK(task.reset(now) == drivers::DriverError::None);
    CHECK(!actuation.fault.value);
    CHECK(!actuation.pwm_output.enabled);
    CHECK(!actuation.enable.value);
    CHECK(task.set_target_rpm(1000.0) == drivers::DriverError::None);
}

TEST(multichannel_acquisition_starts_each_channel_and_rejects_missing) {
    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;

    integration::SupervisedMotionTask task(
        encoder, actuation, analog, motion::SpeedLoopConfig{},
        motion::MtConfig{}, protection::ProtectionThresholds{}, sensors);

    protection::TimeNs now = 0;
    for (int i = 0; i < 5; ++i) {
        (void)task.update(now);
        now += 1'000'000;
    }
    for (std::size_t channel = 0; channel < analog.starts.size(); ++channel) {
        CHECK(analog.starts[channel] == 5);
    }

    // A start failure leaves the channel without a completed conversion. Its
    // older adapter value must not be read as fresh.
    analog.fail_start_channel = 2;
    (void)task.update(now);  // reads the previous completed conversion
    now += 1'000'000;
    const std::uint32_t reads_after_completed = analog.reads[2];
    (void)task.update(now);  // the failed start is not read as fresh
    now += 1'000'000;
    CHECK(analog.starts[2] == 7);
    CHECK(analog.reads[2] == reads_after_completed);
    CHECK(!task.measurements().motor_temperature_valid);
    CHECK(task.measurements().bus_valid);
    CHECK(task.measurements().current_valid);
}

TEST(disable_readback_verification_detects_stuck_enable) {
    FakeEncoder encoder;
    FakeActuation actuation;
    actuation.enable.stuck_high = true;
    FakeAnalog analog;
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;

    integration::SupervisedMotionTask task(
        encoder, actuation, analog, motion::SpeedLoopConfig{},
        motion::MtConfig{}, protection::ProtectionThresholds{}, sensors);

    protection::TimeNs now = 0;
    (void)task.update(now);
    analog.current = 10.1;
    for (int i = 0; i < 7; ++i) {
        now += 1'000'000;
        (void)task.update(now);
    }
    CHECK(task.status().latched);
    CHECK(actuation.enable.value);
    analog.current = 2.0;
    for (int i = 0; i < 25; ++i) {
        now += 1'000'000;
        (void)task.update(now);
    }
    bool enable_readback_active = false;
    for (std::size_t i = 0; i < task.status().active_count; ++i) {
        if (task.status().active[i].id == Id::EnableReadback) {
            enable_readback_active = true;
        }
    }
    CHECK(enable_readback_active);
    CHECK(actuation.fault.value);
}

TEST(sensor_health_freshness_coherence_and_constants) {
    protection::SensorHealthMonitor monitor;
    protection::SampleView sample;
    sample.value = 25.0;
    sample.raw = 25000;
    sample.valid = true;

    protection::TimeNs now = 0;
    for (int i = 0; i < 100; ++i) {
        now += 1'000'000;
        CHECK(monitor.update_motor_temperature(now, true, sample) ==
              protection::SampleStatus::Fresh);
    }
    CHECK(monitor.motor_temperature().status ==
          protection::SampleStatus::Fresh);
    CHECK(monitor.motor_temperature().samples == 100);

    protection::SampleView bus = sample;
    bus.value = 24.0;
    bus.raw = 24000;
    CHECK(monitor.update_bus(now, true, bus) ==
          protection::SampleStatus::Fresh);
    for (int i = 0; i < 19; ++i) {
        now += 1'000'000;
        monitor.update_bus(now, false, bus);
    }
    CHECK(monitor.bus().status == protection::SampleStatus::Invalid);
    now += 1'000'000;
    monitor.update_bus(now, false, bus);
    CHECK(monitor.bus().status == protection::SampleStatus::Stale);

    protection::SampleView invalid = sample;
    invalid.valid = false;
    CHECK(monitor.update_power_temperature(now, true, invalid) ==
          protection::SampleStatus::Invalid);

    protection::SampleView current;
    current.value = 40.0;
    current.raw = 40000;
    current.valid = true;
    CHECK(monitor.update_current(now, true, current, true, 24.0, true, 0.0,
                                 0.0, false) ==
          protection::SampleStatus::Implausible);

    protection::SensorHealthMonitor frozen_monitor;
    protection::SampleView frozen;
    frozen.value = 2.0;
    frozen.raw = 2000;
    frozen.valid = true;
    protection::TimeNs frozen_now = 0;
    CHECK(frozen_monitor.update_current(frozen_now, true, frozen, true, 24.0,
                                        true, 1000.0, 0.5, false) ==
          protection::SampleStatus::Fresh);
    frozen_now += 1'000'000;
    CHECK(frozen_monitor.update_current(frozen_now, true, frozen, true, 24.0,
                                        true, 1000.0, 0.5, false) ==
          protection::SampleStatus::Implausible);

    protection::SensorHealthMonitor steady_monitor;
    protection::SampleView steady;
    steady.value = 2.0;
    steady.raw = 2000;
    steady.valid = true;
    protection::TimeNs steady_now = 0;
    CHECK(steady_monitor.update_current(steady_now, true, steady, true, 24.0,
                                        true, 1000.0, 0.34, false) ==
          protection::SampleStatus::Fresh);
    steady_now += 1'000'000;
    CHECK(steady_monitor.update_current(steady_now, true, steady, true, 24.0,
                                        true, 1000.0, 0.34, false) ==
          protection::SampleStatus::Fresh);

    protection::SensorHealthConfig no_coherence;
    no_coherence.enable_current_coherence = false;
    protection::SensorHealthMonitor no_coherence_monitor(no_coherence);
    protection::TimeNs no_coherence_now = 0;
    CHECK(no_coherence_monitor.update_current(
              no_coherence_now, true, frozen, true, 24.0, true, 1000.0, 0.5,
              false) == protection::SampleStatus::Fresh);
    no_coherence_now += 1'000'000;
    CHECK(no_coherence_monitor.update_current(
              no_coherence_now, true, frozen, true, 24.0, true, 1000.0, 0.5,
              false) == protection::SampleStatus::Fresh);
}

TEST(supervised_motion_task_stale_temperature_inhibits) {
    FakeEncoder encoder;
    FakeActuation actuation;
    FakeAnalog analog;
    analog.stale_channel = 2;
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;

    integration::SupervisedMotionTask task(
        encoder, actuation, analog, motion::SpeedLoopConfig{},
        motion::MtConfig{}, protection::ProtectionThresholds{}, sensors);

    protection::TimeNs now = 0;
    (void)task.update(now);
    for (int i = 0; i < 105; ++i) {
        now += 1'000'000;
        (void)task.update(now);
    }
    CHECK(task.status().latched);
    CHECK(task.status().latched_id == Id::MotorTemperatureInvalid);
    CHECK(!task.status().supervision_valid);
    CHECK(!task.status().power_enable_permitted);
    CHECK(actuation.fault.value);
    CHECK(task.set_target_rpm(100.0) ==
          drivers::DriverError::ProtectionActive);
    CHECK(task.reset(now) == drivers::DriverError::ProtectionActive);

    analog.stale_channel = -1;
    analog.motor_temperature = 25.0;
    now += 1'000'000;
    (void)task.update(now);
    CHECK(task.status().reset_available);
    CHECK(task.reset(now) == drivers::DriverError::None);
    CHECK(!actuation.fault.value);
    CHECK(task.status().supervision_valid);
    CHECK(task.status().power_enable_permitted);
    CHECK(task.set_target_rpm(100.0) == drivers::DriverError::None);
}

TEST(supervised_closed_loop_nominal_then_overcurrent) {
    auto model = std::make_shared<motors::DcMotorModel>(
        scenarios::dc_motor_parameters());
    sim::SimulationEngine engine({0, 100'000, 81}, model);
    const sim::ModelSchema& schema = engine.schema();
    const std::size_t voltage_input = find_input(schema, "armature_voltage");
    const std::size_t load_input = find_input(schema, "external_load_torque");
    const std::size_t speed_state = find_state(schema, "rotor_speed");
    const std::size_t angle_state = find_state(schema, "rotor_angle");
    const std::size_t current_state = find_state(schema, "armature_current");
    const std::size_t temperature_state =
        find_state(schema, "winding_temperature");
    const std::size_t speed_output = find_output(schema, "rotor_speed");

    const double omega = 1000.0 * kRpmToRadLocal;
    const double torque = 0.1 + 5.0e-5 * omega;
    const double current = torque / 0.055;
    const double voltage = 0.055 * omega + 1.2 * current;
    engine.set_state(speed_state, omega);
    engine.set_state(angle_state, 0.0);
    engine.set_state(current_state, current);
    engine.set_state(temperature_state, 293.15);
    engine.set_input(voltage_input, voltage);
    engine.set_input(load_input, 0.0);

    PlantEncoder encoder(engine, angle_state, 4000);
    EnginePwm pwm(engine, voltage_input, 24.0);
    FakeLine enable(true);
    FakeLine fault(false);
    PlantActuation actuation(pwm, enable, fault);
    EngineAnalog analog(engine, current_state, temperature_state);
    integration::EngineClock clock(engine);
    hal::HardwareContext context{&clock, &analog, &encoder, &actuation,
                                 nullptr};

    motion::SpeedLoopConfig loop_config;
    loop_config.reference.default_rate_rpm_s = 1000.0;
    motion::MtConfig mt_config;
    integration::SupervisionSensorConfig sensors;
    sensors.bus_voltage_channel = 0;
    sensors.current_channel = 1;
    sensors.motor_temperature_channel = 2;
    sensors.power_temperature_channel = 3;

    integration::SupervisedMotionTask task(
        encoder, actuation, analog, loop_config, mt_config,
        protection::ProtectionThresholds{}, sensors, 1'000'000);
    task.reset_measurement(1000.0, true);
    (void)task.set_target_rpm(1000.0);
    (void)task.set_acceleration_rpm_s(1000.0);
    (void)task.set_deceleration_rpm_s(1000.0);

    core::Kernel kernel(context, 0, 100'000);
    task.attach_to_kernel(kernel, 0);
    kernel.initialize();
    integration::attach_kernel_to_engine(engine, kernel, 100'000);

    double speed_rpm = 0.0;
    engine.add_periodic_task(
        "record", 1'000'000, 0, 1,
        [&](sim::SimulationEngine& running) {
            speed_rpm = running.outputs()[speed_output] * 60.0 /
                        (2.0 * 3.14159265358979323846);
        });
    engine.start();
    engine.advance(1'000'000'000);
    CHECK(!task.status().trip);
    CHECK(!task.status().latched);
    CHECK(enable.value);
    CHECK(!fault.value);
    CHECK(std::abs(speed_rpm - 1000.0) < 20.0);

    (void)task.set_target_rpm(1100.0);
    engine.advance(500'000'000);
    CHECK(!task.status().latched);
    CHECK(std::abs(speed_rpm - 1100.0) < 25.0);

    analog.override_current = 10.1;
    analog.override_current_valid = true;
    engine.advance(7'000'000);
    CHECK(task.status().latched);
    CHECK(task.status().latched_id == Id::OvercurrentInstantaneous);
    CHECK(!pwm.enabled);
    CHECK(!enable.value);
    CHECK(fault.value);
    CHECK(task.set_target_rpm(900.0) ==
          drivers::DriverError::ProtectionActive);

    analog.override_current_valid = false;
    engine.advance(500'000'000);
    CHECK(task.status().reset_available);
    CHECK(task.reset(engine.time_ns()) == drivers::DriverError::None);
    CHECK(!fault.value);
    CHECK(!pwm.enabled);
    CHECK(!enable.value);
    CHECK(task.set_target_rpm(1000.0) == drivers::DriverError::None);
}

TEST(b12_scenarios_feed_sensor_health_without_injection_flags) {
    const HealthScenarioResult nominal =
        run_health_scenario(scenarios::nominal_dc_motor());
    CHECK(nominal.current == protection::SampleStatus::Fresh);
    CHECK(nominal.bus == protection::SampleStatus::Fresh);
    CHECK(nominal.motor_temperature == protection::SampleStatus::Fresh);

    const HealthScenarioResult disconnected =
        run_health_scenario(scenarios::sensory_sensor_disconnected());
    CHECK(disconnected.current == protection::SampleStatus::Invalid);
    CHECK(disconnected.current != protection::SampleStatus::Implausible);
}

TEST(b12_plant_scenarios_reused_for_no_spurious_and_expected_trips) {
    const std::vector<scenarios::ScenarioSpec> scenarios = {
        scenarios::nominal_dc_motor(),
        scenarios::electrical_switch_short_transient(),
        scenarios::electrical_power_loss_persistent(),
        scenarios::mechanical_load_jam_transient(),
        scenarios::mechanical_load_loss_persistent(),
        scenarios::mechanical_brake_stuck(),
        scenarios::mechanical_actuator_stuck(),
        scenarios::thermal_overload_high_ambient(),
        scenarios::thermal_cooling_degraded(),
        scenarios::sensory_encoder_disconnect(),
        scenarios::sensory_sensor_stuck_and_out_of_range(),
        scenarios::sensory_sensor_disconnected(),
        scenarios::electrical_open_switch_diode(),
        scenarios::electrical_phase_loss_branch_short(),
        scenarios::sensory_analog_faults(),
        scenarios::sensory_encoder_signal_faults(),
        scenarios::sensory_brake_faults(),
        scenarios::sensory_load_stuck(),
        scenarios::sensory_load_open_short(),
        scenarios::mechanical_actuator_open(),
        scenarios::mechanical_actuator_short(),
        scenarios::mechanical_actuator_degraded()};

    std::size_t applicable = 0;
    for (const scenarios::ScenarioSpec& spec : scenarios) {
        const ScenarioResult result = run_scenario_with_protection(spec);
        if (result.applicable) ++applicable;
        if (spec.id == "nominal_dc_motor") {
            CHECK(result.applicable);
            CHECK(!result.latched);
        }
        if (spec.id == "electrical_power_loss_persistent") {
            CHECK(result.applicable);
            CHECK(result.latched);
        }
        if (spec.id == "sensory_encoder_disconnect") {
            CHECK(result.applicable);
            CHECK(result.latched);
            CHECK(result.latched_id == Id::FeedbackLoss);
        }
        if (spec.id == "sensory_sensor_disconnected") {
            CHECK(result.applicable);
            CHECK(result.latched);
            CHECK(result.latched_id == Id::SensorInvalid);
        }
    }
    CHECK(scenarios.size() == 22);
    CHECK(applicable == 13);
}

int main() {
    for (const TestCase& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            ++g_failures;
            std::cerr << "Unhandled exception in " << test.name << ": "
                      << error.what() << "\n";
        }
        if (g_failures != before) {
            std::cerr << "FAILED: " << test.name << "\n";
        }
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

TEST(family_guard_detects_phase_imbalance_with_mean_relative_threshold) {
    protection::FamilyGuardConfig config;
    config.instantaneous_balance = true;
    config.confirmation_ns = 1'000'000;
    protection::FamilyGuard guard(config);
    control::FamilyFeedback feedback;
    feedback.phase_count = 3;
    feedback.phase_current_a = {1.0, 0.11, 0.11};
    guard.update(0, feedback, true, false, true);
    CHECK(guard.output().phase_imbalance);
    CHECK(!guard.output().phase_loss);
    const auto trip = guard.update(1'000'000, feedback, true, false, true);
    CHECK(trip.trip);
    CHECK(trip.fault == protection::FamilyFault::PhaseImbalance);
}

TEST(power_loss_differential_requires_bus_confirmation) {
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 23.9;
        rig.inputs.bus_derivative_v_s = -3000.0;
        rig.step(100);
        CHECK(!rig.out().latched);
    }
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 21.0;
        rig.inputs.bus_derivative_v_s = -3000.0;
        rig.step(9);
        CHECK(!rig.out().latched);
        rig.step(1);
        CHECK(rig.out().latched_id == Id::PowerLoss);
    }
    {
        Rig rig;
        rig.inputs.bus_voltage_v = 21.0;
        rig.inputs.bus_derivative_v_s = 0.0;
        rig.step(100);
        CHECK(!rig.out().latched);
    }
}
