#pragma once

#include "controlcore/api/family_runtime.hpp"
#include "controlcore/integration/multi_axis.hpp"

#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::api {

// Coordinated group over real B6-B8/B15/B16 FamilyBench instances. Each axis
// keeps independent protection and command arbitration.
class MultiAxisRuntime {
public:
    MultiAxisRuntime(const std::string& family, const std::string& variant,
                     int axis_count, std::vector<double> ratios,
                     double following_error_limit_rad = 0.25,
                     std::vector<double> offsets = {})
        : group_(following_error_limit_rad) {
        if (axis_count < 2 || axis_count > 8) {
            throw std::invalid_argument("multi-axis count out of range");
        }
        if (ratios.empty()) ratios.assign(static_cast<std::size_t>(axis_count), 1.0);
        if (ratios.size() != static_cast<std::size_t>(axis_count)) {
            throw std::invalid_argument("multi-axis ratio count mismatch");
        }
        if (offsets.empty()) offsets.assign(static_cast<std::size_t>(axis_count), 0.0);
        if (offsets.size() != static_cast<std::size_t>(axis_count)) {
            throw std::invalid_argument("multi-axis offset count mismatch");
        }
        ratios_ = ratios;
        offsets_ = offsets;
        for (int index = 0; index < axis_count; ++index) {
            benches_.push_back(FamilyRuntime::make_bench(family, variant));
            group_.add_axis(*benches_.back(), ratios[static_cast<std::size_t>(index)],
                            offsets[static_cast<std::size_t>(index)]);
        }
    }

    void enable_and_start(double master_rpm, int settle_ms = 20) {
        group_.enable_and_start(master_rpm, settle_ms);
    }
    void set_master_speed(double master_rpm) { group_.set_master_speed(master_rpm); }
    void set_master_position(double master_position_rad) {
        group_.set_master_position(master_position_rad);
    }
    void move_master_to(double master_position_rad, int duration_ms) {
        group_.move_master_to(master_position_rad, duration_ms);
    }
    void advance_ms(int milliseconds) { group_.advance_ms(milliseconds); }
    void stop_all() { group_.stop_all(); }
    void disable_all() { group_.disable_all(); }

    // Coupling and disturbance torque is applied through the family bench's
    // external load input. It never overrides B15 protection or B16 commands.
    void set_axis_load_torque(std::size_t axis, double torque_nm) {
        if (axis >= benches_.size()) throw std::out_of_range("axis index");
        if (!std::isfinite(torque_nm)) {
            throw std::invalid_argument("invalid axis load torque");
        }
        benches_[axis]->set_load_torque(torque_nm);
    }

    void inject_fault(std::size_t axis, const std::string& fault, bool active) {
        if (axis >= benches_.size()) throw std::out_of_range("axis index");
        if (fault == "bus_undervoltage") {
            benches_[axis]->inject_bus_voltage(active ? 5.0 : 24.0);
        } else if (fault == "bus_overvoltage") {
            benches_[axis]->inject_bus_voltage(active ? 32.0 : 24.0);
        } else if (fault == "motor_overtemperature") {
            benches_[axis]->inject_motor_temperature(active ? 140.0 : 25.0);
        } else if (fault == "phase_loss") {
            benches_[axis]->inject_phase_loss(active ? 0 : -1);
        } else if (fault == "encoder_loss") {
            benches_[axis]->inject_encoder_loss(active);
        } else {
            throw std::invalid_argument("unknown fault: " + fault);
        }
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> snapshot() const {
        const integration::MultiAxisSnapshot state = group_.snapshot();
        std::vector<std::map<std::string, std::string>> result;
        result.push_back({
            {"axis_count", std::to_string(state.axis_count)},
            {"running", state.running ? "true" : "false"},
            {"faulted", state.faulted ? "true" : "false"},
            {"fault_axis", state.fault_axis},
            {"master_speed_rpm", std::to_string(state.master_speed_rpm)},
            {"maximum_position_error_rad", std::to_string(state.maximum_position_error_rad)},
        });
        for (std::size_t index = 0; index < state.axes.size(); ++index) {
            const integration::AxisStatus& axis = state.axes[index];
            result.push_back({
                {"axis", std::to_string(index)},
                {"faulted", axis.faulted ? "true" : "false"},
                {"running", axis.running ? "true" : "false"},
                {"position_rad", std::to_string(axis.position_rad)},
                {"speed_rpm", std::to_string(axis.speed_rpm)},
                {"position_reference_rad", std::to_string(axis.position_reference_rad)},
                {"tracking_error_rad", std::to_string(axis.tracking_error_rad)},
                {"ratio", std::to_string(ratios_[index])},
                {"offset_rad", std::to_string(offsets_[index])},
            });
        }
        return result;
    }

    [[nodiscard]] std::size_t axis_count() const noexcept { return benches_.size(); }

private:
    std::vector<std::unique_ptr<integration::FamilyBench>> benches_;
    integration::MultiAxisGroup group_;
    std::vector<double> ratios_;
    std::vector<double> offsets_;
};

}  // namespace controlcore::api
