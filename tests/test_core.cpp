#include "controlcore/core/kernel.hpp"
#include "controlcore/drivers/modbus/modbus_rtu.hpp"
#include "controlcore/integration/virtual_hal.hpp"
#include "controlcore/scenarios/library.hpp"
#include "controlcore/scenarios/runner.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::core;
namespace hal = controlcore::hal;
namespace drivers = controlcore::drivers;
namespace sim = controlcore::sim;
namespace peripherals = controlcore::peripherals;
namespace scenarios = controlcore::scenarios;
namespace integration = controlcore::integration;
namespace modbus = controlcore::drivers::modbus;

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

class ManualClock final : public hal::Clock {
public:
    [[nodiscard]] hal::TimeNs now_ns() const override { return now; }
    hal::TimeNs now = 0;
};

class FakePwm final : public drivers::PwmOutput {
public:
    hal::DriverError set_duty_permille(std::uint16_t d) override {
        duty = d;
        return hal::DriverError::None;
    }
    hal::DriverError set_enabled(bool e) override {
        enabled = e;
        return hal::DriverError::None;
    }
    [[nodiscard]] hal::DriverError status() const override {
        return hal::DriverError::None;
    }
    std::uint16_t duty = 0;
    bool enabled = false;
};

class FakeLine final : public drivers::DigitalLine {
public:
    hal::DriverError write(bool high) override {
        value = high;
        return hal::DriverError::None;
    }
    hal::DriverError read(bool& high) override {
        high = value;
        return hal::DriverError::None;
    }
    bool value = false;
};

class FakeActuation final : public hal::Actuation {
public:
    drivers::PwmOutput& pwm() override { return pwm_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }
    FakePwm pwm_;
    FakeLine enable_;
    FakeLine fault_;
};

class FakeAnalog final : public hal::AnalogInput {
public:
    hal::DriverError start_conversion(int) override {
        ++starts;
        return hal::DriverError::None;
    }
    hal::DriverError read(int, hal::AnalogSample& sample) override {
        ++reads;
        sample.voltage = 1.5;
        sample.valid = true;
        return hal::DriverError::None;
    }
    int starts = 0;
    int reads = 0;
};

class FakeEncoder final : public hal::EncoderInput {
public:
    hal::DriverError read(hal::EncoderSample& sample) override {
        ++reads;
        sample.count = 7;
        sample.delta = 1;
        sample.direction = 1;
        sample.valid = true;
        return hal::DriverError::None;
    }
    int reads = 0;
};

class FakeByteChannel final : public drivers::ByteChannel {
public:
    hal::DriverError write_byte(std::uint8_t value) override {
        tx.push_back(value);
        return hal::DriverError::None;
    }
    hal::DriverError read_byte(std::uint8_t&) override {
        return hal::DriverError::NotReady;
    }
    [[nodiscard]] bool tx_idle() const override { return true; }
    [[nodiscard]] hal::DriverError error() const override {
        return hal::DriverError::None;
    }
    void clear_error() override {}
    std::vector<std::uint8_t> tx;
};

class FakeRegisterBus final : public drivers::RegisterBus {
public:
    hal::DriverError read(std::uint8_t, std::uint8_t,
                          std::uint8_t& value) override {
        value = 0;
        return hal::DriverError::None;
    }
    hal::DriverError write(std::uint8_t, std::uint8_t,
                           std::uint8_t) override {
        return hal::DriverError::None;
    }
};

class FakeCommunication final : public hal::Communication {
public:
    drivers::ByteChannel& byte_channel() override { return channel; }
    drivers::RegisterBus& register_bus() override { return bus; }
    FakeByteChannel channel;
    FakeRegisterBus bus;
};

class NoopModel final : public sim::PhysicalModel {
public:
    [[nodiscard]] sim::ModelSchema schema() const override {
        return {"noop", {}, {}, {}};
    }
    void initialize(sim::State& state, sim::Inputs& inputs) const override {
        state.clear();
        inputs.clear();
    }
    void derivative(double, const sim::State&, const sim::Inputs&,
                    sim::State& derivative) const override {
        derivative.clear();
    }
    void outputs(double, const sim::State&, const sim::Inputs&,
                 sim::Outputs& outputs) const override {
        outputs.clear();
    }
};

