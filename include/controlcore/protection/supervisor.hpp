#pragma once

#include "controlcore/protection/limits.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace controlcore::protection {

// Reasons a low-speed sensorless start must stop safely. The sequencer
// reports the estimate-integrity reasons; the supervisor derives the envelope
// ones from the numeric evidence and the configured limits.
enum class StartupFaultReason : std::uint8_t {
    None = 0,
    EstimateLost,
    Incoherent,
    Timeout,
    Displacement,
    Overspeed,
    Acceleration
};

// Specific supervision of a low-speed sensorless start. It replaces the former
// blanket mask of the motion-shape protections: the start now has its own
// time, travel, speed and acceleration envelope, while stall and reversal keep
// being evaluated from the start estimator's evidence.
struct StartupSupervision {
    bool active = false;
    StartupFaultReason fault = StartupFaultReason::None;
    double elapsed_s = 0.0;
    double maximum_time_s = 0.0;
    bool displacement_valid = false;
    double displacement_rad = 0.0;
    double maximum_displacement_rad = 0.0;
    bool speed_valid = false;
    double speed_rad_s = 0.0;
    double commanded_speed_rad_s = 0.0;
    double maximum_speed_rad_s = 0.0;
    bool acceleration_valid = false;
    double acceleration_rad_s2 = 0.0;
    double maximum_acceleration_rad_s2 = 0.0;
    // Blocked-rotor detection: no meaningful motion after acquisition.
    double acquisition_time_s = 0.0;
    double stall_speed_rad_s = 0.0;
    double reversal_speed_rad_s = 0.0;
};

struct SupervisionInputs {
    TimeNs now_ns = 0;

    bool current_valid = false;
    double current_a = 0.0;
    bool bus_valid = false;
    double bus_voltage_v = 0.0;
    bool bus_derivative_valid = false;
    double bus_derivative_v_s = 0.0;

    bool motor_temperature_valid = false;
    double motor_temperature_c = 0.0;
    bool power_temperature_valid = false;
    double power_temperature_c = 0.0;

    bool speed_valid = false;
    double speed_rpm = 0.0;
    bool encoder_error = false;
    bool acceleration_valid = false;
    double measured_acceleration_rpm_s = 0.0;

    double reference_rpm = 0.0;
    double profile_accel_rpm_s = 0.0;
    bool power_enabled_feedback = false;
    bool enable_readback_ok = true;
    bool internal_fault = false;
    bool external_stop_request = false;
    // Low-speed sensorless start supervision; inactive for every other mode.
    StartupSupervision startup;
};

struct ActiveProtection {
    ProtectionId id = ProtectionId::None;
    Severity severity = Severity::Info;
    Response response = Response::None;
    bool latched = false;
    TimeNs elapsed_ns = 0;
};

struct ProtectionOutput {
    SupervisionState state = SupervisionState::Normal;
    bool warning = false;
    bool trip = false;
    bool latched = false;
    ProtectionId latched_id = ProtectionId::None;
    FaultCode fault_code = FaultCode::None;
    Response response = Response::None;

    bool motion_permitted = true;
    bool power_enable_permitted = true;
    bool supervision_valid = true;
    bool disable_power = false;

    bool controlled_stop = false;
    bool stop_requested = false;
    bool stop_confirmed = false;
    bool stop_not_confirmed = false;
    bool speed_known = false;

    bool current_limited = false;
    double duty_lower = -1.0;
    double duty_upper = 1.0;

    bool reset_available = false;
    bool bus_stable = false;
    bool current_valid = false;
    bool bus_valid = false;
    bool motor_temperature_valid = false;
    bool power_temperature_valid = false;

    std::array<ActiveProtection, kMaximumActiveProtections> active{};
    std::size_t active_count = 0;
};

[[nodiscard]] inline int response_priority(Response response) noexcept {
    switch (response) {
        case Response::ImmediateDisable: return 4;
        case Response::ControlledStop: return 3;
        case Response::Limit: return 2;
        case Response::Alarm: return 1;
        case Response::None: return 0;
    }
    return 0;
}

[[nodiscard]] inline Severity severity_of(ProtectionId id) noexcept {
    switch (id) {
        case ProtectionId::OvercurrentPreventive:
        case ProtectionId::MotorOvertemperatureWarning:
        case ProtectionId::PowerOvertemperatureWarning:
            return Severity::Warning;
        case ProtectionId::OvercurrentTimed:
        case ProtectionId::LoadLoss:
        case ProtectionId::Acceleration:
        case ProtectionId::Reversal:
            return Severity::Trip;
        case ProtectionId::None:
        case ProtectionId::Count:
            return Severity::Info;
        default:
            return Severity::Critical;
    }
}

[[nodiscard]] inline Response response_of(ProtectionId id) noexcept {
    switch (id) {
        case ProtectionId::OvercurrentPreventive:
            return Response::Limit;
        case ProtectionId::MotorOvertemperatureWarning:
        case ProtectionId::PowerOvertemperatureWarning:
            return Response::Alarm;
        case ProtectionId::OvercurrentTimed:
        case ProtectionId::MotorOvertemperatureStop:
        case ProtectionId::PowerOvertemperatureStop:
        case ProtectionId::MotorTemperatureInvalid:
        case ProtectionId::PowerTemperatureInvalid:
        case ProtectionId::LoadLoss:
        case ProtectionId::Acceleration:
        case ProtectionId::Reversal:
            return Response::ControlledStop;
        case ProtectionId::OvercurrentInstantaneous:
        case ProtectionId::Overvoltage:
        case ProtectionId::Undervoltage:
        case ProtectionId::Stall:
        case ProtectionId::StartupFault:
        case ProtectionId::FeedbackLoss:
        case ProtectionId::PowerLoss:
        case ProtectionId::SensorInvalid:
        case ProtectionId::InternalFault:
        case ProtectionId::EnableReadback:
        case ProtectionId::StopNotConfirmed:
            return Response::ImmediateDisable;
        case ProtectionId::None:
        case ProtectionId::Count:
            return Response::None;
    }
    return Response::None;
}

