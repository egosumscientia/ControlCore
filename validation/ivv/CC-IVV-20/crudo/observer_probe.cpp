#include "controlcore/control/observers.hpp"
#include <cmath>
#include <cstdio>

int main() {
    using controlcore::control::BackEmfObserver;
    using controlcore::control::BackEmfObserverConfig;
    BackEmfObserverConfig cfg;
    cfg.resistance_ohm = 0.5;
    cfg.inductance_h = 0.002;
    cfg.flux_linkage_wb = 0.05;
    cfg.bandwidth_rad_s = 150.0;
    cfg.pll_bandwidth_rad_s = 80.0;
    cfg.minimum_emf_v = 0.05;
    cfg.maximum_speed_rad_s = 400.0;
    cfg.confidence_time_s = 0.002;
    BackEmfObserver obs(cfg);
    const double dt = 1e-5;
    const double psi = 0.05, R = 0.5, L = 0.002, I = 1.0;
    const double omega = 62.83185307179586;  // 300 rpm mechanical, 2 pole pairs
    double theta = 0.0, max_angle_err = 0.0, max_speed_err = 0.0;
    int valid_samples = 0, samples = 0;
    for (int k = 0; k < 50000; ++k) {
        theta += omega * dt;
        const double ia = I * std::cos(theta);
        const double ib = I * std::sin(theta);
        const double dia = -omega * I * std::sin(theta);
        const double dib = omega * I * std::cos(theta);
        const double ea = -omega * psi * std::sin(theta);
        const double eb = omega * psi * std::cos(theta);
        const double va = R * ia + L * dia + ea;
        const double vb = R * ib + L * dib + eb;
        const auto est = obs.update(va, vb, ia, ib, dt, true);
        if (k * dt > 0.20) {
            ++samples;
            if (est.position_valid && est.speed_valid) ++valid_samples;
            double err = std::remainder(est.position_rad - theta, 2.0 * M_PI);
            max_angle_err = std::max(max_angle_err, std::abs(err));
            max_speed_err = std::max(max_speed_err, std::abs(est.speed_rad_s - omega));
        }
    }
    const auto est = obs.estimate();
    std::printf("position=%.9f speed=%.9f true_speed=%.9f angle_error=%.9f speed_error=%.9f valid_samples=%d/%d confidence=%.6f observable=%d\n",
                est.position_rad, est.speed_rad_s, omega, max_angle_err, max_speed_err,
                valid_samples, samples, est.confidence, est.observable ? 1 : 0);
    return 0;
}
