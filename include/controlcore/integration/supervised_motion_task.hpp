#pragma once

#include "controlcore/core/kernel.hpp"
#include "controlcore/hal/hardware.hpp"
#include "controlcore/integration/motion_task.hpp"
#include "controlcore/protection/sensor_health.hpp"
#include "controlcore/protection/supervisor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::integration {

// Virtual-bench sensor map. Channels are indexes of the HAL AnalogInput; the
// scaling turns a sample voltage into engineering units. Component selection
// and final signal conditioning belong to B22.
// Read-only engineering values produced by the B14/B15 cycle. B19 publishes
// them to the communication layer; this snapshot has no control authority.
struct MeasurementSnapshot {
    double speed_rpm = 0.0;
    bool speed_valid = false;
    double reference_rpm = 0.0;
    double target_rpm = 0.0;
    double duty = 0.0;
    double bus_voltage_v = 0.0;
    bool bus_valid = false;
    double current_a = 0.0;
    bool current_valid = false;
    double motor_temperature_c = 0.0;
    bool motor_temperature_valid = false;
    double power_temperature_c = 0.0;
    bool power_temperature_valid = false;
};

struct SupervisionSensorConfig {
    int bus_voltage_channel = 0;
    double bus_voltage_scale = 1.0;
    int current_channel = 1;
    double current_scale = 1.0;
    int motor_temperature_channel = -1;
    double motor_temperature_scale = 1.0;
    double motor_temperature_offset_c = 0.0;
    int power_temperature_channel = -1;
    double power_temperature_scale = 1.0;
    double power_temperature_offset_c = 0.0;

    void validate() const {
        if (bus_voltage_channel < -1 || current_channel < -1 ||
            motor_temperature_channel < -1 ||
            power_temperature_channel < -1) {
            throw std::invalid_argument("invalid supervision channel");
        }
        const double scales[] = {bus_voltage_scale, current_scale,
                                 motor_temperature_scale,
                                 power_temperature_scale,
                                 motor_temperature_offset_c,
                                 power_temperature_offset_c};
        for (double value : scales) {
            if (!std::isfinite(value)) {
                throw std::invalid_argument("invalid supervision scaling");
            }
        }
    }
};

// Composes the B14 speed loop with the B15 protection supervisor at the 1 ms
// task cadence. B14 writes the regulation duty first; B15 then has priority:
// it can limit the duty, request a controlled stop, or remove power. Invalid
// measurements are never replaced by synthetic values. B15 never enables
// power or restarts motion; those remain B16 responsibilities.
class SupervisedMotionTask {
public:
    SupervisedMotionTask(hal::EncoderInput& encoder, hal::Actuation& actuation,
                         hal::AnalogInput& analog,
                         motion::SpeedLoopConfig loop_config,
                         motion::MtConfig measurement_config,
                         protection::ProtectionThresholds thresholds = {},
                         SupervisionSensorConfig sensors = {},
                         hal::TimeNs period_ns = 1'000'000,
                         double open_loop_duty = 0.15,
                         protection::SensorHealthConfig health_config = {})
        : motion_(encoder, actuation, std::move(loop_config),
                  std::move(measurement_config), period_ns, open_loop_duty),
          analog_(analog),
          actuation_(actuation),
          sensors_(std::move(sensors)),
          supervisor_(std::move(thresholds)),
          health_(std::move(health_config)),
          period_ns_(period_ns) {
        sensors_.validate();
        if (period_ns_ <= 0) {
            throw std::invalid_argument("invalid supervision period");
        }
    }

    drivers::DriverError set_target_rpm(double rpm) {
        if (!status_.motion_permitted) {
            return drivers::DriverError::ProtectionActive;
        }
        return motion_.set_target_rpm(rpm);
    }

    drivers::DriverError set_acceleration_rpm_s(double rpm_s) {
        if (!status_.motion_permitted) {
            return drivers::DriverError::ProtectionActive;
        }
        return motion_.set_acceleration_rpm_s(rpm_s);
    }

    drivers::DriverError set_deceleration_rpm_s(double rpm_s) {
        if (!status_.motion_permitted) {
            return drivers::DriverError::ProtectionActive;
        }
        return motion_.set_deceleration_rpm_s(rpm_s);
    }

    void set_absorber_available(bool available) noexcept {
        motion_.set_absorber_available(available);
    }
    void set_dynamic_available(bool available) noexcept {
        motion_.set_dynamic_available(available);
    }
    void set_regenerative_requested(bool requested) noexcept {
        motion_.set_regenerative_requested(requested);
    }
    void set_external_stop(bool requested) noexcept {
        external_stop_request_ = requested;
    }