std::vector<std::string> run_executor_sequence() {
    Executor executor(0, 1'000'000);
    std::vector<std::string> order;
    executor.add_task(
        "A", 2'000'000, 0, 1,
        [&order](hal::TimeNs) { order.push_back("A"); });
    executor.add_task(
        "B", 1'000'000, 0, 0,
        [&order](hal::TimeNs) { order.push_back("B"); });
    executor.add_task(
        "C", 1'000'000, 0, 0,
        [&order](hal::TimeNs) { order.push_back("C"); });
    executor.tick(0);
    executor.tick(1'000'000);
    executor.tick(2'000'000);
    return order;
}

struct LabState {
    std::vector<hal::TimeNs> task_times;
    std::vector<std::int32_t> encoder_counts;
    hal::AnalogSample analog;
    bool analog_read = false;
    std::uint16_t pwm_duty = 0;
    bool enable = false;
    bool fault = true;
    bool modbus_started = false;
    bool fault_line_high = true;
};

class VirtualLab {
public:
    VirtualLab(sim::SimulationEngine& engine, sim::TimeNs start_ns,
               sim::TimeNs step_ns, bool with_io)
        : clock_(engine),
          adc_(adc_config()),
          decoder_(peripherals::QuadratureConfig{}),
          pwm_(pwm_config()),
          gpio_(gpio_config()),
          spi_(spi_config()),
          spi_bus_(spi_),
          uart_a_(uart_config()),
          uart_b_(uart_config()),
          uart_link_(uart_a_, uart_b_),
          slave_channel_(uart_link_.b()),
          table_(modbus::controlcore_map::kInputCount,
                 modbus::controlcore_map::kHoldingCount),
          slave_(1, table_),
          adc_input_(adc_, 12, 5.0),
          encoder_input_(decoder_),
          actuation_(pwm_, 0, gpio_, 0, gpio_, 1),
          communication_(uart_link_.a(), spi_bus_),
          context_{&clock_, with_io ? &adc_input_ : nullptr, &encoder_input_,
                   with_io ? &actuation_ : nullptr,
                   with_io ? &communication_ : nullptr},
          kernel_(context_, start_ns, step_ns) {
        uart_link_.a().set_driver_enable(true);
        uart_link_.b().set_driver_enable(true);
        adc_.set_input(0, 2.5);
        gpio_.set_input(1, true);
        table_.set_input(
            static_cast<std::uint16_t>(
                modbus::controlcore_map::Input::SpeedRpm),
            modbus::controlcore_map::encode_signed(1500));
        if (with_io) {
            kernel_.add_task(
                "lab_io", 1'000'000, 0, 0,
                [this](hal::TimeNs now_ns) { io_task(now_ns); });
        } else {
            kernel_.add_task(
                "lab_encoder", 1'000'000, 0, 0,
                [this](hal::TimeNs now_ns) { encoder_task(now_ns); });
        }
    }

    void initialize() { kernel_.initialize(); }
    void step() { kernel_.step(); }

    void feed_synthetic_encoder(sim::TimeNs now_ns) {
        if (!fed_) {
            decoder_.update(false, false, false, now_ns);
            fed_ = true;
            return;
        }
        quad_state_ = (quad_state_ + 1) % 4;
        const bool a = quad_state_ == 1 || quad_state_ == 2;
        const bool b = quad_state_ == 2 || quad_state_ == 3;
        decoder_.update(a, b, false, now_ns);
    }

    void feed_outputs(const sim::SimulationEngine& engine) {
        const sim::ModelSchema& schema = engine.schema();
        if (!outputs_found_) {
            channel_a_ = find_output(schema, "encoder_channel_a");
            channel_b_ = find_output(schema, "encoder_channel_b");
            index_ = find_output(schema, "encoder_index_pulse");
            outputs_found_ = true;
        }
        decoder_.update(engine.outputs()[channel_a_] > 0.5,
                        engine.outputs()[channel_b_] > 0.5,
                        engine.outputs()[index_] > 0.5, engine.time_ns());
    }

