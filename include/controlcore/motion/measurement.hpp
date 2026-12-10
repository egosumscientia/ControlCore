#pragma once

#include "controlcore/hal/hardware.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace controlcore::motion {

enum class MeasurementStatus {
    Ok,
    NoEdges,
    BelowResolution,
    Stale,
    Invalid
};

struct MtConfig {
    int counts_per_revolution = 4000;
    hal::TimeNs window_ns = 5'000'000;
    hal::TimeNs timeout_ns = 20'000'000;
    double maximum_speed_rpm = 3300.0;

    void validate() const {
        if (counts_per_revolution <= 0 || window_ns <= 0 ||
            timeout_ns <= 0 || !(maximum_speed_rpm > 0.0)) {
            throw std::invalid_argument("invalid M/T configuration");
        }
    }
};

struct SpeedMeasurement {
    double speed_rpm = 0.0;
    int direction = 0;
    double resolution_rpm = 0.0;
    bool valid = false;
    MeasurementStatus status = MeasurementStatus::NoEdges;
};

// Windowed M/T estimator. It measures the time between the first and last
// observed count changes inside the window and derives speed from the count
// difference. The virtual implementation uses the control-loop sample marks;
// hardware edge capture belongs to B22/B24. A measurement is held for at most
// timeout_ns; after that it is stale and invalid.
class MtSpeedEstimator {
public:
    explicit MtSpeedEstimator(MtConfig config) : config_(config) {
        config_.validate();
    }

    void reset(double seeded_speed_rpm = 0.0, bool seeded_valid = false) {
        initialized_ = false;
        window_start_ns_ = 0;
        previous_count_ = 0;
        first_edge_ns_ = 0;
        last_edge_ns_ = 0;
        first_count_ = 0;
        last_count_ = 0;
        edge_events_ = 0;
        last_observed_edge_ns_ = 0;
        last_measurement_ns_ = 0;
        last_update_ns_ = 0;
        has_measurement_ = seeded_valid;
        seeded_valid_ = seeded_valid;
        last_speed_rpm_ = seeded_speed_rpm;
        last_direction_ = seeded_speed_rpm > 0.0
                              ? 1
                              : (seeded_speed_rpm < 0.0 ? -1 : 0);
        last_resolution_rpm_ = 0.0;
    }