// Protections may latch; a latch is only released by an explicit, verified
// reset. No automatic restart is performed here.
class ProtectionSupervisor {
public:
    explicit ProtectionSupervisor(ProtectionThresholds thresholds = {})
        : thresholds_(std::move(thresholds)) {
        thresholds_.validate();
    }

    // Deterministic evaluation. Invalid measurements are never replaced by
    // synthetic values; they either invalidate the related check or raise the
    // sensor-invalid response.
    ProtectionOutput update(const SupervisionInputs& raw) {
        const SupervisionInputs in = sanitize(raw);
        ProtectionOutput out;
        out.current_valid = in.current_valid;
        out.bus_valid = in.bus_valid;
        out.motor_temperature_valid = in.motor_temperature_valid;
        out.power_temperature_valid = in.power_temperature_valid;
        out.speed_known = in.speed_valid;

        TimeNs dt = 0;
        if (initialized_ && in.now_ns > last_update_ns_) {
            dt = in.now_ns - last_update_ns_;
        }
        last_update_ns_ = in.now_ns;
        initialized_ = true;

        update_bus_stability(in, dt);

        std::array<bool, kProtectionCount> condition{};
        fill_conditions(in, condition);
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            const ProtectionId id = static_cast<ProtectionId>(i);
            if (engaged_[i]) {
                if (clear_condition_of(id, in)) engaged_[i] = false;
            } else if (condition[i]) {
                engaged_[i] = true;
            }
            if (engaged_[i]) {
                timers_[i].elapsed_ns += dt;
            } else {
                timers_[i].elapsed_ns = 0;
            }
            timers_[i].active =
                engaged_[i] &&
                timers_[i].elapsed_ns >= threshold_ns_for(id);
        }

        if (!in.external_stop_request && stop_confirmed_ && !latched_) {
            // Re-arm a normal stop once its request is released. Protection
            // stops remain latched until an explicit reset.
            stop_confirmed_ = false;
            stop_disable_requested_ = false;
            stop_immediate_ = false;
        }
        if (in.external_stop_request && !stop_active_ && !stop_confirmed_) {
            begin_stop(false, in.now_ns);
        }

        ProtectionId highest = highest_active_trip();
        if (highest != ProtectionId::None) {
            const Response response = response_of(highest);
            if (!latched_ ||
                response_priority(response) >
                    response_priority(latched_response_)) {
                latched_ = true;
                latched_id_ = highest;
                latched_response_ = response;
                latched_code_ = fault_code_of(highest, in);
                latched_time_ns_ = in.now_ns;
            }
            if (response == Response::ImmediateDisable) {
                begin_stop(true, in.now_ns);
            } else if (response == Response::ControlledStop) {
                begin_stop(false, in.now_ns);
            }
        }

        update_stop(in, dt);

        out.warning = any_active(
            [](ProtectionId id) { return severity_of(id) == Severity::Warning; },
            timers_);
        out.trip = latched_ || (highest != ProtectionId::None);
        out.latched = latched_;
        out.latched_id = latched_id_;
        out.bus_stable =
            bus_stable_elapsed_ns_ >= thresholds_.bus_stable_time_ns;

        if (latched_) {
            out.response = latched_response_;
        } else if (highest != ProtectionId::None) {
            out.response = response_of(highest);
        } else if (timers_[index(ProtectionId::OvercurrentPreventive)].active) {
            out.response = Response::Limit;
        } else if (out.warning) {
            out.response = Response::Alarm;
        }

        out.disable_power =
            (stop_disable_requested_ && (latched_ || stop_active_)) ||
            stop_not_confirmed_;
        out.controlled_stop = stop_active_ && !stop_immediate_;
        out.stop_requested = stop_active_ || stop_not_confirmed_;
        out.stop_confirmed = stop_confirmed_;
        out.stop_not_confirmed = stop_not_confirmed_;
        out.supervision_valid =
            in.current_valid && in.bus_valid &&
            in.motor_temperature_valid && in.power_temperature_valid;
        out.motion_permitted =
            !latched_ && !stop_active_ && !stop_not_confirmed_ &&
            out.supervision_valid;
        out.power_enable_permitted =
            !latched_ && !stop_active_ && !stop_not_confirmed_ &&
            out.supervision_valid;

        out.current_limited =
            timers_[index(ProtectionId::OvercurrentPreventive)].active;
        if (out.current_limited) {
            compute_duty_bounds(in, out);
        }

        out.reset_available = latched_ && reset_conditions_cleared(in);
        out.fault_code =
            latched_ ? latched_code_
                     : (highest != ProtectionId::None
                            ? fault_code_of(highest, in)
                            : FaultCode::None);

        if (latched_) {
            out.state = SupervisionState::Latched;
        } else if (stop_active_) {
            out.state = SupervisionState::Stopping;
        } else if (out.disable_power) {
            out.state = SupervisionState::Disabled;
        } else if (out.warning) {
            out.state = SupervisionState::Warning;
        } else {
            out.state = SupervisionState::Normal;
        }

