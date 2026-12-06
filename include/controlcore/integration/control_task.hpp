#pragma once

#include "controlcore/core/kernel.hpp"
#include "controlcore/hal/hardware.hpp"
#include "controlcore/integration/supervised_motion_task.hpp"
#include "controlcore/state/command.hpp"
#include "controlcore/state/state_machine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::integration {

// B16 composition: B14 regulation plus B15 protection plus the approved state
// machine and command arbiter. B15 always runs first and can remove power; B16
// never enables against a protection latch or an invalid supervision state.
class ControlTask {
public:
    ControlTask(hal::EncoderInput& encoder, hal::Actuation& actuation,
                hal::AnalogInput& analog,
                motion::SpeedLoopConfig loop_config,
                motion::MtConfig measurement_config,
                protection::ProtectionThresholds thresholds = {},
                SupervisionSensorConfig sensors = {},
                protection::SensorHealthConfig health_config = {},
                state::CommandArbiterConfig command_config = {},
                hal::TimeNs period_ns = 1'000'000,
                double open_loop_duty = 0.15)
        : supervised_(encoder, actuation, analog, std::move(loop_config),
                      std::move(measurement_config), std::move(thresholds),
                      std::move(sensors), period_ns, open_loop_duty,
                      std::move(health_config)),
          actuation_(actuation),
          commands_(std::move(command_config)),
          period_ns_(period_ns) {
        if (period_ns_ <= 0) {
            throw std::invalid_argument("invalid control period");
        }
    }

    bool boot(hal::TimeNs now_ns, bool configuration_valid,
              bool self_test_ok) {
        configuration_valid_ = configuration_valid;
        state_.boot(now_ns);
        const bool ok =
            state_.self_test(now_ns, configuration_valid, self_test_ok);
        self_test_passed_ = ok;
        write_enable(false);
        chain_verified_ = true;
        no_discrepancy_ = true;
        chain_fault_ = false;
        enable_low_elapsed_ns_ = 0;
        enable_high_elapsed_ns_ = 0;
        enable_read_elapsed_ns_ = 0;
        last_enable_ns_ = now_ns;
        return ok;
    }

    state::CommandOutcome submit_command(const state::Command& command,
                                         hal::TimeNs now_ns) {
        return commands_.submit(command, now_ns);
    }

    drivers::DriverError update(hal::TimeNs now_ns) {
        const drivers::DriverError motion_error = supervised_.update(now_ns);

        state::SafetyView safety = make_safety();
        state_.update(now_ns, safety);

        state::CommandOutcome outcome;
        (void)commands_.process_next(
            now_ns,
            [this, now_ns, &safety](const state::Command& command) {
                return execute(command, now_ns, safety);
            },
            outcome);

        apply_enable(now_ns);
        if (chain_fault_) {
            state_.force_fault(now_ns, state::TransitionCause::ChainFault);
        }
        const state::State current = state_.state();
        if (current != state::State::Stopping &&
            current != state::State::Enabled &&
            current != state::State::Running) {
            supervised_.set_external_stop(false);
            supervised_.set_target_rpm(0.0);
        }

        if (chain_fault_ || current == state::State::Fault) {
            return drivers::DriverError::ProtectionActive;
        }
        return motion_error;
    }

    void attach_to_kernel(core::Kernel& kernel, int priority = 0) {
        kernel.add_task(
            "control", period_ns_, 0, priority,
            [this](hal::TimeNs now_ns) { (void)update(now_ns); });
    }

    void set_configuration_valid(bool valid) noexcept {
        configuration_valid_ = valid;
    }

