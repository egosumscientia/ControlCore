#pragma once

#include "controlcore/protection/limits.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace controlcore::protection {

// Classification is HAL-independent: the integration supplies one SampleView
// per channel from the HAL and whether a new conversion was available. No
// simulator fault flag is used.
enum class SampleStatus : std::uint8_t {
    Disabled,
    Fresh,
    Invalid,
    Stale,
    Implausible
};

struct SampleView {
    std::uint32_t raw = 0;
    double value = 0.0;       // engineering units
    bool valid = false;
    bool out_of_range = false;
    bool saturated = false;
};

struct SensorHealthConfig {
    TimeNs stale_timeout_ns = 20'000'000;  // approved sensor/feedback timeout
    double hysteresis = 0.02;              // approved clearing hysteresis
    double current_limit_a = 10.0;         // approved instantaneous OC
    double nominal_voltage_v = 24.0;       // approved profile
    double armature_resistance_ohm = 1.2;  // approved profile
    double armature_inductance_h = 0.004;  // approved profile
    double back_emf_constant_v_s_rad = 0.055;  // approved profile
    double maximum_speed_rpm = 3300.0;     // approved measurement range
    bool enable_current_coherence = true;  // needs identified parameters

    void validate() const {
        const double values[] = {
            hysteresis, current_limit_a, nominal_voltage_v,
            armature_resistance_ohm, armature_inductance_h,
            back_emf_constant_v_s_rad, maximum_speed_rpm};
        for (double value : values) {
            if (!std::isfinite(value) || !(value > 0.0)) {
                throw std::invalid_argument("invalid sensor-health parameter");
            }
        }
        if (stale_timeout_ns <= 0) {
            throw std::invalid_argument("invalid sensor-health timeout");
        }
        if (hysteresis >= 0.5) {
            throw std::invalid_argument("invalid sensor-health hysteresis");
        }
    }
};

struct ChannelHealth {
    SampleStatus status = SampleStatus::Disabled;
    std::uint64_t samples = 0;
    TimeNs last_sample_ns = 0;
};

// Freshness, coherence and plausibility for analog supervision channels.
// A constant value with a fresh conversion is Fresh: it is not declared
// frozen. A missing conversion becomes Stale after the approved timeout.
// Current is checked against the approved electrical envelope and model;
// temperature has no independent plausibility model and is only classified
// by freshness/validity. Frozen temperatures require redundancy or an
// independent thermal reference and remain a documented limitation.
class SensorHealthMonitor {
public:
    explicit SensorHealthMonitor(SensorHealthConfig config = {})
        : config_(config) {
        config_.validate();
    }

    SampleStatus update_current(TimeNs now_ns, bool read_ok,
                                const SampleView& sample, bool bus_valid,
                                double bus_voltage_v, bool speed_valid,
                                double speed_rpm, double duty,
                                bool command_saturated) {
        ChannelState& state = current_;
        const SampleStatus basic =
            basic_status(now_ns, read_ok, sample, state);
        if (basic != SampleStatus::Fresh) return basic;

        const double current = sample.value;
        if (!std::isfinite(current)) {
            state.status = SampleStatus::Invalid;
            state.health.status = SampleStatus::Invalid;
            return state.status;
        }
        const double speed_rad_s =
            speed_rpm * (2.0 * 3.14159265358979323846 / 60.0);
        const double h = config_.hysteresis;

        if (bus_valid && speed_valid && bus_voltage_v > 0.0) {
            const double envelope =
                (bus_voltage_v +
                 config_.back_emf_constant_v_s_rad *
                     std::abs(speed_rad_s)) /
                config_.armature_resistance_ohm * (1.0 + h);
            if (std::abs(current) > envelope) {
                state.status = SampleStatus::Implausible;
                state.health.status = SampleStatus::Implausible;
                update_previous(state, sample, now_ns);
                return state.status;
            }
        }

        if (state.has_previous && now_ns > state.previous_ns) {
            const double dt_s =
                static_cast<double>(now_ns - state.previous_ns) * 1.0e-9;
            if (bus_valid && speed_valid && std::isfinite(duty)) {
                const double rate_limit =
                    (config_.nominal_voltage_v +
                     config_.armature_resistance_ohm * std::abs(current) +
                     config_.back_emf_constant_v_s_rad *
                         std::abs(speed_rad_s)) /
                    config_.armature_inductance_h;
                const double delta =
                    std::abs(current - state.previous_value);
                if (delta > rate_limit * dt_s * (1.0 + h)) {
                    state.status = SampleStatus::Implausible;
                    state.health.status = SampleStatus::Implausible;
                    update_previous(state, sample, now_ns);
                    return state.status;
                }

                if (config_.enable_current_coherence &&
                    !command_saturated &&
                    std::abs(current) <
                        config_.current_limit_a * (1.0 - h)) {
                    const double expected_delta =
                        (duty * bus_voltage_v -
                         config_.armature_resistance_ohm * current -
                         config_.back_emf_constant_v_s_rad * speed_rad_s) /
                        config_.armature_inductance_h * dt_s;
                    // A constant raw sample while the approved electrical model
                    // predicts a change above the 2 % current band is
                    // implausible. A physically steady current predicts ~0 and
                    // is not flagged.
                    if (std::abs(expected_delta) >
                            config_.current_limit_a * h &&
                        sample.raw == state.previous_raw) {
                        state.status = SampleStatus::Implausible;
                        state.health.status = SampleStatus::Implausible;
                        update_previous(state, sample, now_ns);
                        return state.status;
                    }
                }
            }
        }

        state.status = SampleStatus::Fresh;
        state.health.status = SampleStatus::Fresh;
        update_previous(state, sample, now_ns);
        return state.status;
    }

