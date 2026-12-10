#include "controlcore/core/kernel.hpp"
#include "controlcore/integration/motion_task.hpp"
#include "controlcore/integration/virtual_hal.hpp"
#include "controlcore/motion/braking.hpp"
#include "controlcore/motion/filter.hpp"
#include "controlcore/motion/measurement.hpp"
#include "controlcore/motion/pi.hpp"
#include "controlcore/motion/reference.hpp"
#include "controlcore/motion/speed_loop.hpp"
#include "controlcore/scenarios/library.hpp"
#include "controlcore/scenarios/runner.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace controlcore::motion;
namespace hal = controlcore::hal;
namespace drivers = controlcore::drivers;
namespace sim = controlcore::sim;
namespace integration = controlcore::integration;
namespace scenarios = controlcore::scenarios;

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

constexpr double kTwoPiLocal = 6.28318530717958647692;
constexpr double kPiLocal = 3.14159265358979323846;
constexpr double kRpmToRad = kTwoPiLocal / 60.0;
constexpr double kRadToRpmLocal = 60.0 / kTwoPiLocal;

class PlantPwm final : public drivers::PwmOutput {
public:
    PlantPwm(sim::SimulationEngine& engine, std::size_t input_index,
             double bus_voltage)
        : engine_(engine), input_index_(input_index), bus_(bus_voltage) {}

    drivers::DriverError set_duty_permille(std::uint16_t duty) override {
        const double signed_duty = static_cast<double>(duty) / 500.0 - 1.0;
        engine_.set_input(input_index_, signed_duty * bus_);
        duty_ = duty;
        return drivers::DriverError::None;
    }
    drivers::DriverError set_enabled(bool enabled) override {
        enabled_ = enabled;
        return drivers::DriverError::None;
    }
    [[nodiscard]] drivers::DriverError status() const override {
        return drivers::DriverError::None;
    }
    std::uint16_t duty_ = 500;
    bool enabled_ = false;

private:
    sim::SimulationEngine& engine_;
    std::size_t input_index_;
    double bus_;
};

class PlantLine final : public drivers::DigitalLine {
public:
    drivers::DriverError write(bool high) override {
        value = high;
        return drivers::DriverError::None;
    }
    drivers::DriverError read(bool& high) override {
        high = value;
        return drivers::DriverError::None;
    }
    bool value = true;
};

