#pragma once

#include "family_bench.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::integration {

struct AxisSpec {
    FamilyBench* bench = nullptr;
    double ratio = 1.0;
    double offset_rad = 0.0;
    double following_error_limit_rad = 0.25;
};

struct AxisStatus {
    bool faulted = false;
    bool running = false;
    double position_rad = 0.0;
    double speed_rpm = 0.0;
    double position_reference_rad = 0.0;
    double tracking_error_rad = 0.0;
};

struct MultiAxisSnapshot {
    std::size_t axis_count = 0;
    bool running = false;
    bool faulted = false;
    std::string fault_axis;
    double master_speed_rpm = 0.0;
    double maximum_position_error_rad = 0.0;
    std::vector<AxisStatus> axes;
};

// Coordinated group over independent FamilyBench axes. Every axis keeps its
// own B15/B16 protection and state machine; coordination never bypasses them.
// A fault in any axis stops the group; it never silently continues with a
// degraded axis. Electronic gearing is expressed by ratio and offset.
class MultiAxisGroup {
public:
    explicit MultiAxisGroup(double following_error_limit_rad = 0.25)
        : following_error_limit_rad_(following_error_limit_rad) {
        if (!(following_error_limit_rad_ > 0.0)) {
            throw std::invalid_argument("invalid multi-axis tolerance");
        }
    }

    void add_axis(FamilyBench& bench, double ratio = 1.0,
                  double offset_rad = 0.0) {
        if (!std::isfinite(ratio) || !std::isfinite(offset_rad)) {
            throw std::invalid_argument("invalid axis gearing");
        }
        AxisSpec spec;
        spec.bench = &bench;
        spec.ratio = ratio;
        spec.offset_rad = offset_rad;
        spec.following_error_limit_rad = following_error_limit_rad_;
        axes_.push_back(std::move(spec));
    }

    // Enables and starts all axes at the same master speed. Each axis runs its
    // own command arbitration; a rejection aborts the coordinated start.
    void enable_and_start(double master_rpm, int settle_ms = 20) {
        if (axes_.empty()) throw std::logic_error("multi-axis group is empty");
        if (!std::isfinite(master_rpm)) {
            throw std::invalid_argument("invalid master speed");
        }
        require_ratio_within_limits(master_rpm);
        for (AxisSpec& axis : axes_) {
            axis.bench->enable();
        }
        advance_ms(std::max(1, settle_ms));
        require_no_fault();
        for (AxisSpec& axis : axes_) {
            axis.bench->start_speed(axis.ratio * master_rpm);
        }
        advance_ms(5);
        require_no_fault();
        master_speed_rpm_ = master_rpm;
        running_ = true;
    }

    // Electronic gearing: the master reference is propagated to every axis
    // through its ratio. No axis receives a value that bypasses its limits.
    void set_master_speed(double master_rpm) {
        if (!std::isfinite(master_rpm)) {
            throw std::invalid_argument("invalid master speed");
        }
        if (faulted_) {
            throw std::logic_error("multi-axis group is faulted");
        }
        require_ratio_within_limits(master_rpm);
        for (AxisSpec& axis : axes_) {
            axis.bench->set_speed_reference(axis.ratio * master_rpm);
        }
        master_speed_rpm_ = master_rpm;
    }

    // Sets the geared master position target on every axis without advancing
    // time, so callers can apply coupling or disturbances before each slice.
    void set_master_position(double master_position_rad) {
        if (!std::isfinite(master_position_rad)) {
            throw std::invalid_argument("invalid master position");
        }
        if (faulted_) {
            throw std::logic_error("multi-axis group is faulted");
        }
        for (AxisSpec& axis : axes_) {
            axis.bench->set_position_target(axis.offset_rad +
                                            axis.ratio * master_position_rad);
        }
    }

    // Coordinated move: every axis receives its geared master target. Axes
    // advance in lockstep so that their simulated clocks remain aligned.
    void move_master_to(double master_position_rad, int duration_ms) {
        if (duration_ms < 0) {
            throw std::invalid_argument("invalid coordinated move");
        }
        set_master_position(master_position_rad);
        advance_ms(duration_ms);
        require_no_fault();
    }

