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
        if (latched_) {
            output_.trip = true;
            output_.latched = true;
            output_.fault = latched_fault_;
            return output_;
        }

        double maximum = 0.0;
        double minimum = INFINITY;
        for (std::uint8_t k = 0; k < feedback.phase_count &&
                                k < feedback.phase_current_a.size();
             ++k) {
            const double raw = std::abs(feedback.phase_current_a[k]);
            if (!config_.instantaneous_balance) {
                phase_rms_[k] = config_.rms_alpha * raw +
                                (1.0 - config_.rms_alpha) * phase_rms_[k];
            }
            const double value =
                config_.instantaneous_balance ? raw : phase_rms_[k];
            maximum = std::max(maximum, value);
            minimum = std::min(minimum, value);
        }
        output_.maximum_phase_current_a = maximum;

        if (config_.check_phase_balance && enabled && continuous_phase_supply &&
            feedback.phase_count >= 3 && maximum >= config_.minimum_active_current_a) {
            const double mean = [&] {
                double sum = 0.0;
                for (std::uint8_t k = 0; k < feedback.phase_count; ++k) {
                    sum += config_.instantaneous_balance
                               ? std::abs(feedback.phase_current_a[k])
                               : phase_rms_[k];
                }
                return sum / static_cast<double>(feedback.phase_count);
            }();
            double deviation = 0.0;
            for (std::uint8_t k = 0; k < feedback.phase_count; ++k) {
                const double value = config_.instantaneous_balance
                                         ? std::abs(feedback.phase_current_a[k])
                                         : phase_rms_[k];
                deviation = std::max(deviation, std::abs(value - mean));
            }
            output_.phase_loss =
                minimum < config_.phase_loss_fraction * maximum;
            // Deviation relative to the phase mean. A threshold relative to
            // the maximum is algebraically unreachable for valid phase counts
            // once phase_loss (<10 % of maximum) has been excluded.
            output_.phase_imbalance =
                !output_.phase_loss && mean > 0.0 &&
                deviation > config_.imbalance_fraction * mean;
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
        phase_rms_.fill(0.0);
    }

    bool reset() noexcept {
        if (!latched_) return true;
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
    FamilyGuardConfig config_;
    FamilyGuardOutput output_{};
    std::array<double, 8> phase_rms_{};
    bool latched_ = false;
    FamilyFault latched_fault_ = FamilyFault::None;
    FamilyFault pending_fault_ = FamilyFault::None;
    TimeNs pending_since_ns_ = -1;
};

}  // namespace controlcore::protection