class PlantActuation final : public hal::Actuation {
public:
    PlantActuation(sim::SimulationEngine& engine, std::size_t input_index,
                   double bus_voltage)
        : pwm_(engine, input_index, bus_voltage) {}
    drivers::PwmOutput& pwm() override { return pwm_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }
    PlantPwm pwm_;
    PlantLine enable_;
    PlantLine fault_;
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
        sample.count = static_cast<std::int32_t>(std::llround(
            position * counts_per_revolution_ / kTwoPiLocal));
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

std::size_t find_port(const std::vector<sim::Quantity>& ports,
                      const std::string& name) {
    for (std::size_t i = 0; i < ports.size(); ++i) {
        if (ports[i].name == name) return i;
    }
    throw std::invalid_argument("missing port: " + name);
}

struct StepMetrics {
    double overshoot = 0.0;
    double settling_s = 0.0;
    double steady_error = 0.0;
};

StepMetrics step_metrics(const std::vector<double>& speed,
                         double baseline, double target) {
    StepMetrics metrics;
    const double step = std::abs(target - baseline);
    if (speed.empty() || step <= 0.0) return metrics;
    double maximum = speed.front();
    double minimum = speed.front();
    for (double value : speed) {
        maximum = std::max(maximum, value);
        minimum = std::min(minimum, value);
    }
    if (target > baseline) {
        metrics.overshoot = std::max(0.0, maximum - target) / step;
    } else {
        metrics.overshoot = std::max(0.0, target - minimum) / step;
    }
    const double band = std::max(0.02 * std::abs(target), 1.0);
    std::size_t last_outside = 0;
    for (std::size_t i = 0; i < speed.size(); ++i) {
        if (std::abs(speed[i] - target) > band) last_outside = i;
    }
    metrics.settling_s = static_cast<double>(last_outside + 1) * 0.001;
    const std::size_t tail = speed.size() > 100 ? 100 : speed.size();
    double sum = 0.0;
    for (std::size_t i = speed.size() - tail; i < speed.size(); ++i) {
        sum += speed[i];
    }
    const double average = sum / static_cast<double>(tail);
    metrics.steady_error =
        std::abs(average - target) / std::abs(target);
    return metrics;
}

class MotionRig {
public:
    explicit MotionRig(double ramp_rate = 6000.0)
        : model_(std::make_shared<controlcore::motors::DcMotorModel>(
              scenarios::dc_motor_parameters())),
          engine_({0, 100'000, 81}, model_),
          clock_(engine_) {
        const sim::ModelSchema& schema = engine_.schema();
        const std::size_t voltage =
            find_port(schema.inputs, "armature_voltage");
        const std::size_t load =
            find_port(schema.inputs, "external_load_torque");
        const std::size_t speed = find_port(schema.states, "rotor_speed");
        const std::size_t angle = find_port(schema.states, "rotor_angle");
        speed_output_ = find_port(schema.outputs, "rotor_speed");

        const double omega = 1000.0 * kRpmToRad;
        const double torque = 0.1 + 5.0e-5 * omega;
        const double current = torque / 0.055;
        const double voltage_value = 0.055 * omega + 1.2 * current;
        engine_.set_state(speed, omega);
        engine_.set_state(angle, 0.0);
        engine_.set_input(voltage, voltage_value);
        engine_.set_input(load, 0.0);

        encoder_ = std::make_unique<PlantEncoder>(engine_, angle, 4000);
        actuation_ =
            std::make_unique<PlantActuation>(engine_, voltage, 24.0);
        context_ = hal::HardwareContext{&clock_, nullptr, encoder_.get(),
                                        actuation_.get(), nullptr};
        kernel_ = std::make_unique<controlcore::core::Kernel>(context_, 0,
                                                              100'000);
        controlcore::motion::SpeedLoopConfig loop_config;
        loop_config.reference.default_rate_rpm_s = ramp_rate;
        controlcore::motion::MtConfig mt_config;
        motion_ = std::make_unique<integration::MotionTask>(
            *encoder_, *actuation_, loop_config, mt_config, 1'000'000);
        (void)motion_->set_target_rpm(1000.0);
        (void)motion_->set_acceleration_rpm_s(ramp_rate);
        (void)motion_->set_deceleration_rpm_s(ramp_rate);
        motion_->reset_measurement(1000.0, true);
        motion_->attach_to_kernel(*kernel_, 0);
        kernel_->initialize();
        integration::attach_kernel_to_engine(engine_, *kernel_, 100'000);

        engine_.add_periodic_task(
            "record", 1'000'000, 0, 1,
            [this](sim::SimulationEngine& running) {
                speeds_.push_back(running.outputs()[speed_output_] *
                                  kRadToRpmLocal);
            });
        engine_.start();
    }

    void advance_ms(int milliseconds) {
        engine_.advance(static_cast<sim::TimeNs>(milliseconds) * 1'000'000);
    }
    void clear_samples() { speeds_.clear(); }
    void set_target(double rpm) { (void)motion_->set_target_rpm(rpm); }

    [[nodiscard]] double last_speed() const {
        return speeds_.empty() ? 0.0 : speeds_.back();
    }
    [[nodiscard]] const std::vector<double>& speeds() const {
        return speeds_;
    }
    [[nodiscard]] const integration::MotionTask& motion() const {
        return *motion_;
    }

private:
    std::shared_ptr<controlcore::motors::DcMotorModel> model_;
    sim::SimulationEngine engine_;
    integration::EngineClock clock_;
    std::size_t speed_output_ = 0;
    std::unique_ptr<PlantEncoder> encoder_;
    std::unique_ptr<PlantActuation> actuation_;
    hal::HardwareContext context_;
    std::unique_ptr<controlcore::core::Kernel> kernel_;
    std::unique_ptr<integration::MotionTask> motion_;
    std::vector<double> speeds_;
};

std::complex<double> plant_response(double omega) {
    const std::complex<double> s(0.0, omega);
    const double kt = 0.055;
    const double ke = 0.055;
    const double j = 0.0005;
    const double b = 5.0e-5;
    const double l = 0.004;
    const double r = 1.2;
    const double bus = 24.0;
    return (kt * bus) / ((j * s + b) * (l * s + r) + kt * ke);
}

std::complex<double> filter_response(double omega) {
    const std::complex<double> s(0.0, omega);
    const double wc = kTwoPiLocal * 20.0;
    const double sqrt2 = 1.41421356237309504880;
    return wc * wc / (s * s + sqrt2 * wc * s + wc * wc);
}

std::complex<double> open_loop(double omega) {
    const std::complex<double> s(0.0, omega);
    const std::complex<double> pi = 0.0150 + 0.0785 / s;
    return pi * plant_response(omega) * filter_response(omega);
}

}  // namespace

TEST(filter_pi_and_reference_contracts) {
    Butterworth2 filter(20.0, 0.001);
    filter.reset(1.0);
    CHECK_NEAR(filter.update(1.0), 1.0, 1e-12);
    const std::complex<double> z =
        std::exp(std::complex<double>(0.0, 43.0 * 0.001));
    const std::complex<double> h =
        (filter.b0() + filter.b1() / z + filter.b2() / (z * z)) /
        (1.0 + filter.a1() / z + filter.a2() / (z * z));
    const double filter_phase = std::arg(h) * 180.0 / kPiLocal;
    CHECK(filter_phase > -30.0);
    CHECK(filter_phase < -27.0);

    PiConfig pi_config;
    PiController pi(pi_config);
    const PiOutput first = pi.update(100.0, 0.001);
    CHECK(first.saturated);
    CHECK_NEAR(first.value, 1.0, 1e-12);
    for (int i = 0; i < 100; ++i) pi.update(100.0, 0.001);
    CHECK(pi.integrator() < 1.2);
    const PiOutput reverse = pi.update(-100.0, 0.001);
    CHECK(reverse.value < first.value);

    ReferenceConfig reference_config;
    reference_config.validate();
    EnvelopeParameters envelope;
    MotionEnvelope envelope_model(envelope);
    CHECK(envelope_model.maximum_acceleration_rpm_s(1000.0) > 6000.0);
    CHECK(envelope_model.maximum_acceleration_rpm_s(3000.0) < 6000.0);
    double limited_duty = 1.0;
    CHECK(envelope_model.limit_duty(limited_duty, 0.0));
    CHECK_NEAR(limited_duty, 0.5, 1e-12);

    ReferenceRamp ramp(reference_config, envelope, 0.0);
    CHECK(ramp.set_target_rpm(3000.0) == drivers::DriverError::None);
    CHECK(ramp.set_target_rpm(4000.0) == drivers::DriverError::OutOfRange);
    for (int i = 0; i < 100; ++i) ramp.update(0.001, 0.0);
    CHECK(ramp.reference_rpm() > 0.0);
    CHECK(ramp.reference_rpm() <= 3000.0);

    ReferenceRamp inversion(reference_config, envelope, 1000.0);
    CHECK(inversion.set_acceleration_rpm_s(6000.0) ==
          drivers::DriverError::None);
    CHECK(inversion.set_deceleration_rpm_s(6000.0) ==
          drivers::DriverError::None);
    CHECK(inversion.set_target_rpm(-1000.0) == drivers::DriverError::None);
    double previous = inversion.reference_rpm();
    bool saw_zero = false;
    bool direct_jump = false;
    for (int i = 0; i < 500; ++i) {
        inversion.update(0.001, 0.0);
        const double current = inversion.reference_rpm();
        if (current == 0.0) saw_zero = true;
        if (previous > 0.0 && current < 0.0) direct_jump = true;
        if (current > previous) direct_jump = true;
        previous = current;
    }
    CHECK(saw_zero);
    CHECK(!direct_jump);
    CHECK_NEAR(inversion.reference_rpm(), -1000.0, 1e-9);
}

TEST(envelope_and_supervisor_limits_correct_speed_integrator) {
    SpeedLoopConfig config;
    config.pi = PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
    config.reference.maximum_speed_rpm = 3000.0;
    config.reference.default_rate_rpm_s = 1000.0;
    config.reference.maximum_rate_rpm_s = 6000.0;
    config.envelope.current_limit = 10.0;
    SpeedLoop loop(config);
    (void)loop.set_acceleration_rpm_s(6000.0);
    (void)loop.set_target_rpm(3000.0);

    SpeedLoopOutput output;
    for (int k = 0; k < 1000; ++k) {
        output = loop.update(0.0, true, 0.001);
    }
    CHECK(output.envelope_limited);
    CHECK_NEAR(output.signed_duty, 0.5, 1e-12);
    // The PI alone would settle near -3.71 (its own +/-1 limit); the envelope
    // correction must move the integrator to the applied duty minus the
    // proportional term, about -4.21.
    CHECK(loop.pi().integrator() < -4.0);

    // Remove the demand and keep the measured speed at zero. The reference
    // ramps back and the integrator must leave the windup region and settle at
    // the active lower envelope bound, not remain at the saturated value.
    (void)loop.set_target_rpm(0.0);
    for (int k = 0; k < 3000; ++k) {
        output = loop.update(0.0, true, 0.001);
    }
    CHECK(std::abs(loop.pi().integrator()) <= 0.6);
    CHECK(std::abs(output.signed_duty) <= 0.5 + 1e-12);

    // The B15 hook uses the same tracking time and corrects the integrator
    // when supervision authorizes a smaller duty than the loop requested.
    const double before = loop.pi().integrator();
    loop.apply_external_duty_limit(0.0, 0.4, 0.001);
    CHECK(loop.pi().integrator() < before);
}

TEST(braking_coordinator_requires_sink_and_bus_management) {
    BrakingCoordinator coordinator;
    BrakingOptions options;
    options.dynamic_available = true;
    auto decision = coordinator.decide(true, false, options);
    CHECK(decision.mode == BrakingMode::Dynamic);
    CHECK(decision.enable_brake);
    CHECK(decision.allow_regeneration);

    options.regenerative_requested = true;
    options.dynamic_available = false;
    decision = coordinator.decide(true, false, options);
    CHECK(decision.mode == BrakingMode::Freewheel);
    CHECK(!decision.enable_brake);
    CHECK(!decision.allow_regeneration);
    CHECK(decision.status == drivers::DriverError::Unsupported);

    options.absorber_available = true;
    decision = coordinator.decide(true, false, options);
    CHECK(decision.mode == BrakingMode::Regenerative);
    CHECK(decision.enable_brake);
    CHECK(decision.allow_regeneration);

    options = BrakingOptions{};
    decision = coordinator.decide(false, false, options);
    CHECK(decision.mode == BrakingMode::None);
    CHECK(decision.allow_regeneration);

    options.dynamic_available = false;
    decision = coordinator.decide(false, true, options);
    CHECK(decision.mode == BrakingMode::Freewheel);
    CHECK(!decision.allow_regeneration);
}

TEST(mt_measurement_validity_and_obsolescence) {
    MtConfig config;
    config.window_ns = 5'000'000;
    config.timeout_ns = 20'000'000;
    MtSpeedEstimator estimator(config);
    estimator.reset();
    SpeedMeasurement measurement;
    for (int i = 0; i <= 50; ++i) {
        const double t = static_cast<double>(i) * 1.0e-3;
        const std::int32_t count = static_cast<std::int32_t>(
            std::llround(1000.0 * 4000.0 / 60.0 * t));
        measurement = estimator.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, count);
    }
    CHECK(measurement.valid);
    CHECK_NEAR(measurement.speed_rpm, 1000.0, 20.0);
    CHECK(measurement.resolution_rpm > 0.0);

    MtSpeedEstimator reverse(config);
    reverse.reset();
    for (int i = 0; i <= 50; ++i) {
        const double t = static_cast<double>(i) * 1.0e-3;
        const std::int32_t count = static_cast<std::int32_t>(
            std::llround(-1000.0 * 4000.0 / 60.0 * t));
        measurement = reverse.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, count);
    }
    CHECK(measurement.valid);
    CHECK(measurement.speed_rpm < 0.0);
    CHECK_NEAR(measurement.speed_rpm, -1000.0, 20.0);

    MtSpeedEstimator stopped(config);
    stopped.reset();
    for (int i = 0; i <= 30; ++i) {
        measurement = stopped.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, 100);
    }
    CHECK(!measurement.valid);
    CHECK(measurement.status == MeasurementStatus::NoEdges ||
          measurement.status == MeasurementStatus::BelowResolution ||
          measurement.status == MeasurementStatus::Stale);

