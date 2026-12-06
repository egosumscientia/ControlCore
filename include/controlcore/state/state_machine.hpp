#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace controlcore::state {

using TimeNs = std::int64_t;

enum class State : std::uint8_t {
    Boot,
    SelfTest,
    Disabled,
    Ready,
    Enabled,
    Running,
    Stopping,
    Fault,
    Recovery
};

enum class TransitionCause : std::uint8_t {
    PowerOn,
    SelfTestPassed,
    SelfTestFailed,
    ConditionsVerified,
    ConditionsLost,
    EnableCommand,
    StartCommand,
    StopCommand,
    DisableCommand,
    ProtectionFault,
    ChainFault,
    StopConfirmed,
    ResetCommand,
    RecoveryComplete
};

struct SafetyView {
    bool protections_clear = true;
    bool supervision_valid = true;
    bool enable_permitted = true;
    bool stop_requested = false;
    bool stop_confirmed = false;
    bool stop_not_confirmed = false;
    bool speed_known = false;
    bool bus_stable = false;
    bool configuration_valid = true;
    bool chain_verified = true;
    bool no_discrepancy = true;
    bool chain_fault = false;
};

struct EnableConditions {
    bool state_ready = false;
    bool configuration_valid = false;
    bool sensors_valid = false;
    bool protections_clear = false;
    bool chain_verified = false;
    bool authorization = false;
    bool no_discrepancy = false;

    [[nodiscard]] bool all() const noexcept {
        return state_ready && configuration_valid && sensors_valid &&
               protections_clear && chain_verified && authorization &&
               no_discrepancy;
    }

    [[nodiscard]] bool ready_to_enter_ready() const noexcept {
        return configuration_valid && sensors_valid && protections_clear &&
               chain_verified && no_discrepancy;
    }
};

struct Transition {
    State from = State::Boot;
    State to = State::Boot;
    TransitionCause cause = TransitionCause::PowerOn;
    TimeNs time_ns = 0;
};

// Approved state machine: BOOT -> SELF_TEST -> DISABLED -> READY -> ENABLED
// -> RUNNING -> STOPPING -> READY/DISABLED; FAULT -> RECOVERY. Transitions are
// explicit and every transition records cause and result.
class StateMachine {
public:
    static constexpr std::size_t kTransitionHistory = 32;

    StateMachine() = default;

    void boot(TimeNs now_ns) {
        state_ = State::Boot;
        transitions_count_ = 0;
        disable_after_stop_ = false;
        record(State::Boot, State::Boot, TransitionCause::PowerOn, now_ns);
    }

    bool self_test(TimeNs now_ns, bool configuration_valid,
                   bool self_test_ok) {
        if (state_ != State::Boot && state_ != State::SelfTest) return false;
        if (state_ == State::Boot) {
            transition(State::SelfTest, TransitionCause::PowerOn, now_ns);
        }
        if (configuration_valid && self_test_ok) {
            transition(State::Disabled, TransitionCause::SelfTestPassed,
                       now_ns);
            return true;
        }
        transition(State::Fault, TransitionCause::SelfTestFailed, now_ns);
        return false;
    }

    void update(TimeNs now_ns, const SafetyView& safety) {
        if (state_ == State::Boot || state_ == State::SelfTest) return;

        if (state_ == State::Recovery) {
            if (safety.protections_clear && safety.supervision_valid &&
                safety.enable_permitted && !safety.chain_fault &&
                !safety.stop_requested) {
                transition(State::Disabled, TransitionCause::RecoveryComplete,
                           now_ns);
            }
            return;
        }

        if (state_ != State::Fault &&
            (!safety.protections_clear || safety.stop_not_confirmed ||
             safety.chain_fault)) {
            transition(State::Fault, TransitionCause::ProtectionFault, now_ns);
            return;
        }
        if (state_ == State::Fault) return;

        if (!safety.supervision_valid) {
            if (state_ == State::Enabled || state_ == State::Running) {
                transition(State::Stopping, TransitionCause::ConditionsLost,
                           now_ns);
            } else if (state_ == State::Ready) {
                transition(State::Disabled, TransitionCause::ConditionsLost,
                           now_ns);
            }
            return;
        }

        if (state_ == State::Enabled || state_ == State::Running) {
            if (safety.stop_requested) {
                transition(State::Stopping, TransitionCause::StopCommand,
                           now_ns);
                return;
            }
            return;
        }

        if (state_ == State::Stopping) {
            if (!safety.stop_confirmed) return;
            const bool ready = ready_conditions(safety);
            const State next = (disable_after_stop_ || !ready)
                                   ? State::Disabled
                                   : State::Ready;
            transition(next, next == State::Ready
                                 ? TransitionCause::ConditionsVerified
                                 : TransitionCause::StopConfirmed,
                       now_ns);
            disable_after_stop_ = false;
            return;
        }

        if (state_ == State::Disabled) {
            if (ready_conditions(safety)) {
                transition(State::Ready, TransitionCause::ConditionsVerified,
                           now_ns);
            }
            return;
        }

        if (state_ == State::Ready) {
            if (!ready_conditions(safety)) {
                transition(State::Disabled, TransitionCause::ConditionsLost,
                           now_ns);
            }
        }
    }