    [[nodiscard]] LabState& state() noexcept { return state_; }
    [[nodiscard]] modbus::ModbusRtuMaster& master() noexcept {
        return master_;
    }

private:
    static peripherals::AdcConfig adc_config() {
        peripherals::AdcConfig c;
        c.channels = 2;
        c.bits = 12;
        c.reference_voltage = 5.0;
        c.conversion_time_ns = 1'000;
        return c;
    }
    static peripherals::PwmConfig pwm_config() {
        peripherals::PwmConfig c;
        c.channels = 1;
        c.frequency_hz = 20'000;
        return c;
    }
    static peripherals::GpioConfig gpio_config() {
        peripherals::GpioConfig c;
        c.pin_count = 4;
        return c;
    }
    static peripherals::SpiConfig spi_config() {
        peripherals::SpiConfig c;
        c.clock_hz = 1'000'000;
        c.mode = peripherals::SpiMode::Mode0;
        c.max_bytes = 2;
        return c;
    }
    static peripherals::UartConfig uart_config() {
        peripherals::UartConfig c;
        c.baud_rate = 115'200;
        c.data_bits = 8;
        c.parity = peripherals::UartParity::Even;
        c.stop_bits = 1;
        c.tx_fifo = 64;
        c.rx_fifo = 64;
        c.half_duplex = true;
        c.turnaround_ns = 0;
        return c;
    }
    static std::size_t find_output(const sim::ModelSchema& schema,
                                   const std::string& name) {
        for (std::size_t i = 0; i < schema.outputs.size(); ++i) {
            if (schema.outputs[i].name == name) return i;
        }
        throw std::invalid_argument("missing output: " + name);
    }

    void io_task(hal::TimeNs now_ns) {
        state_.task_times.push_back(now_ns);
        adc_.tick(now_ns);
        if (!analog_started_) {
            adc_input_.start_conversion(0);
            analog_started_ = true;
        } else {
            state_.analog_read =
                adc_input_.read(0, state_.analog) == hal::DriverError::None;
            analog_started_ = false;
        }
        hal::EncoderSample encoder;
        encoder_input_.read(encoder);
        state_.encoder_counts.push_back(encoder.count);
        pwm_.tick(now_ns);
        actuation_.pwm().set_duty_permille(500);
        actuation_.enable_line().write(true);
        bool fault_line = false;
        actuation_.fault_line().read(fault_line);
        state_.fault_line_high = fault_line;
        state_.pwm_duty = 500;
        state_.enable = true;
        if (!state_.modbus_started) {
            master_.begin_read_input_registers(1, 0, 9);
            state_.modbus_started = true;
        }
        uart_link_.tick(now_ns);
        slave_.poll(slave_channel_, now_ns);
        master_.poll(communication_.byte_channel(), now_ns);
    }

    void encoder_task(hal::TimeNs now_ns) {
        state_.task_times.push_back(now_ns);
        hal::EncoderSample encoder;
        encoder_input_.read(encoder);
        state_.encoder_counts.push_back(encoder.count);
    }

    integration::EngineClock clock_;
    peripherals::AdcPeripheral adc_;
    peripherals::QuadratureDecoder decoder_;
    peripherals::PwmPeripheral pwm_;
    peripherals::GpioPort gpio_;
    peripherals::SpiBus spi_;
    drivers::b10::SpiRegisterBus spi_bus_;
    peripherals::UartConfig uart_a_;
    peripherals::UartConfig uart_b_;
    peripherals::UartLink uart_link_;
    drivers::b10::UartByteChannel slave_channel_;
    modbus::MemoryRegisterTable table_;
    modbus::ModbusRtuSlave slave_;
    modbus::ModbusRtuMaster master_;
    integration::B10AdcInput adc_input_;
    integration::B10EncoderInput encoder_input_;
    integration::B10Actuation actuation_;
    integration::B10Communication communication_;
    hal::HardwareContext context_;
    Kernel kernel_;
    LabState state_;
    bool analog_started_ = false;
    bool fed_ = false;
    int quad_state_ = 0;
    bool outputs_found_ = false;
    std::size_t channel_a_ = 0;
    std::size_t channel_b_ = 0;
    std::size_t index_ = 0;
};

}  // namespace

TEST(executor_orders_tasks_and_rejects_invalid_timing) {
    const std::vector<std::string> first = run_executor_sequence();
    const std::vector<std::string> second = run_executor_sequence();
    CHECK(first == second);
    CHECK_NEAR(first.size(), 8, 0);  // B,C,A + B,C + B,C,A
    if (first.size() == 8) {
        CHECK(first[0] == "B");
        CHECK(first[1] == "C");
        CHECK(first[2] == "A");
        CHECK(first[5] == "B");
        CHECK(first[6] == "C");
        CHECK(first[7] == "A");
    }

    Executor invalid(0, 1'000'000);
    CHECK_THROWS_AS(
        invalid.add_task("bad", 1'500'000, 0, 0, [](hal::TimeNs) {}),
        std::invalid_argument);
    CHECK_THROWS_AS(
        invalid.add_task("bad", 2'000'000, 2'000'000, 0,
                         [](hal::TimeNs) {}),
        std::invalid_argument);
    invalid.add_task("ok", 1'000'000, 0, 0, [](hal::TimeNs) {});
    invalid.tick(0);
    CHECK_THROWS_AS(
        invalid.add_task("late", 1'000'000, 0, 0, [](hal::TimeNs) {}),
        std::logic_error);
    CHECK_THROWS_AS(invalid.tick(2'000'000), std::logic_error);
}