    MtSpeedEstimator stale(config);
    stale.reset();
    std::int32_t last_count = 0;
    for (int i = 0; i <= 10; ++i) {
        const double t = static_cast<double>(i) * 1.0e-3;
        last_count = static_cast<std::int32_t>(
            std::llround(1000.0 * 4000.0 / 60.0 * t));
        measurement = stale.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, last_count);
    }
    for (int i = 11; i <= 40; ++i) {
        measurement = stale.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, last_count);
    }
    CHECK(!measurement.valid);
    CHECK(measurement.status == MeasurementStatus::Stale);

    MtSpeedEstimator seeded(config);
    seeded.reset(1000.0, true);
    measurement = seeded.update(0, 0);
    CHECK(measurement.valid);
    CHECK_NEAR(measurement.speed_rpm, 1000.0, 1e-12);
}

TEST(mt_measurement_wraps_signed_counter_over_three_hours) {
    MtConfig config;
    config.counts_per_revolution = 4000;
    config.window_ns = 5'000'000;
    config.timeout_ns = 20'000'000;
    config.maximum_speed_rpm = 3300.0;
    MtSpeedEstimator estimator(config);
    estimator.reset();

    constexpr double rpm = 3000.0;
    constexpr hal::TimeNs step_ns = 1'000'000;
    constexpr hal::TimeNs duration_ns = 3LL * 3600LL * 1'000'000'000LL;
    const double counts_per_ns = rpm / 60.0 * 4000.0 * 1.0e-9;
    const std::int32_t start =
        std::numeric_limits<std::int32_t>::max() - 200'000;
    bool crossed = false;
    SpeedMeasurement measurement;
    for (hal::TimeNs now = 0; now <= duration_ns; now += step_ns) {
        const auto advanced = static_cast<std::int64_t>(
            std::llround(counts_per_ns * static_cast<double>(now)));
        const std::int32_t count = static_cast<std::int32_t>(
            static_cast<std::uint32_t>(start) +
            static_cast<std::uint32_t>(advanced));
        if (count < 0) crossed = true;
        measurement = estimator.update(now, count);
    }
    CHECK(crossed);
    CHECK(measurement.valid);
    CHECK(measurement.direction == 1);
    CHECK_NEAR(measurement.speed_rpm, rpm, 0.02 * rpm);
}

