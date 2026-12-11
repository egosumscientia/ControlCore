#pragma once

#include "controlcore/power/dc_link/dc_link.hpp"
#include "controlcore/power/rectifiers/rectifier.hpp"
#include "controlcore/power/sources/sources.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace controlcore::power {

// The source/link loop is stiff when a small source resistance feeds a bus
// capacitor. A fixed step that does not resolve this mode produces artificial
// energy; the composite rejects it instead of changing the B6 step silently.
inline void validate_source_link_step(double step_s, double resistance,
                                      double capacitance) {
    require_positive(step_s, "simulation step");
    const double time_constant = resistance * capacitance;
    if (time_constant > 0.0) {
        require_condition(
            step_s <= time_constant / 5.0,
            "simulation step does not resolve the source/link time constant");
    }
}

struct DcFrontEndSolution {
    double terminal_voltage = 0.0;
    double source_current = 0.0;
    double source_power = 0.0;
    double source_loss = 0.0;
    DcLinkResult link;
};

[[nodiscard]] inline double dc_source_current(
    const DcSourceParameters& source, double terminal_voltage,
    double open_circuit_voltage, bool enabled) noexcept {
    if (!enabled) return 0.0;
    const double resistance = source.series_resistance;
    double current = (open_circuit_voltage - terminal_voltage) / resistance;
    const double limit = source.current_limit;
    if (std::isfinite(limit) && std::abs(current) > limit &&
        source.foldback_resistance > 0.0) {
        const double total = resistance + source.foldback_resistance;
        if (current > 0.0) {
            current = (open_circuit_voltage - terminal_voltage +
                       source.foldback_resistance * limit) /
                      total;
        } else {
            current = (open_circuit_voltage - terminal_voltage -
                       source.foldback_resistance * limit) /
                      total;
        }
    }
    return current;
}

[[nodiscard]] inline double dc_source_terminal_voltage(
    const DcSourceParameters& source, double current,
    double open_circuit_voltage, bool enabled) noexcept {
    if (!enabled) return 0.0;
    double voltage = open_circuit_voltage -
                     source.series_resistance * current;
    const double limit = source.current_limit;
    if (std::isfinite(limit) && std::abs(current) > limit &&
        source.foldback_resistance > 0.0) {
        voltage -= sign_of(current) * source.foldback_resistance *
                   (std::abs(current) - limit);
    }
    return voltage;
}

// Solves the algebraic source/link/stage loop. The load function must return
// the stage bus current at the supplied terminal voltage. Four fixed-point
// iterations are deterministic and sufficient for the small ESR/R_s ratios
// admitted by the model; the final evaluation is done at the converged voltage.
template <typename LoadFunction>
[[nodiscard]] DcFrontEndSolution solve_dc_front_end(
    const DcSourceParameters& source, const DcLinkModel& link,
    double capacitor_voltage, bool source_enabled, bool bleed_enabled,
    double open_circuit_voltage, LoadFunction&& load_current_at) {
    double terminal_voltage = capacitor_voltage;
    double source_current = 0.0;
    DcLinkResult link_result;
    for (int iteration = 0; iteration < 4; ++iteration) {
        const double load_current = load_current_at(terminal_voltage);
        source_current = dc_source_current(
            source, terminal_voltage, open_circuit_voltage, source_enabled);
        link_result = link.evaluate(capacitor_voltage, source_current,
                                    load_current, bleed_enabled);
        terminal_voltage = link_result.terminal_voltage;
    }
    const double load_current = load_current_at(terminal_voltage);
    source_current = dc_source_current(source, terminal_voltage,
                                       open_circuit_voltage, source_enabled);
    link_result = link.evaluate(capacitor_voltage, source_current,
                                load_current, bleed_enabled);

    DcFrontEndSolution solution;
    solution.terminal_voltage = terminal_voltage;
    solution.source_current = source_current;
    solution.source_power = terminal_voltage * source_current;
    const double limit = source.current_limit;
    const double excess =
        std::isfinite(limit)
            ? std::max(0.0, std::abs(source_current) - limit)
            : 0.0;
    solution.source_loss =
        source.series_resistance * source_current * source_current +
        source.foldback_resistance * excess * std::abs(source_current);
    solution.link = link_result;
    return solution;
}

struct RectifierFrontEndSolution {
    double terminal_voltage = 0.0;
    double source_power = 0.0;
    double source_loss = 0.0;
    RectifierResult rectifier;
    DcLinkResult link;
};

template <typename LoadFunction>
[[nodiscard]] RectifierFrontEndSolution solve_rectifier_front_end(
    const RectifierModel& rectifier, const AcSourceModel& source,
    const DcLinkModel& link, double time_s, double capacitor_voltage,
    bool bleed_enabled, bool power_loss, LoadFunction&& load_current_at) {
    const std::size_t phases = rectifier.three_phase() ? 3u : 1u;
    double voltages[3] = {0.0, 0.0, 0.0};
    if (!power_loss) {
        for (std::size_t k = 0; k < phases; ++k) {
            voltages[k] = source.open_circuit_phase(time_s,
                                                    static_cast<int>(k));
        }
    }
    double terminal_voltage = capacitor_voltage;
    RectifierResult rectifier_result;
    DcLinkResult link_result;
    for (int iteration = 0; iteration < 4; ++iteration) {
        rectifier_result = rectifier.evaluate(
            time_s, voltages, phases, terminal_voltage);
        const double load_current = load_current_at(terminal_voltage);
        link_result = link.evaluate(capacitor_voltage,
                                    rectifier_result.dc_current,
                                    load_current, bleed_enabled);
        terminal_voltage = link_result.terminal_voltage;
    }
    rectifier_result = rectifier.evaluate(time_s, voltages, phases,
                                          terminal_voltage);
    const double load_current = load_current_at(terminal_voltage);
    link_result = link.evaluate(capacitor_voltage, rectifier_result.dc_current,
                                load_current, bleed_enabled);

    RectifierFrontEndSolution solution;
    solution.terminal_voltage = terminal_voltage;
    solution.rectifier = rectifier_result;
    solution.source_power = rectifier_result.input_power -
                            rectifier_result.source_loss;
    solution.source_loss = rectifier_result.source_loss;
    solution.link = link_result;
    return solution;
}

}  // namespace controlcore::power