    // B17 application points. Criticality and state restrictions are enforced
    // by the configuration manager before these methods are called.
    bool apply_thresholds(const protection::ProtectionThresholds& thresholds) {
        return supervised_.apply_thresholds(thresholds);
    }
    bool apply_loop_config(motion::SpeedLoopConfig config) {
        return supervised_.apply_loop_config(std::move(config));
    }
    bool apply_command_config(state::CommandArbiterConfig config) {
        return commands_.apply_config(config);
    }
    [[nodiscard]] const protection::ProtectionThresholds& thresholds()
        const noexcept {
        return supervised_.thresholds();
    }
    [[nodiscard]] const motion::SpeedLoopConfig& loop_config() const noexcept {
        return supervised_.loop_config();
    }
    [[nodiscard]] const state::CommandArbiterConfig& command_config()
        const noexcept {
        return commands_.config();
    }

    [[nodiscard]] const SupervisedMotionTask& supervised() const noexcept {
        return supervised_;
    }
    [[nodiscard]] const protection::ProtectionOutput& status() const noexcept {
        return supervised_.status();
    }
    [[nodiscard]] const protection::SensorHealthMonitor& health()
        const noexcept {
        return supervised_.health();
    }
    [[nodiscard]] const MeasurementSnapshot& measurements() const noexcept {
        return supervised_.measurements();
    }
    [[nodiscard]] const state::StateMachine& state_machine() const noexcept {
        return state_;
    }
    [[nodiscard]] const state::CommandArbiter& commands() const noexcept {
        return commands_;
    }
    [[nodiscard]] const state::CommandOutcome& last_command_outcome()
        const noexcept {
        return commands_.last_outcome();
    }
    [[nodiscard]] bool chain_fault() const noexcept { return chain_fault_; }
    [[nodiscard]] bool chain_verified() const noexcept {
        return chain_verified_;
    }
    [[nodiscard]] bool no_discrepancy() const noexcept {
        return no_discrepancy_;
    }
    [[nodiscard]] bool configuration_valid() const noexcept {
        return configuration_valid_;
    }

private:
    [[nodiscard]] state::SafetyView make_safety() const {
        const protection::ProtectionOutput& status = supervised_.status();
        state::SafetyView safety;
        safety.protections_clear = !status.trip && !status.latched;
        safety.supervision_valid = status.supervision_valid;
        safety.enable_permitted = status.power_enable_permitted;
        safety.stop_requested = status.stop_requested;
        safety.stop_confirmed = status.stop_confirmed;
        safety.stop_not_confirmed = status.stop_not_confirmed;
        safety.speed_known = status.speed_known;
        safety.bus_stable = status.bus_stable;
        safety.configuration_valid = configuration_valid_;
        safety.chain_verified = chain_verified_;
        safety.no_discrepancy = no_discrepancy_;
        safety.chain_fault = chain_fault_;
        return safety;
    }