TEST(mt_measurement_reversal_and_zero_net_window) {
    MtConfig config;
    config.counts_per_revolution = 4000;
    config.window_ns = 5'000'000;
    config.timeout_ns = 20'000'000;
    config.maximum_speed_rpm = 3300.0;

    MtSpeedEstimator estimator(config);
    estimator.reset();
    SpeedMeasurement measurement;
    for (int i = 0; i <= 20; ++i) {
        measurement = estimator.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, i * 200);
    }
    CHECK(measurement.valid);
    CHECK(measurement.direction == 1);
    CHECK(measurement.speed_rpm > 0.0);
    for (int i = 21; i <= 40; ++i) {
        measurement = estimator.update(
            static_cast<hal::TimeNs>(i) * 1'000'000,
            (20 - (i - 20)) * 200);
    }
    CHECK(measurement.valid);
    CHECK(measurement.direction == -1);
    CHECK(measurement.speed_rpm < 0.0);

    // Reversal inside one window: the net delta is still positive.
    MtSpeedEstimator partial(config);
    partial.reset();
    const int partial_counts[] = {0, 100, 200, 300, 250, 200};
    for (int i = 0; i <= 5; ++i) {
        measurement = partial.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, partial_counts[i]);
    }
    CHECK(measurement.valid);
    CHECK(measurement.direction == 1);
    CHECK(measurement.speed_rpm > 0.0);

    // A window whose net delta is zero reports zero speed and no direction.
    MtSpeedEstimator zero_net(config);
    zero_net.reset();
    const int zero_counts[] = {0, 100, 200, 100, 0, 100};
    for (int i = 0; i <= 5; ++i) {
        measurement = zero_net.update(
            static_cast<hal::TimeNs>(i) * 1'000'000, zero_counts[i]);
    }
    CHECK(measurement.valid);
    CHECK(measurement.direction == 0);
    CHECK_NEAR(measurement.speed_rpm, 0.0, 1.0e-12);
}