    SpeedMeasurement update(hal::TimeNs now_ns, std::int32_t count) {
        SpeedMeasurement result;
        if (!initialized_) {
            initialized_ = true;
            window_start_ns_ = now_ns;
            last_update_ns_ = now_ns;
            previous_count_ = count;
            first_count_ = count;
            last_count_ = count;
            if (seeded_valid_) {
                result.speed_rpm = last_speed_rpm_;
                result.direction = last_direction_;
                result.resolution_rpm = last_resolution_rpm_;
                result.valid = true;
                result.status = MeasurementStatus::Ok;
            } else {
                result.status = MeasurementStatus::NoEdges;
            }
            return result;
        }
        if (now_ns <= last_update_ns_) {
            result.valid = false;
            result.status = MeasurementStatus::Invalid;
            return result;
        }
        last_update_ns_ = now_ns;

        if (count != previous_count_) {
            if (edge_events_ == 0) {
                first_edge_ns_ = now_ns;
                first_count_ = count;
            }
            last_edge_ns_ = now_ns;
            last_count_ = count;
            // Only the distinction 0, 1 or at least 2 edges is used; capping
            // the counter keeps it meaningful over multi-hour runs.
            if (edge_events_ < 2) ++edge_events_;
            last_observed_edge_ns_ = now_ns;
        }
        previous_count_ = count;

        if (now_ns - window_start_ns_ >= config_.window_ns) {
            bool rejected = false;
            const bool enough_edges = edge_events_ >= 2 &&
                                      last_edge_ns_ > first_edge_ns_;
            if (enough_edges) {
                const double delta_seconds =
                    static_cast<double>(last_edge_ns_ - first_edge_ns_) *
                    1.0e-9;
                // The hardware counter is a 32-bit quantity that wraps modulo
                // 2^32. Subtracting in 64 bits would overflow at the signed
                // boundary, so the modular difference is formed in uint32 and
                // mapped to the signed range [-2^31, 2^31-1]. The envelope is
                // |delta| < 2^31 counts: at the declared 3300 rpm and 4000
                // counts/rev that takes about 2.7 h, far beyond the 5 ms
                // window. The 1.2*omega_max rejection remains the physical
                // guard.
                const std::uint32_t delta_bits =
                    static_cast<std::uint32_t>(last_count_) -
                    static_cast<std::uint32_t>(first_count_);
                const std::int64_t delta_count =
                    delta_bits <= 0x7FFFFFFFu
                        ? static_cast<std::int64_t>(delta_bits)
                        : static_cast<std::int64_t>(delta_bits) - 0x100000000LL;
                const double speed =
                    static_cast<double>(delta_count) * 60.0 /
                    (static_cast<double>(config_.counts_per_revolution) *
                     delta_seconds);
                if (std::abs(speed) > config_.maximum_speed_rpm * 1.2) {
                    result.status = MeasurementStatus::Invalid;
                    rejected = true;
                } else {
                    result.speed_rpm = speed;
                    result.direction = delta_count > 0
                                           ? 1
                                           : (delta_count < 0 ? -1 : 0);
                    result.resolution_rpm =
                        60.0 /
                        (static_cast<double>(config_.counts_per_revolution) *
                         delta_seconds);
                    result.valid = true;
                    result.status = MeasurementStatus::Ok;
                    last_speed_rpm_ = speed;
                    last_direction_ = result.direction;
                    last_resolution_rpm_ = result.resolution_rpm;
                    last_measurement_ns_ = now_ns;
                    has_measurement_ = true;
                }
            } else if (edge_events_ == 0) {
                if (last_observed_edge_ns_ == 0) {
                    result.status = MeasurementStatus::NoEdges;
                } else if (now_ns - last_observed_edge_ns_ >=
                           config_.timeout_ns) {
                    result.status = MeasurementStatus::Stale;
                } else {
                    result.status = MeasurementStatus::BelowResolution;
                }
            } else {
                result.status = MeasurementStatus::BelowResolution;
            }
            window_start_ns_ = now_ns;
            previous_count_ = count;
            first_count_ = count;
            last_count_ = count;
            edge_events_ = 0;
            first_edge_ns_ = 0;
            last_edge_ns_ = 0;
            if (result.valid || rejected) return result;
        } else if (has_measurement_ &&
                   now_ns - last_measurement_ns_ <= config_.timeout_ns) {
            result.speed_rpm = last_speed_rpm_;
            result.direction = last_direction_;
            result.resolution_rpm = last_resolution_rpm_;
            result.valid = true;
            result.status = MeasurementStatus::Ok;
            return result;
        } else if (seeded_valid_ && !has_measurement_ &&
                   now_ns - window_start_ns_ < config_.timeout_ns) {
            result.speed_rpm = last_speed_rpm_;
            result.direction = last_direction_;
            result.resolution_rpm = last_resolution_rpm_;
            result.valid = true;
            result.status = MeasurementStatus::Ok;
            return result;
        }

        if (has_measurement_) {
            if (now_ns - last_measurement_ns_ >= config_.timeout_ns) {
                result.status = MeasurementStatus::Stale;
            } else {
                result.speed_rpm = last_speed_rpm_;
                result.direction = last_direction_;
                result.resolution_rpm = last_resolution_rpm_;
                result.valid = true;
                result.status = MeasurementStatus::Ok;
            }
        } else if (last_observed_edge_ns_ == 0) {
            result.status = MeasurementStatus::NoEdges;
        } else if (now_ns - last_observed_edge_ns_ >= config_.timeout_ns) {
            result.status = MeasurementStatus::Stale;
        } else {
            result.status = MeasurementStatus::BelowResolution;
        }
        return result;
    }

    [[nodiscard]] const MtConfig& config() const noexcept { return config_; }

private:
    MtConfig config_;
    bool initialized_ = false;
    hal::TimeNs window_start_ns_ = 0;
    hal::TimeNs last_update_ns_ = 0;
    std::int32_t previous_count_ = 0;
    hal::TimeNs first_edge_ns_ = 0;
    hal::TimeNs last_edge_ns_ = 0;
    std::int32_t first_count_ = 0;
    std::int32_t last_count_ = 0;
    std::uint32_t edge_events_ = 0;
    hal::TimeNs last_observed_edge_ns_ = 0;
    hal::TimeNs last_measurement_ns_ = 0;
    bool has_measurement_ = false;
    bool seeded_valid_ = false;
    double last_speed_rpm_ = 0.0;
    int last_direction_ = 0;
    double last_resolution_rpm_ = 0.0;
};

}  // namespace controlcore::motion
