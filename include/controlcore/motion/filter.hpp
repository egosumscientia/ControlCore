#pragma once

#include <cmath>
#include <stdexcept>

namespace controlcore::motion {

// Second-order Butterworth low-pass with bilinear transform and frequency
// prewarping. The approved profile uses 20 Hz at a 1 ms control period.
class Butterworth2 {
public:
    Butterworth2(double cutoff_hz, double sample_period_s) {
        if (!(cutoff_hz > 0.0) || !(sample_period_s > 0.0)) {
            throw std::invalid_argument("invalid Butterworth parameters");
        }
        const double fs = 1.0 / sample_period_s;
        if (!(cutoff_hz < 0.5 * fs)) {
            throw std::invalid_argument(
                "Butterworth cutoff must be below Nyquist");
        }
        const double k = std::tan(kPi * cutoff_hz * sample_period_s);
        const double norm = 1.0 / (1.0 + kSqrt2 * k + k * k);
        b0_ = k * k * norm;
        b1_ = 2.0 * b0_;
        b2_ = b0_;
        a1_ = 2.0 * (k * k - 1.0) * norm;
        a2_ = (1.0 - kSqrt2 * k + k * k) * norm;
        reset();
    }

    void reset(double value = 0.0) noexcept {
        x1_ = value;
        x2_ = value;
        y1_ = value;
        y2_ = value;
        y_ = value;
    }

    [[nodiscard]] double update(double input) noexcept {
        const double output = b0_ * input + b1_ * x1_ + b2_ * x2_ -
                              a1_ * y1_ - a2_ * y2_;
        x2_ = x1_;
        x1_ = input;
        y2_ = y1_;
        y1_ = output;
        y_ = output;
        return output;
    }

    [[nodiscard]] double value() const noexcept { return y_; }
    [[nodiscard]] double b0() const noexcept { return b0_; }
    [[nodiscard]] double b1() const noexcept { return b1_; }
    [[nodiscard]] double b2() const noexcept { return b2_; }
    [[nodiscard]] double a1() const noexcept { return a1_; }
    [[nodiscard]] double a2() const noexcept { return a2_; }

private:
    static constexpr double kPi = 3.14159265358979323846;
    static constexpr double kSqrt2 = 1.41421356237309504880;
    double b0_ = 0.0;
    double b1_ = 0.0;
    double b2_ = 0.0;
    double a1_ = 0.0;
    double a2_ = 0.0;
    double x1_ = 0.0;
    double x2_ = 0.0;
    double y1_ = 0.0;
    double y2_ = 0.0;
    double y_ = 0.0;
};

}  // namespace controlcore::motion