        fill_active(out);
        last_output_ = out;
        return out;
    }

    // Explicit reset. It succeeds only when the latched condition has cleared
    // with the approved hysteresis and the bus has been stable for 500 ms.
    // It never enables power or restarts motion on its own.
    bool reset(const SupervisionInputs& raw) {
        const SupervisionInputs in = sanitize(raw);
        if (!latched_ || !reset_conditions_cleared(in)) {
            return false;
        }
        latched_ = false;
        latched_id_ = ProtectionId::None;
        latched_response_ = Response::None;
        latched_code_ = FaultCode::None;
        latched_time_ns_ = 0;
        stop_active_ = false;
        stop_immediate_ = false;
        stop_disable_requested_ = false;
        stop_confirmed_ = false;
        stop_not_confirmed_ = false;
        stop_confirm_elapsed_ns_ = 0;
        for (auto& timer : timers_) timer = Timer{};
        engaged_.fill(false);
        last_output_ = ProtectionOutput{};
        last_output_.current_valid = in.current_valid;
        last_output_.bus_valid = in.bus_valid;
        last_output_.motor_temperature_valid = in.motor_temperature_valid;
        last_output_.power_temperature_valid = in.power_temperature_valid;
        last_output_.speed_known = in.speed_valid;
        last_output_.bus_stable =
            bus_stable_elapsed_ns_ >= thresholds_.bus_stable_time_ns;
        last_output_.supervision_valid =
            in.current_valid && in.bus_valid &&
            in.motor_temperature_valid && in.power_temperature_valid;
        last_output_.motion_permitted = last_output_.supervision_valid;
        last_output_.power_enable_permitted = last_output_.supervision_valid;
        return true;
    }

    void reset_state() {
        initialized_ = false;
        last_update_ns_ = 0;
        bus_stable_elapsed_ns_ = 0;
        for (auto& timer : timers_) timer = Timer{};
        engaged_.fill(false);
        latched_ = false;
        latched_id_ = ProtectionId::None;
        latched_response_ = Response::None;
        latched_code_ = FaultCode::None;
        latched_time_ns_ = 0;
        stop_active_ = false;
        stop_immediate_ = false;
        stop_disable_requested_ = false;
        stop_confirmed_ = false;
        stop_not_confirmed_ = false;
        stop_start_ns_ = 0;
        stop_confirm_elapsed_ns_ = 0;
        last_output_ = ProtectionOutput{};
    }

    // B17 application point. Callers must enforce the state matrix before
    // changing protection thresholds; timers and latches are not reset here.
    bool apply_thresholds(const ProtectionThresholds& thresholds) {
        try {
            thresholds.validate();
        } catch (const std::invalid_argument&) {
            return false;
        }
        thresholds_ = thresholds;
        return true;
    }

    [[nodiscard]] const ProtectionThresholds& thresholds() const noexcept {
        return thresholds_;
    }
    [[nodiscard]] const ProtectionOutput& output() const noexcept {
        return last_output_;
    }