    // Advances every axis by the same one-millisecond slice. This preserves a
    // common time base without sharing control state between axes.
    void advance_ms(int milliseconds) {
        if (milliseconds < 0) {
            throw std::invalid_argument("advance requires non-negative ms");
        }
        for (int i = 0; i < milliseconds; ++i) {
            for (std::size_t k = 0; k < axes_.size(); ++k) {
                axes_[k].bench->advance_ms(1);
            }
            if (!faulted_) check_faults();
            if (!faulted_) check_following_errors();
        }
    }

    void stop_all() {
        for (AxisSpec& axis : axes_) {
            axis.bench->stop();
        }
        advance_ms(5);
        running_ = false;
    }

    void disable_all() {
        for (AxisSpec& axis : axes_) {
            axis.bench->disable();
        }
        advance_ms(5);
        running_ = false;
    }

    [[nodiscard]] MultiAxisSnapshot snapshot() const {
        MultiAxisSnapshot result;
        result.axis_count = axes_.size();
        result.running = running_ && !faulted_;
        result.faulted = faulted_;
        result.fault_axis = fault_axis_;
        result.master_speed_rpm = master_speed_rpm_;
        for (const AxisSpec& axis : axes_) {
            const FamilyBenchSnapshot state = axis.bench->snapshot();
            AxisStatus status;
            status.faulted =
                state.state == state::State::Fault ||
                state.protection_latched || state.family_latched;
            status.running = state.state == state::State::Running;
            status.position_rad = state.position_rad;
            status.speed_rpm = state.speed_rpm;
            status.position_reference_rad = state.position_reference_rad;
            status.tracking_error_rad =
                state.position_rad - state.position_reference_rad;
            result.maximum_position_error_rad =
                std::max(result.maximum_position_error_rad,
                         std::abs(status.tracking_error_rad));
            result.axes.push_back(status);
        }
        return result;
    }

    [[nodiscard]] bool faulted() const noexcept { return faulted_; }
    [[nodiscard]] std::size_t axis_count() const noexcept {
        return axes_.size();
    }
    [[nodiscard]] const std::string& fault_axis() const noexcept {
        return fault_axis_;
    }

private:
    void require_no_fault() const {
        if (faulted_) {
            throw std::runtime_error("multi-axis group fault: " + fault_axis_);
        }
    }

    void require_ratio_within_limits(double master_rpm) const {
        for (const AxisSpec& axis : axes_) {
            const double geared = std::abs(axis.ratio * master_rpm);
            if (geared > axis.bench->maximum_speed_rpm() * (1.0 + 1e-12)) {
                // Never let the controller clamp the speed silently: that
                // would change the effective gear ratio without a fault.
                throw std::invalid_argument(
                    "geared speed exceeds axis maximum_speed_rpm");
            }
        }
    }

    void check_faults() {
        for (std::size_t k = 0; k < axes_.size(); ++k) {
            const FamilyBenchSnapshot state = axes_[k].bench->snapshot();
            if (state.state == state::State::Fault ||
                state.protection_latched || state.family_latched) {
                trip_group(k, "axis_fault");
                return;
            }
        }
    }

    void check_following_errors() {
        for (std::size_t k = 0; k < axes_.size(); ++k) {
            const FamilyBenchSnapshot state = axes_[k].bench->snapshot();
            // Position references are only meaningful in position mode. In
            // speed mode the reference stays at its old value and comparing
            // it with the integrating position trips every axis spuriously.
            if (state.mode != control::ControlMode::Position) continue;
            if (std::abs(state.position_rad -
                         state.position_reference_rad) >
                axes_[k].following_error_limit_rad) {
                trip_group(k, "following_error");
                return;
            }
        }
    }

    void trip_group(std::size_t axis, const char* cause) {
        if (faulted_) return;
        faulted_ = true;
        fault_axis_ = (axis < axes_.size() && axes_[axis].bench != nullptr)
                          ? std::string(cause) + ":" +
                                std::to_string(axis)
                          : std::string(cause);
        running_ = false;
        for (AxisSpec& item : axes_) {
            item.bench->disable();
        }
    }

    std::vector<AxisSpec> axes_;
    double following_error_limit_rad_ = 0.25;
    double master_speed_rpm_ = 0.0;
    bool running_ = false;
    bool faulted_ = false;
    std::string fault_axis_;
};

}  // namespace controlcore::integration
