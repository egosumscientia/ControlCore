#pragma once

#include "time.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::sim {

class SimulationEngine;

using TaskAction = std::function<void(SimulationEngine&)>;

struct PeriodicTask {
    std::string name;
    TimeNs period_ns = 0;
    TimeNs offset_ns = 0;
    int priority = 0;
    std::uint64_t order = 0;
    TimeNs next_due_ns = 0;
    TaskAction action;
};

// Multirate scheduler with integral next-due arithmetic. Periods and offsets
// must be multiples of the engine step, which removes accumulated time drift.
// At a boundary, tasks run in (priority, registration order).
class Scheduler {
public:
    Scheduler(TimeNs start_ns, TimeNs step_ns)
        : start_ns_(start_ns), step_ns_(step_ns) {}

    void add_task(std::string name, TimeNs period_ns, TimeNs offset_ns,
                  int priority, TaskAction action) {
        if (!action) {
            throw std::invalid_argument("task action must not be empty");
        }
        if (period_ns <= 0) {
            throw std::invalid_argument("task period must be positive");
        }
        if (offset_ns < 0 || offset_ns >= period_ns) {
            throw std::invalid_argument("task offset must satisfy 0 <= offset < period");
        }
        if (period_ns % step_ns_ != 0) {
            throw std::invalid_argument("task period must be a multiple of the simulation step");
        }
        if (offset_ns % step_ns_ != 0) {
            throw std::invalid_argument("task offset must be a multiple of the simulation step");
        }
        tasks_.push_back(PeriodicTask{std::move(name), period_ns, offset_ns,
                                      priority, next_order_++, start_ns_ + offset_ns,
                                      std::move(action)});
    }

    void process_due(TimeNs now_ns, SimulationEngine& engine) {
        std::vector<std::size_t> due;
        for (std::size_t i = 0; i < tasks_.size(); ++i) {
            if (tasks_[i].next_due_ns < now_ns) {
                throw std::logic_error("task scheduling drift detected");
            }
            if (tasks_[i].next_due_ns == now_ns) due.push_back(i);
        }
        std::sort(due.begin(), due.end(), [this](std::size_t a, std::size_t b) {
            if (tasks_[a].priority != tasks_[b].priority) {
                return tasks_[a].priority < tasks_[b].priority;
            }
            return tasks_[a].order < tasks_[b].order;
        });
        for (std::size_t index : due) {
            tasks_[index].action(engine);
            tasks_[index].next_due_ns += tasks_[index].period_ns;
        }
    }

    void reset(TimeNs start_ns) {
        start_ns_ = start_ns;
        for (auto& task : tasks_) {
            task.next_due_ns = start_ns_ + task.offset_ns;
        }
    }

    [[nodiscard]] const std::vector<PeriodicTask>& tasks() const noexcept {
        return tasks_;
    }

private:
    TimeNs start_ns_;
    TimeNs step_ns_;
    std::vector<PeriodicTask> tasks_;
    std::uint64_t next_order_ = 0;
};

}  // namespace controlcore::sim