private:
    struct Timer {
        TimeNs elapsed_ns = 0;
        bool active = false;
    };

    static constexpr std::size_t index(ProtectionId id) noexcept {
        return static_cast<std::size_t>(id);
    }

    static SupervisionInputs sanitize(SupervisionInputs in) {
        in.current_valid =
            in.current_valid && std::isfinite(in.current_a);
        in.bus_valid = in.bus_valid && std::isfinite(in.bus_voltage_v);
        in.bus_derivative_valid =
            in.bus_derivative_valid && std::isfinite(in.bus_derivative_v_s);
        in.motor_temperature_valid =
            in.motor_temperature_valid &&
            std::isfinite(in.motor_temperature_c);
        in.power_temperature_valid =
            in.power_temperature_valid &&
            std::isfinite(in.power_temperature_c);
        in.speed_valid = in.speed_valid && std::isfinite(in.speed_rpm);
        in.acceleration_valid =
            in.acceleration_valid &&
            std::isfinite(in.measured_acceleration_rpm_s);
        in.reference_rpm = std::isfinite(in.reference_rpm)
                               ? in.reference_rpm
                               : 0.0;
        in.profile_accel_rpm_s =
            std::isfinite(in.profile_accel_rpm_s)
                ? std::abs(in.profile_accel_rpm_s)
                : 0.0;
        if (!in.current_valid) in.current_a = 0.0;
        if (!in.bus_valid) in.bus_voltage_v = 0.0;
        if (!in.speed_valid) in.speed_rpm = 0.0;
        if (!in.motor_temperature_valid) in.motor_temperature_c = 0.0;
        if (!in.power_temperature_valid) in.power_temperature_c = 0.0;
        if (!in.acceleration_valid) in.measured_acceleration_rpm_s = 0.0;
        StartupSupervision& startup = in.startup;
        startup.speed_valid =
            startup.speed_valid && std::isfinite(startup.speed_rad_s);
        startup.displacement_valid =
            startup.displacement_valid &&
            std::isfinite(startup.displacement_rad);
        startup.acceleration_valid =
            startup.acceleration_valid &&
            std::isfinite(startup.acceleration_rad_s2);
        startup.elapsed_s = std::isfinite(startup.elapsed_s)
                                ? std::max(0.0, startup.elapsed_s)
                                : 0.0;
        startup.commanded_speed_rad_s =
            std::isfinite(startup.commanded_speed_rad_s)
                ? startup.commanded_speed_rad_s
                : 0.0;
        startup.maximum_time_s = std::max(0.0, startup.maximum_time_s);
        startup.maximum_displacement_rad =
            std::max(0.0, startup.maximum_displacement_rad);
        startup.maximum_speed_rad_s =
            std::max(0.0, startup.maximum_speed_rad_s);
        startup.maximum_acceleration_rad_s2 =
            std::max(0.0, startup.maximum_acceleration_rad_s2);
        if (!startup.speed_valid) startup.speed_rad_s = 0.0;
        if (!startup.displacement_valid) startup.displacement_rad = 0.0;
        if (!startup.acceleration_valid) startup.acceleration_rad_s2 = 0.0;
        return in;
    }

    void update_bus_stability(const SupervisionInputs& in, TimeNs dt) {
        const bool in_range =
            in.bus_valid &&
            in.bus_voltage_v >=
                clear_low(thresholds_.undervoltage_v, thresholds_.hysteresis) &&
            in.bus_voltage_v <=
                clear_high(thresholds_.overvoltage_v, thresholds_.hysteresis);
        if (in_range) {
            bus_stable_elapsed_ns_ += dt;
        } else {
            bus_stable_elapsed_ns_ = 0;
        }
    }

    [[nodiscard]] bool motion_expected(const SupervisionInputs& in) const {
        // At standstill without a command, absence of edges is not evidence of
        // a dead encoder. Motion is expected only with power enabled and a
        // commanded reference; after a protective disable the stale reference
        // is not used as evidence of motion.
        return in.power_enabled_feedback &&
               std::abs(in.reference_rpm) >=
                   thresholds_.feedback_reference_rpm;
    }

    [[nodiscard]] bool condition_of(
        ProtectionId id, const SupervisionInputs& in) const {
        const double current = std::abs(in.current_a);
        const double speed = std::abs(in.speed_rpm);
        const double reference = std::abs(in.reference_rpm);
        switch (id) {
            case ProtectionId::OvercurrentPreventive:
                return in.current_valid &&
                       current >= thresholds_.oc_preventive_a;
            case ProtectionId::OvercurrentTimed:
                return in.current_valid && current >= thresholds_.oc_timed_a;
            case ProtectionId::OvercurrentInstantaneous:
                return in.current_valid &&
                       current >= thresholds_.oc_instantaneous_a;
            case ProtectionId::Overvoltage:
                return in.bus_valid &&
                       in.bus_voltage_v >= thresholds_.overvoltage_v;
            case ProtectionId::Undervoltage:
                return in.bus_valid &&
                       in.bus_voltage_v <= thresholds_.undervoltage_v;
            case ProtectionId::MotorOvertemperatureWarning:
                return in.motor_temperature_valid &&
                       in.motor_temperature_c >= thresholds_.motor_warning_c;
            case ProtectionId::MotorOvertemperatureStop:
                return in.motor_temperature_valid &&
                       in.motor_temperature_c >= thresholds_.motor_stop_c;
            case ProtectionId::PowerOvertemperatureWarning:
                return in.power_temperature_valid &&
                       in.power_temperature_c >= thresholds_.power_warning_c;
            case ProtectionId::PowerOvertemperatureStop:
                return in.power_temperature_valid &&
                       in.power_temperature_c >= thresholds_.power_stop_c;
            case ProtectionId::MotorTemperatureInvalid:
                return !in.motor_temperature_valid;
            case ProtectionId::PowerTemperatureInvalid:
                return !in.power_temperature_valid;
            case ProtectionId::Stall:
                if (in.startup.active) {
                    // Blocked rotor: after the acquisition interval the start
                    // must show motion; an absent or near-zero estimate keeps
                    // the condition engaged until the stall timer trips.
                    return in.startup.stall_speed_rad_s > 0.0 &&
                           in.startup.elapsed_s >=
                               in.startup.acquisition_time_s &&
                           (!in.startup.speed_valid ||
                            std::abs(in.startup.speed_rad_s) <
                                in.startup.stall_speed_rad_s);
                }
                return in.speed_valid && in.current_valid &&
                       reference >= thresholds_.stall_reference_rpm &&
                       speed < thresholds_.stall_speed_fraction * reference &&
                       current >= thresholds_.stall_current_a;
            case ProtectionId::LoadLoss:
                return !in.startup.active && in.speed_valid &&
                       in.current_valid &&
                       reference >= thresholds_.load_loss_reference_rpm &&
                       speed >
                           thresholds_.load_loss_speed_fraction * reference &&
                       current < thresholds_.load_loss_current_fraction *
                                     thresholds_.nominal_current_a;
            case ProtectionId::Acceleration:
                // The start has its own acceleration envelope (reported as
                // StartupFault); the profile-based check would use the
                // substituted low-speed feedback and trip spuriously.
                return !in.startup.active && in.speed_valid &&
                       in.acceleration_valid &&
                       (reference >= thresholds_.feedback_reference_rpm ||
                        in.power_enabled_feedback) &&
                       std::abs(in.measured_acceleration_rpm_s) >
                           thresholds_.acceleration_factor *
                                   in.profile_accel_rpm_s +
                               thresholds_.acceleration_margin_rpm_s;
            case ProtectionId::Reversal:
                if (in.startup.active) {
                    return in.startup.speed_valid &&
                           in.startup.commanded_speed_rad_s != 0.0 &&
                           in.startup.speed_rad_s *
                                   in.startup.commanded_speed_rad_s <
                               0.0 &&
                           std::abs(in.startup.speed_rad_s) >=
                               in.startup.reversal_speed_rad_s;
                }
                return in.speed_valid &&
                       reference > thresholds_.reversal_reference_rpm &&
                       speed > thresholds_.reversal_speed_rpm &&
                       in.speed_rpm * in.reference_rpm < 0.0;
            case ProtectionId::StartupFault: {
                const StartupSupervision& s = in.startup;
                if (!s.active) return false;
                if (s.fault != StartupFaultReason::None) return true;
                if (s.maximum_time_s > 0.0 &&
                    s.elapsed_s >= s.maximum_time_s) {
                    return true;
                }
                if (s.displacement_valid &&
                    s.maximum_displacement_rad > 0.0 &&
                    std::abs(s.displacement_rad) >=
                        s.maximum_displacement_rad) {
                    return true;
                }
                if (s.speed_valid && s.maximum_speed_rad_s > 0.0 &&
                    std::abs(s.speed_rad_s) >= s.maximum_speed_rad_s) {
                    return true;
                }
                return s.acceleration_valid &&
                       s.maximum_acceleration_rad_s2 > 0.0 &&
                       std::abs(s.acceleration_rad_s2) >=
                           s.maximum_acceleration_rad_s2;
            }
            case ProtectionId::FeedbackLoss:
                return in.encoder_error ||
                       (!in.speed_valid && motion_expected(in));
            case ProtectionId::PowerLoss: {
                // A derivative alone is not evidence of a supply loss: a
                // normal load step on a small DC link can exceed the slope
                // threshold while the bus remains healthy. The differential
                // criterion is therefore confirmed by a bus below 90 % of
                // nominal; the absolute criterion remains independent.
                const double confirmation_voltage =
                    thresholds_.nominal_voltage_v * 0.9;
                const bool rapid_and_low =
                    in.bus_derivative_valid &&
                    in.bus_derivative_v_s <=
                        thresholds_.power_loss_derivative_v_s &&
                    in.bus_voltage_v <= confirmation_voltage;
                return in.bus_valid &&
                       (in.bus_voltage_v <=
                            thresholds_.power_loss_voltage_v ||
                        rapid_and_low);
            }
            case ProtectionId::SensorInvalid:
                return !in.current_valid || !in.bus_valid;
            case ProtectionId::InternalFault:
                return in.internal_fault;
            case ProtectionId::EnableReadback:
                return !in.enable_readback_ok;
            case ProtectionId::None:
            case ProtectionId::Count:
            case ProtectionId::StopNotConfirmed:
                return false;
        }
        return false;
    }

    void fill_conditions(const SupervisionInputs& in,
                         std::array<bool, kProtectionCount>& condition) const {
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            condition[i] =
                condition_of(static_cast<ProtectionId>(i), in);
        }
    }

    [[nodiscard]] ProtectionId highest_active_trip() const {
        ProtectionId highest = ProtectionId::None;
        int highest_priority = -1;
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            const ProtectionId id = static_cast<ProtectionId>(i);
            if (!timers_[i].active || severity_of(id) < Severity::Trip) {
                continue;
            }
            const int priority = response_priority(response_of(id));
            if (priority > highest_priority) {
                highest_priority = priority;
                highest = id;
            }
        }
        return highest;
    }

    [[nodiscard]] bool any_active(
        bool (*predicate)(ProtectionId), const std::array<Timer,
                                                          kProtectionCount>&
                                            timers) const {
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            const ProtectionId id = static_cast<ProtectionId>(i);
            if (timers[i].active && predicate(id)) return true;
        }
        return false;
    }

    [[nodiscard]] TimeNs threshold_ns_for(ProtectionId id) const noexcept {
        switch (id) {
            case ProtectionId::OvercurrentPreventive:
                return thresholds_.oc_preventive_time_ns;
            case ProtectionId::OvercurrentTimed:
                return thresholds_.oc_timed_time_ns;
            case ProtectionId::OvercurrentInstantaneous:
                return thresholds_.oc_instantaneous_time_ns;
            case ProtectionId::Overvoltage:
                return thresholds_.overvoltage_time_ns;
            case ProtectionId::Undervoltage:
                return thresholds_.undervoltage_time_ns;
            case ProtectionId::MotorOvertemperatureWarning:
            case ProtectionId::MotorOvertemperatureStop:
            case ProtectionId::PowerOvertemperatureWarning:
            case ProtectionId::PowerOvertemperatureStop:
            case ProtectionId::MotorTemperatureInvalid:
            case ProtectionId::PowerTemperatureInvalid:
                return thresholds_.thermal_time_ns;
            case ProtectionId::Stall:
                return thresholds_.stall_time_ns;
            case ProtectionId::LoadLoss:
                return thresholds_.load_loss_time_ns;
            case ProtectionId::Acceleration:
                return thresholds_.acceleration_time_ns;
            case ProtectionId::Reversal:
                return thresholds_.reversal_time_ns;
            case ProtectionId::FeedbackLoss:
                return thresholds_.feedback_loss_time_ns;
            case ProtectionId::PowerLoss:
                return thresholds_.power_loss_time_ns;
            case ProtectionId::SensorInvalid:
                return thresholds_.sensor_invalid_time_ns;
            case ProtectionId::InternalFault:
                return thresholds_.internal_fault_time_ns;
            case ProtectionId::EnableReadback:
                return thresholds_.internal_fault_time_ns;
            case ProtectionId::StartupFault:
                // The start envelope is instantaneous: the estimator evidence
                // and the limits are already sustained quantities.
                return 0;
            case ProtectionId::None:
            case ProtectionId::Count:
            case ProtectionId::StopNotConfirmed:
                return 1;
        }
        return 1;
    }

    void begin_stop(bool immediate, TimeNs now_ns) {
        if (!stop_active_) {
            stop_active_ = true;
            stop_start_ns_ = now_ns;
            stop_confirm_elapsed_ns_ = 0;
            stop_immediate_ = immediate;
            stop_disable_requested_ = immediate;
        } else if (immediate) {
            stop_immediate_ = true;
            stop_disable_requested_ = true;
        }
    }

    void update_stop(const SupervisionInputs& in, TimeNs dt) {
        if (!stop_active_) return;
        const bool below_stop_speed =
            in.speed_valid &&
            std::abs(in.speed_rpm) < thresholds_.stop_speed_rpm;
        if (below_stop_speed) stop_disable_requested_ = true;

        if (stop_disable_requested_ && below_stop_speed &&
            !in.power_enabled_feedback) {
            stop_confirm_elapsed_ns_ += dt;
        } else if (!below_stop_speed) {
            stop_confirm_elapsed_ns_ = 0;
        }

        if (stop_confirm_elapsed_ns_ >= thresholds_.stop_confirm_time_ns) {
            stop_confirmed_ = true;
            stop_active_ = false;
            return;
        }

        if (!stop_immediate_ &&
            in.now_ns - stop_start_ns_ >= thresholds_.stop_timeout_ns) {
            stop_not_confirmed_ = true;
            stop_active_ = false;
            stop_disable_requested_ = true;
            if (!latched_ ||
                response_priority(Response::ImmediateDisable) >
                    response_priority(latched_response_)) {
                latched_ = true;
                latched_id_ = ProtectionId::StopNotConfirmed;
                latched_response_ = Response::ImmediateDisable;
                latched_code_ = FaultCode::Timeout;
                latched_time_ns_ = in.now_ns;
            }
        }
    }

    void compute_duty_bounds(const SupervisionInputs& in,
                             ProtectionOutput& out) const {
        if (!in.bus_valid || !in.speed_valid ||
            !(in.bus_voltage_v > 0.0)) {
            out.duty_lower = 0.0;
            out.duty_upper = 0.0;
            return;
        }
        const double speed_rad_s =
            in.speed_rpm * (2.0 * 3.14159265358979323846 / 60.0);
        const double back_emf =
            thresholds_.back_emf_constant_v_s_rad * speed_rad_s;
        const double resistance_current =
            thresholds_.armature_resistance_ohm * thresholds_.oc_preventive_a;
        double low = (back_emf - resistance_current) / in.bus_voltage_v;
        double high = (back_emf + resistance_current) / in.bus_voltage_v;
        low = std::clamp(low, -1.0, 1.0);
        high = std::clamp(high, -1.0, 1.0);
        if (low > high) {
            out.duty_lower = 0.0;
            out.duty_upper = 0.0;
        } else {
            out.duty_lower = low;
            out.duty_upper = high;
        }
    }

    [[nodiscard]] bool clear_condition_of(
        ProtectionId id, const SupervisionInputs& in) const {
        const double h = thresholds_.hysteresis;
        const double current = std::abs(in.current_a);
        const double speed = std::abs(in.speed_rpm);
        const double reference = std::abs(in.reference_rpm);
        switch (id) {
            case ProtectionId::OvercurrentPreventive:
                return in.current_valid &&
                       current < clear_high(thresholds_.oc_preventive_a, h);
            case ProtectionId::OvercurrentTimed:
                return in.current_valid &&
                       current < clear_high(thresholds_.oc_timed_a, h);
            case ProtectionId::OvercurrentInstantaneous:
                return in.current_valid &&
                       current <
                           clear_high(thresholds_.oc_instantaneous_a, h);
            case ProtectionId::Overvoltage:
                return in.bus_valid &&
                       in.bus_voltage_v <
                           clear_high(thresholds_.overvoltage_v, h);
            case ProtectionId::Undervoltage:
                return in.bus_valid &&
                       in.bus_voltage_v >
                           clear_low(thresholds_.undervoltage_v, h);
            case ProtectionId::MotorOvertemperatureWarning:
            case ProtectionId::MotorOvertemperatureStop:
                return in.motor_temperature_valid &&
                       in.motor_temperature_c <
                           clear_high(thresholds_.motor_warning_c, h);
            case ProtectionId::PowerOvertemperatureWarning:
            case ProtectionId::PowerOvertemperatureStop:
                return in.power_temperature_valid &&
                       in.power_temperature_c <
                           clear_high(thresholds_.power_warning_c, h);
            case ProtectionId::MotorTemperatureInvalid:
                return in.motor_temperature_valid;
            case ProtectionId::PowerTemperatureInvalid:
                return in.power_temperature_valid;
            case ProtectionId::Stall:
                if (in.startup.active) {
                    return in.startup.speed_valid &&
                           std::abs(in.startup.speed_rad_s) >
                               in.startup.stall_speed_rad_s * (1.0 + h);
                }
                return reference < thresholds_.stall_reference_rpm ||
                       (in.current_valid &&
                        current <
                            clear_high(thresholds_.stall_current_a, h)) ||
                       (in.speed_valid &&
                        speed > thresholds_.stall_speed_fraction * reference *
                                    (1.0 + h));
            case ProtectionId::LoadLoss:
                return reference < thresholds_.load_loss_reference_rpm ||
                       (in.speed_valid &&
                        speed <
                            thresholds_.load_loss_speed_fraction * reference *
                                (1.0 - h)) ||
                       (in.current_valid &&
                        current >
                            thresholds_.load_loss_current_fraction *
                                thresholds_.nominal_current_a * (1.0 + h));
            case ProtectionId::Acceleration:
                if (in.startup.active) {
                    return in.startup.speed_valid &&
                           in.startup.acceleration_valid &&
                           std::abs(in.startup.acceleration_rad_s2) <=
                               in.startup.maximum_acceleration_rad_s2 *
                                   (1.0 - h);
                }
                if (!in.speed_valid || !in.acceleration_valid) return true;
                return std::abs(in.measured_acceleration_rpm_s) <=
                       (thresholds_.acceleration_factor *
                            in.profile_accel_rpm_s +
                        thresholds_.acceleration_margin_rpm_s) *
                           (1.0 - h);
            case ProtectionId::Reversal:
                if (in.startup.active) {
                    return in.startup.speed_valid &&
                           (in.startup.commanded_speed_rad_s == 0.0 ||
                            in.startup.speed_rad_s *
                                    in.startup.commanded_speed_rad_s >=
                                0.0);
                }
                return !in.speed_valid ||
                       reference <= thresholds_.reversal_reference_rpm *
                                        (1.0 - h) ||
                       in.speed_rpm * in.reference_rpm >= 0.0;
            case ProtectionId::StartupFault:
                return !in.startup.active;
            case ProtectionId::FeedbackLoss:
                return (in.speed_valid && !in.encoder_error) ||
                       !motion_expected(in);
            case ProtectionId::PowerLoss: {
                const double confirmation_voltage =
                    thresholds_.nominal_voltage_v * 0.9;
                const bool rapid_and_low =
                    in.bus_derivative_valid &&
                    in.bus_derivative_v_s <=
                        thresholds_.power_loss_derivative_v_s &&
                    in.bus_voltage_v <= confirmation_voltage;
                return in.bus_valid &&
                       in.bus_voltage_v >
                           clear_low(thresholds_.power_loss_voltage_v, h) &&
                       !rapid_and_low;
            }
            case ProtectionId::SensorInvalid:
                return in.current_valid && in.bus_valid;
            case ProtectionId::InternalFault:
                return !in.internal_fault;
            case ProtectionId::EnableReadback:
                return in.enable_readback_ok;
            case ProtectionId::None:
            case ProtectionId::Count:
            case ProtectionId::StopNotConfirmed:
                return true;
        }
        return true;
    }

    [[nodiscard]] bool reset_conditions_cleared(
        const SupervisionInputs& in) const {
        if (!latched_) return false;
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            const ProtectionId id = static_cast<ProtectionId>(i);
            if (severity_of(id) < Severity::Trip) continue;
            if (condition_of(id, in)) return false;
            if (engaged_[i] && !clear_condition_of(id, in)) return false;
        }
        const double h = thresholds_.hysteresis;
        switch (latched_id_) {
            case ProtectionId::OvercurrentPreventive:
            case ProtectionId::OvercurrentTimed:
            case ProtectionId::OvercurrentInstantaneous:
                return in.current_valid &&
                       std::abs(in.current_a) <
                           clear_high(thresholds_.oc_preventive_a, h);
            case ProtectionId::Overvoltage:
                return in.bus_valid && in.bus_voltage_v <
                                           clear_high(thresholds_.overvoltage_v,
                                                      h) &&
                       bus_stable_elapsed_ns_ >=
                           thresholds_.bus_stable_time_ns;
            case ProtectionId::Undervoltage:
                return in.bus_valid &&
                       in.bus_voltage_v >
                           clear_low(thresholds_.undervoltage_v, h) &&
                       bus_stable_elapsed_ns_ >=
                           thresholds_.bus_stable_time_ns;
            case ProtectionId::MotorOvertemperatureWarning:
            case ProtectionId::MotorOvertemperatureStop:
                return in.motor_temperature_valid &&
                       in.motor_temperature_c <
                           clear_high(thresholds_.motor_warning_c, h);
            case ProtectionId::PowerOvertemperatureWarning:
            case ProtectionId::PowerOvertemperatureStop:
                return in.power_temperature_valid &&
                       in.power_temperature_c <
                           clear_high(thresholds_.power_warning_c, h);
            case ProtectionId::MotorTemperatureInvalid:
                return in.motor_temperature_valid &&
                       in.motor_temperature_c <
                           clear_high(thresholds_.motor_warning_c, h);
            case ProtectionId::PowerTemperatureInvalid:
                return in.power_temperature_valid &&
                       in.power_temperature_c <
                           clear_high(thresholds_.power_warning_c, h);
            // A latched motion fault is only rearmed with real evidence: the
            // start activity alone never satisfies a clear condition.
            case ProtectionId::Stall:
                return in.current_valid &&
                       std::abs(in.current_a) <
                           clear_high(thresholds_.stall_current_a, h);
            case ProtectionId::LoadLoss:
                return in.speed_valid && in.current_valid &&
                       clear_condition_of(ProtectionId::LoadLoss, in);
            case ProtectionId::Acceleration:
                return in.speed_valid && in.acceleration_valid &&
                       clear_condition_of(ProtectionId::Acceleration, in);
            case ProtectionId::Reversal:
                return in.speed_valid &&
                       clear_condition_of(ProtectionId::Reversal, in);
            case ProtectionId::FeedbackLoss:
                // A reset is only possible with valid feedback evidence.
                return in.speed_valid;
            case ProtectionId::PowerLoss:
                return in.bus_valid &&
                       in.bus_voltage_v >
                           clear_low(thresholds_.power_loss_voltage_v, h) &&
                       bus_stable_elapsed_ns_ >=
                           thresholds_.bus_stable_time_ns;
            case ProtectionId::SensorInvalid:
                return in.current_valid && in.bus_valid;
            case ProtectionId::InternalFault:
                return !in.internal_fault;
            case ProtectionId::EnableReadback:
                return in.enable_readback_ok;
            case ProtectionId::StopNotConfirmed:
                return in.speed_valid &&
                       std::abs(in.speed_rpm) < thresholds_.stop_speed_rpm;
            case ProtectionId::StartupFault:
                // The envelope no longer exists once the start is inactive;
                // the explicit reset still has to be commanded and is never
                // granted by the start activity itself.
                return !in.startup.active;
            case ProtectionId::None:
            case ProtectionId::Count:
                return false;
        }
        return false;
    }

    [[nodiscard]] FaultCode fault_code_of(
        ProtectionId id, const SupervisionInputs& in) const noexcept {
        switch (id) {
            case ProtectionId::OvercurrentPreventive:
            case ProtectionId::OvercurrentTimed:
                return FaultCode::Overcurrent;
            case ProtectionId::OvercurrentInstantaneous:
                return std::abs(in.current_a) >= thresholds_.short_circuit_a
                           ? FaultCode::ShortCircuit
                           : FaultCode::Overcurrent;
            case ProtectionId::Overvoltage: return FaultCode::Overvoltage;
            case ProtectionId::Undervoltage: return FaultCode::Undervoltage;
            case ProtectionId::MotorOvertemperatureWarning:
            case ProtectionId::MotorOvertemperatureStop:
            case ProtectionId::PowerOvertemperatureWarning:
            case ProtectionId::PowerOvertemperatureStop:
                return FaultCode::Overtemperature;
            case ProtectionId::MotorTemperatureInvalid:
            case ProtectionId::PowerTemperatureInvalid:
                return FaultCode::SensorInvalid;
            case ProtectionId::Stall: return FaultCode::Stall;
            case ProtectionId::LoadLoss: return FaultCode::LoadLoss;
            case ProtectionId::Acceleration:
            case ProtectionId::Reversal:
                return FaultCode::Corruption;
            case ProtectionId::FeedbackLoss: return FaultCode::Encoder;
            case ProtectionId::PowerLoss: return FaultCode::PowerLoss;
            case ProtectionId::SensorInvalid: return FaultCode::SensorInvalid;
            case ProtectionId::StopNotConfirmed: return FaultCode::Timeout;
            case ProtectionId::StartupFault: {
                const StartupSupervision& s = in.startup;
                if (s.fault == StartupFaultReason::EstimateLost ||
                    s.fault == StartupFaultReason::Incoherent) {
                    return FaultCode::SensorInvalid;
                }
                if (s.maximum_time_s > 0.0 &&
                    s.elapsed_s >= s.maximum_time_s) {
                    return FaultCode::Timeout;
                }
                return FaultCode::Corruption;
            }
            case ProtectionId::InternalFault:
            case ProtectionId::EnableReadback:
                return FaultCode::Corruption;
            case ProtectionId::None:
            case ProtectionId::Count:
                return FaultCode::None;
        }
        return FaultCode::None;
    }

    void fill_active(ProtectionOutput& out) const {
        for (std::size_t i = 1; i < kProtectionCount; ++i) {
            const ProtectionId id = static_cast<ProtectionId>(i);
            if (!timers_[i].active) continue;
            if (out.active_count >= out.active.size()) break;
            ActiveProtection entry;
            entry.id = id;
            entry.severity = severity_of(id);
            entry.response = response_of(id);
            entry.latched = latched_ && id == latched_id_;
            entry.elapsed_ns = timers_[i].elapsed_ns;
            out.active[out.active_count++] = entry;
        }
        if (latched_ && out.active_count < out.active.size()) {
            bool found = false;
            for (std::size_t i = 0; i < out.active_count; ++i) {
                if (out.active[i].id == latched_id_) {
                    out.active[i].latched = true;
                    found = true;
                    break;
                }
            }
            if (!found) {
                ActiveProtection entry;
                entry.id = latched_id_;
                entry.severity = severity_of(latched_id_);
                entry.response = latched_response_;
                entry.latched = true;
                entry.elapsed_ns = latched_time_ns_;
                out.active[out.active_count++] = entry;
            }
        }
    }

    ProtectionThresholds thresholds_;
    bool initialized_ = false;
    TimeNs last_update_ns_ = 0;
    TimeNs bus_stable_elapsed_ns_ = 0;
    std::array<Timer, kProtectionCount> timers_{};
    std::array<bool, kProtectionCount> engaged_{};

    bool latched_ = false;
    ProtectionId latched_id_ = ProtectionId::None;
    Response latched_response_ = Response::None;
    FaultCode latched_code_ = FaultCode::None;
    TimeNs latched_time_ns_ = 0;

    bool stop_active_ = false;
    bool stop_immediate_ = false;
    bool stop_disable_requested_ = false;
    bool stop_confirmed_ = false;
    bool stop_not_confirmed_ = false;
    TimeNs stop_start_ns_ = 0;
    TimeNs stop_confirm_elapsed_ns_ = 0;

    ProtectionOutput last_output_{};
};

}  // namespace controlcore::protection