    SampleStatus update_bus(TimeNs now_ns, bool read_ok,
                            const SampleView& sample) {
        return simple_update(now_ns, read_ok, sample, bus_);
    }

    SampleStatus update_motor_temperature(TimeNs now_ns, bool read_ok,
                                          const SampleView& sample) {
        return simple_update(now_ns, read_ok, sample, motor_temperature_);
    }

    SampleStatus update_power_temperature(TimeNs now_ns, bool read_ok,
                                          const SampleView& sample) {
        return simple_update(now_ns, read_ok, sample, power_temperature_);
    }

    [[nodiscard]] const ChannelHealth& current() const noexcept {
        return public_health(current_);
    }
    [[nodiscard]] const ChannelHealth& bus() const noexcept {
        return public_health(bus_);
    }
    [[nodiscard]] const ChannelHealth& motor_temperature() const noexcept {
        return public_health(motor_temperature_);
    }
    [[nodiscard]] const ChannelHealth& power_temperature() const noexcept {
        return public_health(power_temperature_);
    }
    [[nodiscard]] const SensorHealthConfig& config() const noexcept {
        return config_;
    }

private:
    struct ChannelState {
        ChannelHealth health;
        SampleStatus status = SampleStatus::Disabled;
        bool has_previous = false;
        double previous_value = 0.0;
        std::uint32_t previous_raw = 0;
        TimeNs previous_ns = 0;
        TimeNs last_fresh_ns = 0;
    };

    static void update_previous(ChannelState& state, const SampleView& sample,
                                TimeNs now_ns) {
        state.has_previous = true;
        state.previous_value = sample.value;
        state.previous_raw = sample.raw;
        state.previous_ns = now_ns;
    }

    SampleStatus basic_status(TimeNs now_ns, bool read_ok,
                              const SampleView& sample, ChannelState& state) {
        if (!read_ok) {
            if (state.last_fresh_ns > 0 &&
                now_ns - state.last_fresh_ns >= config_.stale_timeout_ns) {
                state.status = SampleStatus::Stale;
            } else {
                state.status = SampleStatus::Invalid;
            }
            state.health.status = state.status;
            return state.status;
        }
        ++state.health.samples;
        state.health.last_sample_ns = now_ns;
        state.last_fresh_ns = now_ns;
        state.status =
            (!sample.valid || sample.out_of_range || !std::isfinite(sample.value))
                ? SampleStatus::Invalid
                : SampleStatus::Fresh;
        state.health.status = state.status;
        return state.status;
    }

    SampleStatus simple_update(TimeNs now_ns, bool read_ok,
                               const SampleView& sample, ChannelState& state) {
        return basic_status(now_ns, read_ok, sample, state);
    }

    static const ChannelHealth& public_health(const ChannelState& state) {
        return state.health;
    }

    SensorHealthConfig config_;
    ChannelState current_;
    ChannelState bus_;
    ChannelState motor_temperature_;
    ChannelState power_temperature_;
};

}  // namespace controlcore::protection
