#pragma once

#include "../control/types.hpp"
#include "limits.hpp"

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>

namespace controlcore::protection {

// Family-specific protections that do not exist in the DC-oriented B15
// supervisor: phase loss and imbalance for multiphase machines, overspeed for
// every family and loss of field excitation for wound-field machines. The
// generic current/voltage/thermal/feedback protections remain in B15.
enum class FamilyFault : std::uint8_t {
    None,
    PhaseLoss,
    PhaseImbalance,
    Overspeed,
    FieldLoss,
    StepLoss
};

[[nodiscard]] inline const char* family_fault_name(FamilyFault value) noexcept {
    switch (value) {
        case FamilyFault::None: return "";
        case FamilyFault::PhaseLoss: return "PhaseLoss";
        case FamilyFault::PhaseImbalance: return "PhaseImbalance";
        case FamilyFault::Overspeed: return "Overspeed";
        case FamilyFault::FieldLoss: return "FieldLoss";
        case FamilyFault::StepLoss: return "StepLoss";
    }
    return "Unknown";
}

struct FamilyGuardConfig {
    bool check_phase_balance = true;
    double phase_loss_fraction = 0.10;
    double imbalance_fraction = 0.80;
    double minimum_active_current_a = 0.25;
    double maximum_speed_rpm = 3300.0;
    double minimum_field_current_a = 0.05;
    // Exponential forgetting factor of the squared-current RMS estimator.
    // At a 1 ms cadence alpha=0.1 gives a time constant
    // tau = -1 ms / ln(1-alpha) = 9.49 ms; the estimator is sample-based
    // because the guard has no time base. phase_loss_fraction and
    // imbalance_fraction are ratios between phases, so they are unchanged;
    // minimum_active_current_a is now an RMS threshold (11 % above the
    // mean-absolute value of a sinusoid).
    double rms_alpha = 0.10;
    bool instantaneous_balance = false;
    bool check_following_error = false;
    double maximum_following_error_rad = 0.50;
    TimeNs confirmation_ns = 100'000'000;

    void validate() const {
        if (!(phase_loss_fraction >= 0.0 && phase_loss_fraction < 1.0) ||
            !(imbalance_fraction >= 0.0 && imbalance_fraction < 1.0) ||
            !(minimum_active_current_a >= 0.0) ||
            !(maximum_speed_rpm > 0.0) ||
            !(minimum_field_current_a >= 0.0) ||
            !(maximum_following_error_rad > 0.0) ||
            !(rms_alpha > 0.0 && rms_alpha <= 1.0) || confirmation_ns <= 0) {
            throw std::invalid_argument("invalid family guard configuration");
        }
    }
};

struct FamilyGuardOutput {
    bool trip = false;
    bool latched = false;
    FamilyFault fault = FamilyFault::None;
    bool phase_loss = false;
    bool phase_imbalance = false;
    bool overspeed = false;
    bool field_loss = false;
    bool step_loss = false;
    double maximum_phase_current_a = 0.0;
};

class FamilyGuard {
public:
    explicit FamilyGuard(FamilyGuardConfig config = {}) : config_(config) {
        config_.validate();
    }

    FamilyGuardOutput update(TimeNs now_ns, const control::FamilyFeedback& feedback,
                             bool enabled, bool field_expected,
                             bool continuous_phase_supply = true) {
        output_ = FamilyGuardOutput{};
        // Measurement filtering continues while latched so a conditioned
        // reset can use current evidence instead of the pre-fault samples.
        update_phase_filters(feedback);
        if (latched_) {
            output_.trip = true;
            output_.latched = true;
            output_.fault = latched_fault_;
            return output_;
        }

        const PhaseMetrics metrics = phase_metrics(feedback);
        output_.maximum_phase_current_a = metrics.maximum;

        if (config_.check_phase_balance && enabled && continuous_phase_supply &&
            feedback.phase_count >= 3 &&
            metrics.maximum >= config_.minimum_active_current_a) {
            output_.phase_loss =
                metrics.minimum < config_.phase_loss_fraction * metrics.maximum;
            // Deviation relative to the phase mean. A threshold relative to
            // the maximum is algebraically unreachable for valid phase counts
            // once phase_loss (<10 % of maximum) has been excluded.
            output_.phase_imbalance =
                !output_.phase_loss && metrics.mean > 0.0 &&
                metrics.deviation > config_.imbalance_fraction * metrics.mean;
        }
        output_.overspeed =
            feedback.speed_valid &&
            std::abs(feedback.speed_rpm) > config_.maximum_speed_rpm;
        output_.field_loss =
            field_expected && feedback.field_valid &&
            std::abs(feedback.field_current_a) <
                config_.minimum_field_current_a;
        output_.step_loss =
            config_.check_following_error && enabled &&
            feedback.following_error_valid &&
            std::abs(feedback.following_error_rad) >
                config_.maximum_following_error_rad;

        FamilyFault candidate = FamilyFault::None;
        if (output_.phase_loss) candidate = FamilyFault::PhaseLoss;
        else if (output_.phase_imbalance) candidate = FamilyFault::PhaseImbalance;
        else if (output_.overspeed) candidate = FamilyFault::Overspeed;
        else if (output_.field_loss) candidate = FamilyFault::FieldLoss;
        else if (output_.step_loss) candidate = FamilyFault::StepLoss;

        if (candidate == FamilyFault::None) {
            pending_since_ns_ = -1;
            return output_;
        }
        if (pending_fault_ != candidate || pending_since_ns_ < 0) {
            pending_fault_ = candidate;
            pending_since_ns_ = now_ns;
        }
        if (now_ns - pending_since_ns_ >= config_.confirmation_ns) {
            latched_ = true;
            latched_fault_ = candidate;
            output_.trip = true;
            output_.latched = true;
            output_.fault = candidate;
        }
        return output_;
    }

