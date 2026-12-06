#pragma once

#include "controlcore/core/executor.hpp"
#include "controlcore/hal/hardware.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace controlcore::core {

// Portable L2 kernel skeleton. It wires the HAL context to the deterministic
// executor and owns no control, state machine, protection or persistence.
// B14–B18 register their tasks and components on this contract.
class Kernel {
public:
    Kernel(hal::HardwareContext hardware, hal::TimeNs start_ns,
           hal::TimeNs step_ns)
        : hardware_(hardware),
          executor_(start_ns, step_ns),
          start_ns_(start_ns) {
        if (hardware_.clock == nullptr) {
            throw std::invalid_argument("core kernel requires a HAL clock");
        }
    }

    void initialize() {
        if (initialized_) {
            throw std::logic_error("core kernel already initialized");
        }
        if (hardware_.clock->now_ns() != start_ns_) {
            throw std::logic_error(
                "core kernel start does not match the HAL clock");
        }
        executor_.tick(start_ns_);
        initialized_ = true;
    }

    void step() {
        if (!initialized_) {
            throw std::logic_error("core kernel is not initialized");
        }
        executor_.tick(hardware_.clock->now_ns());
    }

    void add_task(std::string name, hal::TimeNs period_ns,
                  hal::TimeNs offset_ns, int priority, TaskAction action) {
        executor_.add_task(std::move(name), period_ns, offset_ns, priority,
                           std::move(action));
    }

    [[nodiscard]] hal::TimeNs now_ns() const {
        return hardware_.clock->now_ns();
    }

    [[nodiscard]] const hal::HardwareContext& hardware() const noexcept {
        return hardware_;
    }

    [[nodiscard]] hal::HardwareContext& hardware() noexcept {
        return hardware_;
    }

    [[nodiscard]] const Executor& executor() const noexcept {
        return executor_;
    }

    [[nodiscard]] bool initialized() const noexcept { return initialized_; }

private:
    hal::HardwareContext hardware_;
    Executor executor_;
    hal::TimeNs start_ns_;
    bool initialized_ = false;
};

}  // namespace controlcore::core
