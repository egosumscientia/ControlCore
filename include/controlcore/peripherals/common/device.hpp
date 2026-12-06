#pragma once

#include "parameters.hpp"
#include "registers.hpp"
#include "controlcore/sim/simulation_engine.hpp"

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace controlcore::peripherals {

// Common contract for register-visible virtual devices. Buses and peripherals
// share it without depending on each other's internals.
class VirtualDevice {
public:
    virtual ~VirtualDevice() = default;
    [[nodiscard]] virtual std::uint32_t read(std::uint32_t index) = 0;
    virtual void write(std::uint32_t index, std::uint32_t value) = 0;
    virtual void tick(TimeNs now_ns) = 0;
    [[nodiscard]] virtual bool present() const noexcept { return true; }
};

class RegisterDevice final : public VirtualDevice {
public:
    explicit RegisterDevice(std::vector<RegisterSpec> specs)
        : bank_(std::move(specs)) {}

    [[nodiscard]] std::uint32_t read(std::uint32_t index) override {
        return bank_.read(index);
    }
    void write(std::uint32_t index, std::uint32_t value) override {
        bank_.write(index, value);
    }
    void tick(TimeNs) override {}
    [[nodiscard]] RegisterBank& bank() noexcept { return bank_; }
    [[nodiscard]] const RegisterBank& bank() const noexcept { return bank_; }

private:
    RegisterBank bank_;
};

// Drives every attached ticker from one B6 periodic task. The caller chooses
// the period; the scheduler does not change the B6 step.
class PeripheralScheduler {
public:
    void add(std::function<void(TimeNs)> ticker) {
        tickers_.push_back(std::move(ticker));
    }

    void tick(TimeNs now_ns) {
        for (auto& ticker : tickers_) ticker(now_ns);
    }

    void attach(sim::SimulationEngine& engine, TimeNs period_ns,
                int priority = 0) {
        engine.add_periodic_task(
            "b10_peripherals", period_ns, 0, priority,
            [this](sim::SimulationEngine& e) { tick(e.time_ns()); });
    }

private:
    std::vector<std::function<void(TimeNs)>> tickers_;
};

}  // namespace controlcore::peripherals