    // B17 application points. The caller enforces the criticality/state matrix.
    bool apply_thresholds(const protection::ProtectionThresholds& thresholds) {
        return supervisor_.apply_thresholds(thresholds);
    }
    bool apply_loop_config(motion::SpeedLoopConfig config) {
        return motion_.apply_loop_config(std::move(config));
    }
    [[nodiscard]] const protection::ProtectionThresholds& thresholds()
        const noexcept {
        return supervisor_.thresholds();
    }
    [[nodiscard]] const motion::SpeedLoopConfig& loop_config() const noexcept {
        return motion_.loop_config();
    }

    void reset_measurement(double seeded_rpm = 0.0,
                           bool seeded_valid = false) {
        motion_.reset_measurement(seeded_rpm, seeded_valid);
    }

    drivers::DriverError update(hal::TimeNs now_ns) {
        const drivers::DriverError motion_error = motion_.update(now_ns);

        hal::TimeNs dt_ns = 0;
        if (initialized_ && now_ns > last_update_ns_) {
            dt_ns = now_ns - last_update_ns_;
        }
        last_update_ns_ = now_ns;
        initialized_ = true;
        const double dt_s = static_cast<double>(dt_ns) * 1.0e-9;

        const protection::SupervisionInputs inputs =
            build_inputs(now_ns, dt_s, motion_error);
        status_ = supervisor_.update(inputs);
        apply_status(dt_s);

        if (status_.trip || status_.stop_requested) {
            return drivers::DriverError::ProtectionActive;
        }
        if (motion_error != drivers::DriverError::None &&
            motion_error != drivers::DriverError::NotReady) {
            return motion_error;
        }
        return drivers::DriverError::None;
    }

    drivers::DriverError reset(hal::TimeNs now_ns) {
        hal::TimeNs dt_ns = 0;
        if (initialized_ && now_ns > last_update_ns_) {
            dt_ns = now_ns - last_update_ns_;
        }
        last_update_ns_ = now_ns;
        const protection::SupervisionInputs inputs = build_inputs(
            now_ns, static_cast<double>(dt_ns) * 1.0e-9,
            drivers::DriverError::None);
        if (!supervisor_.reset(inputs)) {
            return drivers::DriverError::ProtectionActive;
        }
        (void)actuation_.fault_line().write(false);
        motion_.force_reference(0.0);
        status_ = supervisor_.output();
        return drivers::DriverError::None;
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "supervised_motion", period_ns_, 0, priority,
            [this](hal::TimeNs now_ns) { (void)update(now_ns); });
    }

    [[nodiscard]] const protection::ProtectionOutput& status() const noexcept {
        return status_;
    }
    [[nodiscard]] const protection::ProtectionSupervisor& supervisor()
        const noexcept {
        return supervisor_;
    }
    [[nodiscard]] const protection::SensorHealthMonitor& health()
        const noexcept {
        return health_;
    }
    [[nodiscard]] const motion::SpeedMeasurement& measurement() const noexcept {
        return motion_.measurement();
    }
    [[nodiscard]] const MeasurementSnapshot& measurements() const noexcept {
        return measurements_;
    }
    [[nodiscard]] const motion::SpeedLoopOutput& output() const noexcept {
        return motion_.output();
    }
    [[nodiscard]] const MotionTask& motion() const noexcept { return motion_; }
    [[nodiscard]] hal::TimeNs period_ns() const noexcept { return period_ns_; }