    void apply_config(FamilyGuardConfig config) {
        config.validate();
        config_ = config;
        phase_rms_squared_.fill(0.0);
    }

    // A latched family fault is cleared only when its cause can be verified
    // as absent with current, valid feedback. If the required evidence is not
    // available (for example, phase currents with the drive de-energized),
    // the latch is preserved: the caller must repair and verify the axis
    // before a new enable. The method never enables power or starts motion.
    bool reset(const control::FamilyFeedback& feedback, bool enabled,
               bool field_expected,
               bool continuous_phase_supply = true) {
        if (!latched_) return true;
        if (!reset_conditions_clear(feedback, enabled, field_expected,
                                    continuous_phase_supply)) {
            return false;
        }
        latched_ = false;
        latched_fault_ = FamilyFault::None;
        pending_fault_ = FamilyFault::None;
        pending_since_ns_ = -1;
        return true;
    }

    [[nodiscard]] bool latched() const noexcept { return latched_; }
    [[nodiscard]] const FamilyGuardConfig& config() const noexcept {
        return config_;
    }
    [[nodiscard]] const FamilyGuardOutput& output() const noexcept {
        return output_;
    }

private:
    struct PhaseMetrics {
        double maximum = 0.0;
        double minimum = 0.0;
        double mean = 0.0;
        double deviation = 0.0;
    };

    void update_phase_filters(const control::FamilyFeedback& feedback) {
        if (config_.instantaneous_balance) return;
        for (std::uint8_t k = 0;
             k < feedback.phase_count && k < phase_rms_squared_.size(); ++k) {
            const double raw = feedback.phase_current_a[k];
            // A non-finite sample would poison the recursive mean square;
            // the previous estimate is kept and the channel is handled by
            // the generic current-validity supervision.
            if (!std::isfinite(raw)) continue;
            phase_rms_squared_[k] =
                config_.rms_alpha * raw * raw +
                (1.0 - config_.rms_alpha) * phase_rms_squared_[k];
        }
    }

    [[nodiscard]] PhaseMetrics phase_metrics(
        const control::FamilyFeedback& feedback) const {
        PhaseMetrics metrics;
        const std::uint8_t count = std::min<std::uint8_t>(
            feedback.phase_count,
            static_cast<std::uint8_t>(feedback.phase_current_a.size()));
        if (count == 0) return metrics;
        metrics.minimum = INFINITY;
        double sum = 0.0;
        for (std::uint8_t k = 0; k < count; ++k) {
            const double value = config_.instantaneous_balance
                                     ? std::abs(feedback.phase_current_a[k])
                                     : std::sqrt(phase_rms_squared_[k]);
            metrics.maximum = std::max(metrics.maximum, value);
            metrics.minimum = std::min(metrics.minimum, value);
            sum += value;
        }
        metrics.mean = sum / static_cast<double>(count);
        for (std::uint8_t k = 0; k < count; ++k) {
            const double value = config_.instantaneous_balance
                                     ? std::abs(feedback.phase_current_a[k])
                                     : std::sqrt(phase_rms_squared_[k]);
            metrics.deviation =
                std::max(metrics.deviation, std::abs(value - metrics.mean));
        }
        return metrics;
    }

    [[nodiscard]] bool reset_conditions_clear(
        const control::FamilyFeedback& feedback, bool enabled,
        bool field_expected, bool continuous_phase_supply) {
        update_phase_filters(feedback);
        const PhaseMetrics metrics = phase_metrics(feedback);
        const bool phase_evidence =
            enabled && continuous_phase_supply && feedback.phase_count >= 3 &&
            metrics.maximum >= config_.minimum_active_current_a;
        const bool phase_clear =
            phase_evidence &&
            metrics.minimum >= config_.phase_loss_fraction * metrics.maximum &&
            !(metrics.mean > 0.0 &&
              metrics.deviation > config_.imbalance_fraction * metrics.mean);
        const bool phase_latched =
            latched_fault_ == FamilyFault::PhaseLoss ||
            latched_fault_ == FamilyFault::PhaseImbalance;
        if (phase_latched && !phase_clear) return false;
        if (phase_evidence && !phase_clear) return false;

        const bool speed_clear =
            feedback.speed_valid &&
            std::abs(feedback.speed_rpm) <= config_.maximum_speed_rpm;
        if (latched_fault_ == FamilyFault::Overspeed && !speed_clear) {
            return false;
        }
        if (feedback.speed_valid && !speed_clear) return false;

        if (field_expected || latched_fault_ == FamilyFault::FieldLoss) {
            const bool field_clear =
                feedback.field_valid &&
                std::abs(feedback.field_current_a) >=
                    config_.minimum_field_current_a;
            if (latched_fault_ == FamilyFault::FieldLoss && !field_clear) {
                return false;
            }
            if (feedback.field_valid && !field_clear) return false;
        }

        if (config_.check_following_error ||
            latched_fault_ == FamilyFault::StepLoss) {
            const bool step_clear =
                feedback.following_error_valid &&
                std::abs(feedback.following_error_rad) <=
                    config_.maximum_following_error_rad;
            if (latched_fault_ == FamilyFault::StepLoss && !step_clear) {
                return false;
            }
            if (feedback.following_error_valid && !step_clear) return false;
        }
        return true;
    }

    FamilyGuardConfig config_;
    FamilyGuardOutput output_{};
    std::array<double, 8> phase_rms_squared_{};
    bool latched_ = false;
    FamilyFault latched_fault_ = FamilyFault::None;
    FamilyFault pending_fault_ = FamilyFault::None;
    TimeNs pending_since_ns_ = -1;
};

}  // namespace controlcore::protection