    [[nodiscard]] EnableConditions conditions(const SafetyView& safety,
                                              bool authorization) const {
        EnableConditions result;
        result.state_ready = state_ == State::Ready;
        result.configuration_valid = safety.configuration_valid;
        result.sensors_valid = safety.supervision_valid;
        result.protections_clear = safety.protections_clear;
        result.chain_verified = safety.chain_verified;
        result.authorization = authorization;
        result.no_discrepancy = safety.no_discrepancy;
        return result;
    }

    bool enable(TimeNs now_ns, const SafetyView& safety, bool authorized) {
        if (state_ != State::Ready) return false;
        if (!conditions(safety, authorized).all()) return false;
        transition(State::Enabled, TransitionCause::EnableCommand, now_ns);
        return true;
    }

    bool start(TimeNs now_ns, const SafetyView& safety,
               bool reference_valid) {
        if (state_ != State::Enabled) return false;
        if (!reference_valid || !safety.supervision_valid ||
            !safety.protections_clear || !safety.enable_permitted) {
            return false;
        }
        transition(State::Running, TransitionCause::StartCommand, now_ns);
        return true;
    }

    bool stop(TimeNs now_ns) {
        if (state_ == State::Enabled || state_ == State::Running) {
            disable_after_stop_ = false;
            transition(State::Stopping, TransitionCause::StopCommand, now_ns);
            return true;
        }
        return false;
    }

    bool disable(TimeNs now_ns) {
        if (state_ == State::Ready) {
            disable_after_stop_ = false;
            transition(State::Disabled, TransitionCause::DisableCommand,
                       now_ns);
            return true;
        }
        if (state_ == State::Enabled || state_ == State::Running) {
            disable_after_stop_ = true;
            transition(State::Stopping, TransitionCause::DisableCommand,
                       now_ns);
            return true;
        }
        if (state_ == State::Stopping) {
            disable_after_stop_ = true;
            return true;
        }
        return false;
    }

    bool reset(TimeNs now_ns, bool authorized, bool safety_reset_ok) {
        if (state_ != State::Fault && state_ != State::Recovery) return false;
        if (!authorized || !safety_reset_ok) return false;
        if (state_ == State::Fault) {
            transition(State::Recovery, TransitionCause::ResetCommand, now_ns);
            return true;
        }
        return false;
    }

    void force_fault(TimeNs now_ns, TransitionCause cause) {
        if (state_ != State::Fault) {
            transition(State::Fault, cause, now_ns);
        }
    }

    [[nodiscard]] State state() const noexcept { return state_; }
    [[nodiscard]] bool disable_after_stop() const noexcept {
        return disable_after_stop_;
    }
    [[nodiscard]] const std::array<Transition, kTransitionHistory>&
    transitions() const noexcept {
        return transitions_;
    }
    [[nodiscard]] std::size_t transitions_count() const noexcept {
        return transitions_count_;
    }
    [[nodiscard]] const Transition& last_transition() const noexcept {
        return transitions_[(transitions_count_ == 0 ? 0 : transitions_count_ - 1) %
                            kTransitionHistory];
    }

private:
    [[nodiscard]] bool ready_conditions(const SafetyView& safety) const {
        return safety.configuration_valid && safety.supervision_valid &&
               safety.protections_clear && safety.chain_verified &&
               safety.no_discrepancy && safety.enable_permitted &&
               !safety.chain_fault;
    }

    void transition(State to, TransitionCause cause, TimeNs now_ns) {
        const State from = state_;
        state_ = to;
        record(from, to, cause, now_ns);
    }

    void record(State from, State to, TransitionCause cause, TimeNs now_ns) {
        Transition entry;
        entry.from = from;
        entry.to = to;
        entry.cause = cause;
        entry.time_ns = now_ns;
        transitions_[transitions_count_ % kTransitionHistory] = entry;
        ++transitions_count_;
    }

    State state_ = State::Boot;
    bool disable_after_stop_ = false;
    std::array<Transition, kTransitionHistory> transitions_{};
    std::size_t transitions_count_ = 0;
};

}  // namespace controlcore::state