private:
    struct ChannelRead {
        bool read_ok = false;
        hal::AnalogSample sample{};
    };

    [[nodiscard]] ChannelRead read_sample(int channel, bool started) {
        ChannelRead result;
        // A channel that was not started in the previous cycle has no
        // completed conversion. It is reported as not-ok instead of reading
        // whatever stale value the adapter still holds.
        if (channel < 0 || !started) return result;
        result.read_ok =
            analog_.read(channel, result.sample) == drivers::DriverError::None;
        return result;
    }

    static protection::SampleView sample_view(const hal::AnalogSample& sample,
                                              double scale, double offset) {
        protection::SampleView view;
        view.raw = sample.raw;
        view.value = sample.voltage * scale + offset;
        view.valid = sample.valid;
        view.out_of_range = sample.out_of_range;
        view.saturated = sample.saturated;
        return view;
    }

    // Each configured channel is started explicitly once per 1 ms cycle and
    // its completed conversion is read on the next cycle. A channel shared by
    // two sensors is converted once and both consumers use that sample. The
    // start result is kept per channel so a failed or absent conversion is
    // reported invalid instead of reusing an older sample.
    void start_sampling() {
        const std::array<int, kSensorCount> channels{
            sensors_.bus_voltage_channel, sensors_.current_channel,
            sensors_.motor_temperature_channel,
            sensors_.power_temperature_channel};
        for (std::size_t i = 0; i < kSensorCount; ++i) {
            sampling_started_[i] = false;
            const int channel = channels[i];
            if (channel < 0) continue;
            bool shared = false;
            for (std::size_t j = 0; j < i; ++j) {
                if (channels[j] == channel) {
                    sampling_started_[i] = sampling_started_[j];
                    shared = true;
                    break;
                }
            }
            if (shared) continue;
            sampling_started_[i] =
                analog_.start_conversion(channel) == drivers::DriverError::None;
        }
    }

    [[nodiscard]] bool any_sampling_started() const noexcept {
        for (bool started : sampling_started_) {
            if (started) return true;
        }
        return false;
    }

    enum SensorSlot : std::size_t {
        kBus = 0,
        kCurrent,
        kMotorTemperature,
        kPowerTemperature,
        kSensorCount
    };

    [[nodiscard]] protection::SupervisionInputs build_inputs(
        hal::TimeNs now_ns, double dt_s,
        drivers::DriverError motion_error) {
        protection::SupervisionInputs inputs;
        inputs.now_ns = now_ns;

        const motion::SpeedMeasurement& measurement = motion_.measurement();
        inputs.speed_valid = measurement.valid;
        inputs.speed_rpm = measurement.speed_rpm;
        const double duty = motion_.output().signed_duty;
        const bool command_saturated =
            motion_.output().saturated || motion_.output().envelope_limited ||
            status_.current_limited;

        if (any_sampling_started()) {
            const ChannelRead bus = read_sample(
                sensors_.bus_voltage_channel, sampling_started_[kBus]);
            const protection::SampleView bus_view = sample_view(
                bus.sample, sensors_.bus_voltage_scale, 0.0);
            inputs.bus_valid =
                health_.update_bus(now_ns, bus.read_ok, bus_view) ==
                protection::SampleStatus::Fresh;
            inputs.bus_voltage_v = bus_view.value;

            const ChannelRead current = read_sample(
                sensors_.current_channel, sampling_started_[kCurrent]);
            const protection::SampleView current_view = sample_view(
                current.sample, sensors_.current_scale, 0.0);
            inputs.current_valid =
                health_.update_current(
                    now_ns, current.read_ok, current_view, inputs.bus_valid,
                    inputs.bus_voltage_v, inputs.speed_valid,
                    inputs.speed_rpm, duty, command_saturated) ==
                protection::SampleStatus::Fresh;
            inputs.current_a = current_view.value;

            const ChannelRead motor = read_sample(
                sensors_.motor_temperature_channel,
                sampling_started_[kMotorTemperature]);
            const protection::SampleView motor_view = sample_view(
                motor.sample, sensors_.motor_temperature_scale,
                sensors_.motor_temperature_offset_c);
            inputs.motor_temperature_valid =
                health_.update_motor_temperature(now_ns, motor.read_ok,
                                                motor_view) ==
                protection::SampleStatus::Fresh;
            inputs.motor_temperature_c = motor_view.value;

            const ChannelRead power = read_sample(
                sensors_.power_temperature_channel,
                sampling_started_[kPowerTemperature]);
            const protection::SampleView power_view = sample_view(
                power.sample, sensors_.power_temperature_scale,
                sensors_.power_temperature_offset_c);
            inputs.power_temperature_valid =
                health_.update_power_temperature(now_ns, power.read_ok,
                                                power_view) ==
                protection::SampleStatus::Fresh;
            inputs.power_temperature_c = power_view.value;
        }

        if (inputs.bus_valid && last_bus_valid_ && dt_s > 0.0) {
            inputs.bus_derivative_v_s =
                (inputs.bus_voltage_v - last_bus_voltage_) / dt_s;
            inputs.bus_derivative_valid = true;
        }
        if (inputs.bus_valid) {
            last_bus_voltage_ = inputs.bus_voltage_v;
            last_bus_valid_ = true;
        } else {
            last_bus_valid_ = false;
        }

        // A stale measurement is not, by itself, an encoder I/O error: it is
        // expected at standstill. Feedback loss is decided from motion being
        // expected and the measurement being invalid.
        inputs.encoder_error =
            motion_error == drivers::DriverError::IntegrityError ||
            motion_error == drivers::DriverError::CrcError ||
            motion_error == drivers::DriverError::IoError;
        if (inputs.speed_valid && last_speed_valid_ && dt_s > 0.0) {
            inputs.measured_acceleration_rpm_s =
                (inputs.speed_rpm - last_speed_rpm_) / dt_s;
            inputs.acceleration_valid = true;
        }
        if (inputs.speed_valid) {
            last_speed_rpm_ = inputs.speed_rpm;
            last_speed_valid_ = true;
        } else {
            last_speed_valid_ = false;
        }

        inputs.reference_rpm = motion_.loop().reference_rpm();
        inputs.profile_accel_rpm_s = std::max(
            std::abs(motion_.loop().ramp().acceleration_rpm_s()),
            std::abs(motion_.loop().ramp().deceleration_rpm_s()));
        inputs.internal_fault =
            motion_error == drivers::DriverError::Internal ||
            motion_error == drivers::DriverError::InvalidArgument ||
            actuation_.pwm().status() != drivers::DriverError::None;

        bool enable_high = false;
        const drivers::DriverError readback =
            actuation_.enable_line().read(enable_high);
        inputs.enable_readback_ok =
            readback == drivers::DriverError::None && disable_verified_;
        inputs.power_enabled_feedback =
            readback == drivers::DriverError::None && enable_high;
        inputs.external_stop_request = external_stop_request_;

        measurements_.speed_rpm = inputs.speed_rpm;
        measurements_.speed_valid = inputs.speed_valid;
        measurements_.reference_rpm = inputs.reference_rpm;
        measurements_.target_rpm = motion_.loop().target_rpm();
        measurements_.duty = duty;
        measurements_.bus_voltage_v = inputs.bus_voltage_v;
        measurements_.bus_valid = inputs.bus_valid;
        measurements_.current_a = inputs.current_a;
        measurements_.current_valid = inputs.current_valid;
        measurements_.motor_temperature_c = inputs.motor_temperature_c;
        measurements_.motor_temperature_valid =
            inputs.motor_temperature_valid;
        measurements_.power_temperature_c = inputs.power_temperature_c;
        measurements_.power_temperature_valid =
            inputs.power_temperature_valid;

        start_sampling();
        return inputs;
    }

    void apply_status(double dt_s) {
        if (status_.disable_power) {
            motion_.force_reference(0.0);
            (void)actuation_.pwm().set_duty_permille(500);
            (void)actuation_.pwm().set_enabled(false);
            (void)actuation_.enable_line().write(false);
            bool high = false;
            const drivers::DriverError readback =
                actuation_.enable_line().read(high);
            disable_verified_ =
                readback == drivers::DriverError::None && !high;
            (void)actuation_.fault_line().write(true);
            return;
        }
        disable_verified_ = true;
        if (status_.current_limited) {
            const double requested = motion_.output().signed_duty;
            const double limited = std::clamp(
                requested, status_.duty_lower, status_.duty_upper);
            if (dt_s > 0.0 && limited != requested) {
                motion_.apply_external_duty_limit(limited, requested, dt_s);
            }
            const std::uint16_t permille = static_cast<std::uint16_t>(
                std::lround(std::clamp((limited + 1.0) * 500.0, 0.0, 1000.0)));
            (void)actuation_.pwm().set_duty_permille(permille);
        }
        if (status_.stop_requested) {
            (void)motion_.set_target_rpm(0.0);
        }
        (void)actuation_.fault_line().write(status_.trip);
    }

    MotionTask motion_;
    hal::AnalogInput& analog_;
    hal::Actuation& actuation_;
    SupervisionSensorConfig sensors_;
    protection::ProtectionSupervisor supervisor_;
    protection::SensorHealthMonitor health_;
    hal::TimeNs period_ns_;
    protection::ProtectionOutput status_{};
    MeasurementSnapshot measurements_{};

    bool initialized_ = false;
    hal::TimeNs last_update_ns_ = 0;
    bool last_bus_valid_ = false;
    double last_bus_voltage_ = 0.0;
    bool last_speed_valid_ = false;
    double last_speed_rpm_ = 0.0;
    bool external_stop_request_ = false;
    bool disable_verified_ = true;
    std::array<bool, kSensorCount> sampling_started_{};
};

}  // namespace controlcore::integration
