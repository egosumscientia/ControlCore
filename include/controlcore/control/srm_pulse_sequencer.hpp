#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace controlcore::control {

// Diagnostic pulse sequencer for the switched reluctance machine at standstill
// and low speed. It applies one short voltage pulse at a time to an idle phase
// through the converter, measures the incremental inductance
// L = (v - R i) dt / di (EM-SRM-SENSORLESS §3.2) and hands one measurement per
// phase to SrmInjectionObserver. Only one phase is excited at any instant, so
// the pulses do not produce net torque and cannot fight the normal current
// control. The sequencer stops on its own when the pulse exceeds the current
// limit; the bench must additionally withdraw it while torque is demanded.
struct SrmPulseConfig {
    int phase_count = 3;
    double phase_resistance_ohm = 0.5;
    // Converter duty applied to the excited phase (0..1). It is kept below
    // full bus voltage so a low-inductance rotor position does not reach the
    // current limit within one control period.
    double voltage_fraction = 0.2;
    double target_current_a = 0.5;
    double maximum_current_a = 1.5;
    double minimum_current_rise_a = 0.02;
    double maximum_pulse_time_s = 0.002;
    double settle_time_s = 0.001;
    int minimum_phases = 2;

    void validate() const {
        if (phase_count <= 0 || phase_count > 8 ||
            !(phase_resistance_ohm >= 0.0) ||
            !(voltage_fraction > 0.0) || !(voltage_fraction <= 1.0) ||
            !(target_current_a > 0.0) ||
            !(maximum_current_a > target_current_a) ||
            !(minimum_current_rise_a > 0.0) ||
            !(maximum_pulse_time_s > 0.0) || !(settle_time_s > 0.0) ||
            minimum_phases < 1 || minimum_phases > phase_count) {
            throw std::invalid_argument("invalid SRM pulse configuration");
        }
    }
};

struct SrmPulseCycle {
    std::array<double, 8> duty{};
    std::array<double, 8> inductance_h{};
    std::array<bool, 8> measured{};
    int active_phase = -1;
    int completed_phases = 0;
    // Elapsed time since the previous completed cycle. It is the interval
    // between successive position samples, used by the estimator's speed.
    double cycle_time_s = 0.0;
    bool cycle_complete = false;
    bool current_limited = false;
};

class SrmPulseSequencer {
public:
    explicit SrmPulseSequencer(SrmPulseConfig config = {})
        : config_(config) {
        config_.validate();
    }

    void reset() noexcept {
        cycle_ = SrmPulseCycle{};
        phase_index_ = 0;
        completed_ = 0;
        elapsed_s_ = 0.0;
        settle_s_ = 0.0;
        pulse_s_ = 0.0;
        previous_current_a_ = 0.0;
        pulse_l_ = 0.0;
        pulse_has_slope_ = false;
        pulsing_ = false;
        measured_in_cycle_ = 0;
    }

    // `enabled` is the caller's permission to inject. Withdrawing it
    // immediately de-energises every phase and discards a partial cycle so a
    // half-measured set is never reported as valid.
    SrmPulseCycle update(const std::array<double, 8>& current_a,
                         double bus_voltage_v, double dt_s, bool enabled,
                         bool reverse_order = false) {
        if (!(dt_s > 0.0) || !std::isfinite(dt_s)) {
            throw std::invalid_argument("invalid pulse period");
        }
        cycle_.cycle_complete = false;
        cycle_.active_phase = -1;
        for (double& item : cycle_.duty) item = 0.0;
        if (!enabled || !(bus_voltage_v > 0.0) ||
            !std::isfinite(bus_voltage_v)) {
            reset();
            return cycle_;
        }
        const int phases = config_.phase_count;
        const auto physical_phase = [&](int index) {
            return static_cast<std::size_t>(
                reverse_order ? phases - 1 - index : index);
        };
        elapsed_s_ += dt_s;
        if (pulsing_) {
            const double voltage =
                config_.voltage_fraction * bus_voltage_v;
            const std::size_t k = physical_phase(phase_index_);
            const double current = current_a[k];
            const double rise = current - previous_current_a_;
            if (std::abs(rise) >= config_.minimum_current_rise_a &&
                current > 0.0) {
                // i_avg avoids the sign ambiguity of a noisy single sample.
                const double i_avg = 0.5 * (current + previous_current_a_);
                const double inductance =
                    (voltage - config_.phase_resistance_ohm * i_avg) * dt_s /
                    rise;
                if (inductance > 0.0 && std::isfinite(inductance)) {
                    pulse_l_ = inductance;
                    pulse_has_slope_ = true;
                }
            }
            previous_current_a_ = current;
            cycle_.duty[k] = config_.voltage_fraction;
            cycle_.active_phase = static_cast<int>(k);
            pulse_s_ += dt_s;
            const bool over_current = current >= config_.maximum_current_a;
            const bool reached_target = current >= config_.target_current_a;
            const bool timed_out = pulse_s_ >= config_.maximum_pulse_time_s;
            if (over_current || reached_target || timed_out) {
                if (over_current) cycle_.current_limited = true;
                cycle_.inductance_h[k] =
                    pulse_has_slope_ ? pulse_l_ : 0.0;
                cycle_.measured[k] = pulse_has_slope_ && !over_current;
                if (cycle_.measured[k]) ++measured_in_cycle_;
                pulsing_ = false;
                settle_s_ = 0.0;
                pulse_s_ = 0.0;
                pulse_has_slope_ = false;
                ++completed_;
                ++phase_index_;
                if (phase_index_ >= phases) {
                    cycle_.completed_phases = measured_in_cycle_;
                    cycle_.cycle_time_s = elapsed_s_;
                    cycle_.cycle_complete =
                        measured_in_cycle_ >= config_.minimum_phases;
                    phase_index_ = 0;
                    completed_ = 0;
                    measured_in_cycle_ = 0;
                    elapsed_s_ = 0.0;
                }
            }
            return cycle_;
        }
        settle_s_ += dt_s;
        if (settle_s_ >= config_.settle_time_s) {
            pulsing_ = true;
            pulse_s_ = 0.0;
            settle_s_ = 0.0;
            const std::size_t k = physical_phase(phase_index_);
            previous_current_a_ = current_a[k];
            cycle_.duty[k] = config_.voltage_fraction;
            cycle_.active_phase = static_cast<int>(k);
        }
        return cycle_;
    }

    [[nodiscard]] const SrmPulseConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const SrmPulseCycle& cycle() const noexcept {
        return cycle_;
    }

private:
    SrmPulseConfig config_;
    SrmPulseCycle cycle_{};
    int phase_index_ = 0;
    int completed_ = 0;
    int measured_in_cycle_ = 0;
    double elapsed_s_ = 0.0;
    double settle_s_ = 0.0;
    double pulse_s_ = 0.0;
    double previous_current_a_ = 0.0;
    double pulse_l_ = 0.0;
    bool pulse_has_slope_ = false;
    bool pulsing_ = false;
};

}  // namespace controlcore::control
