#pragma once

#include "controlcore/config/manager.hpp"
#include "controlcore/core/kernel.hpp"
#include "controlcore/integration/control_task.hpp"

#include <cmath>
#include <cstdint>
#include <utility>

namespace controlcore::integration {

// Adapts the B17 validated configuration to the live B14/B15/B16 composition.
// It applies thresholds, tuning and the process reference envelope, then reads
// them back for verification. Validity is always propagated to B16.
class ControlTaskRuntimeTarget final : public config::RuntimeConfigurationTarget {
public:
    explicit ControlTaskRuntimeTarget(ControlTask& task) : task_(task) {}

    [[nodiscard]] state::State state() const override {
        return task_.state_machine().state();
    }

    bool apply(const config::Configuration& configuration) override {
        protection::ProtectionThresholds thresholds = task_.thresholds();
        thresholds.oc_preventive_a =
            configuration.value(config::ParameterId::OcPreventiveA);
        thresholds.oc_timed_a =
            configuration.value(config::ParameterId::OcTimedA);
        thresholds.oc_instantaneous_a =
            configuration.value(config::ParameterId::OcInstantaneousA);
        thresholds.overvoltage_v =
            configuration.value(config::ParameterId::OvervoltageV);
        thresholds.undervoltage_v =
            configuration.value(config::ParameterId::UndervoltageV);
        thresholds.motor_warning_c =
            configuration.value(config::ParameterId::MotorWarningC);
        thresholds.motor_stop_c =
            configuration.value(config::ParameterId::MotorStopC);
        thresholds.power_warning_c =
            configuration.value(config::ParameterId::PowerWarningC);
        thresholds.power_stop_c =
            configuration.value(config::ParameterId::PowerStopC);

        motion::SpeedLoopConfig loop = task_.loop_config();
        loop.pi.kp = configuration.value(config::ParameterId::SpeedKp);
        loop.pi.ki = configuration.value(config::ParameterId::SpeedKi);
        loop.pi.tracking_time_s =
            configuration.value(config::ParameterId::AntiwindupS);
        loop.filter_cutoff_hz =
            configuration.value(config::ParameterId::FilterCutoffHz);
        loop.reference.maximum_speed_rpm =
            configuration.value(config::ParameterId::MaxReferenceRpm);
        loop.reference.default_rate_rpm_s =
            configuration.value(config::ParameterId::DefaultRampRpmS);

        state::CommandArbiterConfig commands = task_.command_config();
        commands.maximum_reference_rpm =
            configuration.value(config::ParameterId::MaxReferenceRpm);

        return task_.apply_thresholds(thresholds) &&
               task_.apply_loop_config(loop) &&
               task_.apply_command_config(commands);
    }

    bool verify(const config::Configuration& configuration) override {
        const protection::ProtectionThresholds& thresholds = task_.thresholds();
        const motion::SpeedLoopConfig& loop = task_.loop_config();
        const state::CommandArbiterConfig& commands = task_.command_config();
        return equal(thresholds.oc_preventive_a,
                     configuration.value(config::ParameterId::OcPreventiveA)) &&
               equal(thresholds.oc_timed_a,
                     configuration.value(config::ParameterId::OcTimedA)) &&
               equal(thresholds.oc_instantaneous_a,
                     configuration.value(config::ParameterId::OcInstantaneousA)) &&
               equal(thresholds.overvoltage_v,
                     configuration.value(config::ParameterId::OvervoltageV)) &&
               equal(thresholds.undervoltage_v,
                     configuration.value(config::ParameterId::UndervoltageV)) &&
               equal(thresholds.motor_warning_c,
                     configuration.value(config::ParameterId::MotorWarningC)) &&
               equal(thresholds.motor_stop_c,
                     configuration.value(config::ParameterId::MotorStopC)) &&
               equal(thresholds.power_warning_c,
                     configuration.value(config::ParameterId::PowerWarningC)) &&
               equal(thresholds.power_stop_c,
                     configuration.value(config::ParameterId::PowerStopC)) &&
               equal(loop.pi.kp,
                     configuration.value(config::ParameterId::SpeedKp)) &&
               equal(loop.pi.ki,
                     configuration.value(config::ParameterId::SpeedKi)) &&
               equal(loop.pi.tracking_time_s,
                     configuration.value(config::ParameterId::AntiwindupS)) &&
               equal(loop.filter_cutoff_hz,
                     configuration.value(config::ParameterId::FilterCutoffHz)) &&
               equal(loop.reference.maximum_speed_rpm,
                     configuration.value(config::ParameterId::MaxReferenceRpm)) &&
               equal(loop.reference.default_rate_rpm_s,
                     configuration.value(config::ParameterId::DefaultRampRpmS)) &&
               equal(commands.maximum_reference_rpm,
                     configuration.value(config::ParameterId::MaxReferenceRpm));
    }

    void set_configuration_valid(bool valid) override {
        task_.set_configuration_valid(valid);
    }

private:
    static bool equal(double a, double b) noexcept { return a == b; }

    ControlTask& task_;
};

// B13 task registration for configuration maintenance and the validity gate.
class ConfigurationTask {
public:
    ConfigurationTask(config::ConfigurationManager& manager,
                      ControlTaskRuntimeTarget& target,
                      hal::TimeNs period_ns = 100'000'000)
        : manager_(manager), target_(target), period_ns_(period_ns) {}

    config::LoadOutcome initialize(hal::TimeNs now_ns) {
        const config::LoadOutcome outcome = manager_.load(now_ns);
        target_.set_configuration_valid(manager_.configuration_valid());
        return outcome;
    }

    void tick(hal::TimeNs now_ns) {
        manager_.refresh(now_ns);
        target_.set_configuration_valid(manager_.configuration_valid());
    }

    config::ChangeOutcome submit(const config::ChangeRequest& request) {
        return manager_.change(request);
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "configuration", period_ns_, 0, priority,
            [this](hal::TimeNs now_ns) { tick(now_ns); });
    }

    [[nodiscard]] config::ConfigurationManager& manager() noexcept {
        return manager_;
    }
    [[nodiscard]] hal::TimeNs period_ns() const noexcept { return period_ns_; }

private:
    config::ConfigurationManager& manager_;
    ControlTaskRuntimeTarget& target_;
    hal::TimeNs period_ns_;
};

}  // namespace controlcore::integration