TEST(kernel_runs_tasks_over_hal_and_enforces_clock) {
    ManualClock clock;
    FakeAnalog analog;
    FakeEncoder encoder;
    FakeActuation actuation;
    FakeCommunication communication;
    hal::HardwareContext context{&clock, &analog, &encoder, &actuation,
                                 &communication};
    Kernel kernel(context, 0, 1'000'000);
    std::vector<hal::TimeNs> times;
    int writes = 0;
    kernel.add_task("task", 1'000'000, 0, 0,
                    [&](hal::TimeNs now) {
                        times.push_back(now);
                        hal::AnalogSample sample;
                        analog.read(0, sample);
                        hal::EncoderSample encoder_sample;
                        encoder.read(encoder_sample);
                        actuation.pwm().set_duty_permille(500);
                        actuation.enable_line().write(true);
                        bool fault = false;
                        actuation.fault_line().read(fault);
                        std::uint8_t value = 0x5A;
                        communication.byte_channel().write_byte(value);
                        ++writes;
                    });
    CHECK_THROWS_AS(kernel.step(), std::logic_error);
    kernel.initialize();
    CHECK_NEAR(times.size(), 1, 0);
    clock.now = 1'000'000;
    kernel.step();
    CHECK_NEAR(times.size(), 2, 0);
    CHECK_NEAR(times[1], 1'000'000, 0);
    CHECK_NEAR(analog.reads, 2, 0);
    CHECK_NEAR(encoder.reads, 2, 0);
    CHECK_NEAR(writes, 2, 0);
    CHECK_NEAR(actuation.pwm_.duty, 500, 0);
    CHECK(actuation.enable_.value);
    clock.now = 3'000'000;
    CHECK_THROWS_AS(kernel.step(), std::logic_error);

    hal::HardwareContext missing;
    CHECK_THROWS_AS(Kernel(missing, 0, 1'000'000), std::invalid_argument);
}

