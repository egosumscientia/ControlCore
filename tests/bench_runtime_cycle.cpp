#include "controlcore/api/runtime.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <vector>

namespace {

double percentile(const std::vector<double>& values, double fraction) {
    if (values.empty()) return 0.0;
    const std::size_t index = std::min(
        values.size() - 1,
        static_cast<std::size_t>(std::llround((values.size() - 1) * fraction)));
    return values[index];
}

}  // namespace

int main(int argc, char** argv) {
    const int iterations = argc > 1 ? std::max(1, std::atoi(argv[1])) : 100'000;
    const int warmup = std::max(1, std::min(iterations / 10, 20'000));
    controlcore::api::Runtime runtime;
    for (int i = 0; i < warmup; ++i) runtime.advance_ms(1);

    std::vector<double> durations(static_cast<std::size_t>(iterations));
    for (int i = 0; i < iterations; ++i) {
        const auto start = std::chrono::steady_clock::now();
        runtime.advance_ms(1);
        const auto end = std::chrono::steady_clock::now();
        durations[static_cast<std::size_t>(i)] =
            std::chrono::duration<double, std::micro>(end - start).count();
    }
    std::sort(durations.begin(), durations.end());
    const double mean = std::accumulate(durations.begin(), durations.end(), 0.0) /
                        static_cast<double>(durations.size());
    std::cout << std::fixed << std::setprecision(3)
              << "{\"iterations\":" << iterations
              << ",\"warmup\":" << warmup
              << ",\"mean_us\":" << mean
              << ",\"p50_us\":" << percentile(durations, 0.50)
              << ",\"p95_us\":" << percentile(durations, 0.95)
              << ",\"p99_us\":" << percentile(durations, 0.99)
              << ",\"max_us\":" << durations.back()
              << "}\n";
    return 0;
}
