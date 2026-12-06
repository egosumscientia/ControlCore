#pragma once

#include "controlcore/hal/hardware.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::core {

using TaskAction = std::function<void(hal::TimeNs)>;

// Deterministic fixed-step executor for the portable core. It owns no clock:
// the caller supplies each boundary through tick(). Tasks are ordered by
// (priority, registration order) and run without allocation in the control
// path. A clock jump or a period/offset that is not a multiple of the step is
// rejected instead of being silently corrected.
class Executor {
public:
    Executor(hal::TimeNs start_ns, hal::TimeNs step_ns)
        : start_ns_(start_ns), step_ns_(step_ns), next_boundary_ns_(start_ns) {
        if (start_ns < 0) {
            throw std::invalid_argument("executor start must be non-negative");
        }
        if (step_ns <= 0) {
            throw std::invalid_argument("executor step must be positive");
        }
    }

    void add_task(std::string name, hal::TimeNs period_ns,
                  hal::TimeNs offset_ns, int priority, TaskAction action) {
        if (started_) {
            throw std::logic_error(
                "executor tasks must be registered before the first tick");
        }
        if (!action) {
            throw std::invalid_argument("executor task action is empty");
        }
        if (period_ns <= 0 || offset_ns < 0 || offset_ns >= period_ns) {
            throw std::invalid_argument("executor task timing is invalid");
        }
        if (period_ns % step_ns_ != 0 || offset_ns % step_ns_ != 0) {
            throw std::invalid_argument(
                "executor task timing must align with the step");
        }
        tasks_.push_back(Task{std::move(name), period_ns, offset_ns, priority,
                              next_order_++, start_ns_ + offset_ns,
                              std::move(action)});
        std::sort(tasks_.begin(), tasks_.end(),
                  [](const Task& a, const Task& b) {
                      if (a.priority != b.priority) {
                          return a.priority < b.priority;
                      }
                      return a.order < b.order;
                  });
    }

    void tick(hal::TimeNs now_ns) {
        if (now_ns != next_boundary_ns_) {
            throw std::logic_error(
                "executor tick does not match the next boundary");
        }
        started_ = true;
        for (Task& task : tasks_) {
            if (task.next_due_ns == now_ns) {
                task.action(now_ns);
                task.next_due_ns += task.period_ns;
            }
        }
        next_boundary_ns_ += step_ns_;
    }

    [[nodiscard]] hal::TimeNs start_ns() const noexcept { return start_ns_; }
    [[nodiscard]] hal::TimeNs step_ns() const noexcept { return step_ns_; }
    [[nodiscard]] hal::TimeNs next_boundary_ns() const noexcept {
        return next_boundary_ns_;
    }
    [[nodiscard]] std::size_t task_count() const noexcept {
        return tasks_.size();
    }

private:
    struct Task {
        std::string name;
        hal::TimeNs period_ns = 0;
        hal::TimeNs offset_ns = 0;
        int priority = 0;
        std::uint64_t order = 0;
        hal::TimeNs next_due_ns = 0;
        TaskAction action;
    };

    hal::TimeNs start_ns_;
    hal::TimeNs step_ns_;
    hal::TimeNs next_boundary_ns_;
    std::vector<Task> tasks_;
    std::uint64_t next_order_ = 0;
    bool started_ = false;
};

}  // namespace controlcore::core