TEST(braking_policy_respects_absorber_and_power_flow) {
    EnvelopeParameters envelope;
    BrakingPolicy policy(envelope);
    BrakingOptions options;
    // Positive duty at 1000 rpm still produces negative shaft power because
    // the back-emf exceeds the applied voltage.
    BrakingDecision decision = policy.decide(1000.0, 0.2, options);
    CHECK(decision.mode == BrakingMode::Dynamic);
    options.regenerative_requested = true;
    decision = policy.decide(1000.0, -0.2, options);
    CHECK(decision.mode == BrakingMode::Freewheel);
    CHECK(decision.status == drivers::DriverError::Unsupported);
    options.absorber_available = true;
    decision = policy.decide(1000.0, -0.2, options);
    CHECK(decision.mode == BrakingMode::Regenerative);
    options.regenerative_requested = false;
    options.absorber_available = false;
    decision = policy.decide(3000.0, -0.2, options);
    CHECK(decision.mode == BrakingMode::Dynamic);
    CHECK(decision.requires_current_limit);
}

TEST(stability_margins_meet_approved_thresholds) {
    double gain_crossover = 0.0;
    double phase_margin = 0.0;
    double magnitude = 1.0;
    double previous_magnitude = 0.0;
    double previous_omega = 0.0;
    for (int i = 1; i <= 100000; ++i) {
        const double omega = std::pow(10.0, -1.0 + 7.0 * i / 100000.0);
        magnitude = std::abs(open_loop(omega));
        if (previous_magnitude > 1.0 && magnitude <= 1.0) {
            double lo = previous_omega;
            double hi = omega;
            for (int k = 0; k < 60; ++k) {
                const double mid = 0.5 * (lo + hi);
                if (std::abs(open_loop(mid)) > 1.0) {
                    lo = mid;
                } else {
                    hi = mid;
                }
            }
            gain_crossover = 0.5 * (lo + hi);
            const double phase =
                std::arg(open_loop(gain_crossover)) * 180.0 / kPiLocal;
            phase_margin = 180.0 + phase;
            break;
        }
        previous_magnitude = magnitude;
        previous_omega = omega;
    }
    CHECK(gain_crossover > 0.0);
    CHECK(phase_margin >= 45.0);
    CHECK(phase_margin <= 90.0);

    double phase_crossover = 0.0;
    double previous_phase = 0.0;
    double previous_frequency = 0.0;
    bool have_previous = false;
    for (int i = 1; i <= 200000; ++i) {
        const double omega = std::pow(10.0, -1.0 + 7.0 * i / 200000.0);
        double phase =
            std::arg(open_loop(omega)) * 180.0 / kPiLocal;
        while (have_previous && phase - previous_phase > 180.0) phase -= 360.0;
        while (have_previous && phase - previous_phase < -180.0) phase += 360.0;
        if (have_previous && previous_phase > -180.0 && phase <= -180.0) {
            double lo = previous_frequency;
            double hi = omega;
            for (int k = 0; k < 60; ++k) {
                const double mid = 0.5 * (lo + hi);
                if (open_loop(mid).imag() > 0.0) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            phase_crossover = 0.5 * (lo + hi);
            break;
        }
        previous_phase = phase;
        previous_frequency = omega;
        have_previous = true;
    }
    CHECK(phase_crossover > 0.0);
    const double gain_margin =
        -20.0 * std::log10(std::abs(open_loop(phase_crossover)));
    CHECK(gain_margin >= 6.0);
    CHECK(gain_margin <= 30.0);
}

TEST(closed_loop_speed_steps_meet_metrics) {
    MotionRig rig(1000.0);
    rig.advance_ms(1500);
    const double baseline = rig.last_speed();
    rig.clear_samples();
    rig.set_target(1100.0);
    rig.advance_ms(2000);
    const StepMetrics small =
        step_metrics(rig.speeds(), baseline, 1100.0);
    CHECK(small.overshoot <= 0.10);
    CHECK(small.settling_s <= 2.0);
    CHECK(small.steady_error <= 0.01);

    MotionRig large;
    large.advance_ms(600);
    const double large_baseline = large.last_speed();
    large.clear_samples();
    large.set_target(3000.0);
    large.advance_ms(2000);
    const StepMetrics big =
        step_metrics(large.speeds(), large_baseline, 3000.0);
    CHECK(big.overshoot <= 0.10);
    CHECK(big.settling_s <= 2.0);
    CHECK(big.steady_error <= 0.01);
}

TEST(b12_encoder_disconnect_invalidates_mt_measurement) {
    const scenarios::ScenarioSpec spec =
        scenarios::sensory_encoder_disconnect();
    const scenarios::EvidenceRecord baseline = scenarios::run_scenario(spec);
    MtConfig config;
    config.window_ns = 5'000'000;
    config.timeout_ns = 20'000'000;
    MtSpeedEstimator estimator(config);
    bool found = false;
    std::size_t count_index = 0;
    SpeedMeasurement measurement;
    const scenarios::ScenarioObserver observer =
        [&](sim::SimulationEngine& engine) {
            const sim::ModelSchema& schema = engine.schema();
            if (!found) {
                for (std::size_t i = 0; i < schema.outputs.size(); ++i) {
                    if (schema.outputs[i].name == "encoder_count") {
                        count_index = i;
                        found = true;
                    }
                }
            }
            const std::int32_t count = static_cast<std::int32_t>(
                std::llround(engine.outputs()[count_index]));
            measurement = estimator.update(engine.time_ns(), count);
        };
    const scenarios::EvidenceRecord observed =
        scenarios::run_scenario(spec, observer);
    CHECK(observed.passed);
    CHECK(observed.digest == baseline.digest);
    CHECK(found);
    CHECK(!measurement.valid);
    CHECK(measurement.status == MeasurementStatus::Stale ||
          measurement.status == MeasurementStatus::BelowResolution);
}

TEST(direction_inversion_crosses_zero_and_settles) {
    MotionRig rig;
    rig.advance_ms(600);
    const double baseline = rig.last_speed();
    rig.clear_samples();
    rig.set_target(-1000.0);
    rig.advance_ms(2000);
    const std::vector<double>& speeds = rig.speeds();
    CHECK(!speeds.empty());
    if (!speeds.empty()) {
        CHECK(speeds.back() < 0.0);
        const StepMetrics metrics =
            step_metrics(speeds, baseline, -1000.0);
        CHECK(metrics.overshoot <= 0.10);
        CHECK(metrics.settling_s <= 2.0);
        CHECK(metrics.steady_error <= 0.01);
    }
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