TEST(hal_adapters_report_adc_range_and_encoder_faults) {
    peripherals::AdcConfig adc_config;
    adc_config.channels = 1;
    adc_config.bits = 12;
    adc_config.reference_voltage = 5.0;
    adc_config.conversion_time_ns = 1'000;
    peripherals::AdcPeripheral adc(adc_config);
    integration::B10AdcInput input(adc, 12, 5.0);
    adc.set_input(0, 6.0);
    CHECK(input.start_conversion(0) == hal::DriverError::None);
    adc.tick(2'000);
    hal::AnalogSample sample;
    CHECK(input.read(0, sample) == hal::DriverError::OutOfRange);
    CHECK(sample.out_of_range);
    CHECK(!sample.valid);
    CHECK_NEAR(sample.raw, 4095, 0);

    peripherals::QuadratureConfig encoder_config;
    encoder_config.faults = peripherals::FaultSchedule(
        {peripherals::FaultWindow{
            peripherals::PeripheralFaultType::EncoderGlitch, 10.0, 0.0, 0.0}});
    peripherals::QuadratureDecoder decoder(encoder_config);
    integration::B10EncoderInput encoder(decoder);
    decoder.update(false, false, false, 0);
    decoder.update(true, false, false, 1'000);
    hal::EncoderSample encoder_sample;
    CHECK(encoder.read(encoder_sample) == hal::DriverError::None);
    CHECK_NEAR(encoder_sample.count, 1, 0);
    decoder.update(false, true, false, 10'000'000'000ULL);
    CHECK(encoder.read(encoder_sample) == hal::DriverError::IntegrityError);
    CHECK(!encoder_sample.valid);
}

TEST(b6_attach_adapter_drives_kernel) {
    auto model = std::make_shared<NoopModel>();
    sim::SimulationEngine engine({0, 100'000, 61}, model);
    integration::EngineClock clock(engine);
    hal::HardwareContext context{&clock, nullptr, nullptr, nullptr, nullptr};
    Kernel kernel(context, 0, 100'000);
    std::vector<hal::TimeNs> times;
    kernel.add_task("task", 1'000'000, 0, 0,
                    [&times](hal::TimeNs now) { times.push_back(now); });
    kernel.initialize();
    integration::attach_kernel_to_engine(engine, kernel, 100'000);
    engine.start();
    engine.advance(10'000'000);
    CHECK_NEAR(times.size(), 10, 0);
    if (times.size() == 10) {
        CHECK_NEAR(times.front(), 0, 0);
        CHECK_NEAR(times.back(), 9'000'000, 0);
    }

    Kernel wrong_step(context, 0, 200'000);
    CHECK_THROWS_AS(
        integration::attach_kernel_to_engine(engine, wrong_step, 100'000),
        std::invalid_argument);
}

TEST(b12_nominal_scenario_runs_with_core_kernel) {
    const scenarios::ScenarioSpec spec = scenarios::nominal_dc_motor();
    const scenarios::EvidenceRecord baseline = scenarios::run_scenario(spec);

    std::unique_ptr<VirtualLab> lab;
    const scenarios::ScenarioObserver observer =
        [&lab, &spec](sim::SimulationEngine& engine) {
            if (!lab) {
                lab = std::make_unique<VirtualLab>(
                    engine, spec.engine.start_time_ns, spec.engine.step_ns,
                    true);
                lab->feed_synthetic_encoder(engine.time_ns());
                lab->initialize();
            } else {
                lab->feed_synthetic_encoder(engine.time_ns());
                lab->step();
            }
        };
    const scenarios::EvidenceRecord observed = scenarios::run_scenario(
        spec, observer);
    CHECK(observed.passed);
    CHECK(observed.digest == baseline.digest);
    CHECK(lab != nullptr);
    if (lab == nullptr) return;

    const LabState& state = lab->state();
    CHECK(state.task_times.size() >= 50);
    CHECK(!state.encoder_counts.empty());
    if (!state.encoder_counts.empty()) {
        CHECK(state.encoder_counts.back() > 0);
    }
    CHECK(state.analog_read);
    CHECK_NEAR(state.analog.voltage, 2.5, 1e-3);
    CHECK_NEAR(state.pwm_duty, 500, 0);
    CHECK(state.enable);
    CHECK(state.fault_line_high);
    CHECK(lab->master().state() == modbus::TransactionState::Complete);
    CHECK_NEAR(lab->master().attempts(), 1, 0);
    CHECK_NEAR(lab->master().registers()[2], 1500, 0);
}

TEST(b12_encoder_fault_reaches_core_hal) {
    const scenarios::ScenarioSpec spec =
        scenarios::sensory_encoder_disconnect();
    const scenarios::EvidenceRecord baseline = scenarios::run_scenario(spec);

    std::unique_ptr<VirtualLab> lab;
    const scenarios::ScenarioObserver observer =
        [&lab, &spec](sim::SimulationEngine& engine) {
            if (!lab) {
                lab = std::make_unique<VirtualLab>(
                    engine, spec.engine.start_time_ns, spec.engine.step_ns,
                    false);
                lab->feed_outputs(engine);
                lab->initialize();
            } else {
                lab->feed_outputs(engine);
                lab->step();
            }
        };
    const scenarios::EvidenceRecord observed = scenarios::run_scenario(
        spec, observer);
    CHECK(observed.passed);
    CHECK(observed.digest == baseline.digest);
    CHECK(lab != nullptr);
    if (lab == nullptr) return;

    const std::vector<hal::TimeNs>& times = lab->state().task_times;
    const std::vector<std::int32_t>& counts = lab->state().encoder_counts;
    CHECK_NEAR(times.size(), counts.size(), 0);
    CHECK(times.size() >= 45);
    if (times.size() < 46) return;
    const auto find_count = [&counts, &times](hal::TimeNs at_ns) {
        for (std::size_t i = 0; i < times.size(); ++i) {
            if (times[i] == at_ns) return counts[i];
        }
        return std::int32_t{-1};
    };
    const std::int32_t at_10ms = find_count(10'000'000);
    const std::int32_t at_30ms = find_count(30'000'000);
    const std::int32_t at_45ms = find_count(45'000'000);
    CHECK(at_10ms > 0);
    CHECK_NEAR(at_30ms, at_45ms, 0);
}

int main() {
    for (const auto& test : registry()) {
        const int before = g_failures;
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << test.name << ": unexpected exception: "
                      << error.what() << "\n";
            ++g_failures;
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ")
                  << test.name << "\n";
    }
    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