    state::ExecutionResult execute(const state::Command& command,
                                   hal::TimeNs now_ns,
                                   const state::SafetyView& safety) {
        state::ExecutionResult result;
        switch (command.type) {
            case state::CommandType::Enable: {
                if (state_.state() != state::State::Ready) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                if (!state_.enable(now_ns, safety, command.authorized)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                write_enable(true);
                bool high = false;
                const bool read_ok = read_enable(high);
                result.executed = true;
                result.verified = read_ok && high;
                if (!result.verified) {
                    result.reason =
                        state::RejectionReason::VerificationFailed;
                }
                return result;
            }
            case state::CommandType::Start: {
                if (state_.state() != state::State::Enabled) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                if (!state_.start(now_ns, safety, command.reference_valid)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                const drivers::DriverError error =
                    supervised_.set_target_rpm(command.reference_rpm);
                result.executed = true;
                result.verified = error == drivers::DriverError::None;
                if (!result.verified) {
                    result.reason =
                        state::RejectionReason::ExecutionFailed;
                }
                return result;
            }
            case state::CommandType::Stop:
                if (!state_.stop(now_ns)) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                supervised_.set_external_stop(true);
                result.executed = true;
                result.verified = true;
                return result;
            case state::CommandType::Disable:
                if (!state_.disable(now_ns)) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                if (state_.state() == state::State::Stopping) {
                    supervised_.set_external_stop(true);
                }
                result.executed = true;
                result.verified = true;
                return result;
            case state::CommandType::Reset: {
                if (!command.authorized) {
                    result.reason = state::RejectionReason::Unauthorized;
                    return result;
                }
                write_enable(false);
                bool high = false;
                const bool read_ok = read_enable(high);
                const bool chain_ok = read_ok && !high;
                if (chain_ok) {
                    chain_fault_ = false;
                    chain_verified_ = true;
                    no_discrepancy_ = true;
                }
                bool b15_ok = !supervised_.status().latched;
                if (!b15_ok) {
                    b15_ok = supervised_.reset(now_ns) ==
                             drivers::DriverError::None;
                }
                if (!state_.reset(
                        now_ns, command.authorized,
                        chain_ok && b15_ok && self_test_passed_ &&
                            configuration_valid_)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                supervised_.set_external_stop(false);
                result.executed = true;
                result.verified = true;
                return result;
            }
        }
        result.reason = state::RejectionReason::InvalidFormat;
        return result;
    }

    void apply_enable(hal::TimeNs now_ns) {
        const protection::ProtectionOutput& status = supervised_.status();
        const state::State current = state_.state();
        bool requested =
            (current == state::State::Enabled ||
             current == state::State::Running) &&
            !status.disable_power && !status.latched && !status.trip &&
            status.power_enable_permitted && status.supervision_valid;
        if (chain_fault_) requested = false;

        (void)actuation_.pwm().set_enabled(requested);
        (void)actuation_.enable_line().write(requested);

        bool high = false;
        const bool read_ok = read_enable(high);
        hal::TimeNs dt_ns = 0;
        if (last_enable_ns_ != 0 && now_ns > last_enable_ns_) {
            dt_ns = now_ns - last_enable_ns_;
        }
        last_enable_ns_ = now_ns;

        if (!read_ok) {
            chain_verified_ = false;
            no_discrepancy_ = false;
            enable_read_elapsed_ns_ += dt_ns;
            if (enable_read_elapsed_ns_ >= 100'000'000) {
                chain_fault_ = true;
            }
            return;
        }
        enable_read_elapsed_ns_ = 0;
        chain_verified_ = true;

        if (requested && !high) {
            enable_low_elapsed_ns_ += dt_ns;
            no_discrepancy_ = false;
            if (enable_low_elapsed_ns_ >= 100'000'000) {
                chain_fault_ = true;
            }
        } else if (!requested && high) {
            enable_high_elapsed_ns_ += dt_ns;
            no_discrepancy_ = false;
            if (enable_high_elapsed_ns_ >= 20'000'000) {
                chain_fault_ = true;
            }
        } else {
            enable_low_elapsed_ns_ = 0;
            enable_high_elapsed_ns_ = 0;
            no_discrepancy_ = true;
        }
    }

    void write_enable(bool value) {
        (void)actuation_.pwm().set_enabled(value);
        (void)actuation_.enable_line().write(value);
    }

    [[nodiscard]] bool read_enable(bool& high) {
        return actuation_.enable_line().read(high) ==
               drivers::DriverError::None;
    }

    SupervisedMotionTask supervised_;
    hal::Actuation& actuation_;
    state::StateMachine state_;
    state::CommandArbiter commands_;
    hal::TimeNs period_ns_;

    bool configuration_valid_ = true;
    bool self_test_passed_ = false;
    bool chain_verified_ = true;
    bool no_discrepancy_ = true;
    bool chain_fault_ = false;
    hal::TimeNs last_enable_ns_ = 0;
    hal::TimeNs enable_low_elapsed_ns_ = 0;
    hal::TimeNs enable_high_elapsed_ns_ = 0;
    hal::TimeNs enable_read_elapsed_ns_ = 0;
};

}  // namespace controlcore::integration
