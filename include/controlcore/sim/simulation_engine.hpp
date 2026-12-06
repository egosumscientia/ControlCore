#pragma once

#include "event_queue.hpp"
#include "physical_model.hpp"
#include "rk4.hpp"
#include "scheduler.hpp"
#include "sha256.hpp"
#include "time.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::sim {

struct EngineConfig {
    TimeNs start_time_ns = 0;
    TimeNs step_ns = kDefaultStepNs;
    std::uint64_t seed = 0;
};

struct Capture {
    TimeNs time_ns = 0;
    std::uint64_t seed = 0;
    State state;
    Inputs inputs;
    Outputs outputs;
    std::string sha256;
};

// Deterministic fixed-step simulation engine. It owns time, scheduling and
// integration; physics lives exclusively in PhysicalModel implementations.
// At every boundary the order is: due events, due tasks, RK4 step.
class SimulationEngine {
public:
    SimulationEngine(EngineConfig config, std::shared_ptr<PhysicalModel> model)
        : config_(config), model_(std::move(model)) {
        if (!model_) {
            throw std::invalid_argument("simulation model must not be null");
        }
        if (config_.step_ns <= 0) {
            throw std::invalid_argument("simulation step must be positive");
        }
        if (config_.start_time_ns < 0) {
            throw std::invalid_argument("start time must be non-negative");
        }
        schema_ = model_->schema();
        scheduler_ = std::make_unique<Scheduler>(config_.start_time_ns, config_.step_ns);
        initialize_state();
    }

    [[nodiscard]] const ModelSchema& schema() const noexcept { return schema_; }
    [[nodiscard]] TimeNs time_ns() const noexcept { return time_ns_; }
    [[nodiscard]] double time_s() const noexcept { return to_seconds(time_ns_); }
    [[nodiscard]] std::uint64_t seed() const noexcept { return config_.seed; }
    [[nodiscard]] bool is_running() const noexcept { return running_; }
    [[nodiscard]] bool is_started() const noexcept { return started_; }

    [[nodiscard]] const State& state() const noexcept { return state_; }
    [[nodiscard]] State& state() noexcept { return state_; }
    [[nodiscard]] const Inputs& inputs() const noexcept { return inputs_; }
    [[nodiscard]] Inputs& inputs() noexcept { return inputs_; }
    [[nodiscard]] const Outputs& outputs() const noexcept { return outputs_; }

    void set_state(std::size_t index, double value) {
        state_.at(index) = checked_value(value, "state");
    }

    void set_input(std::size_t index, double value) {
        inputs_.at(index) = checked_value(value, "input");
    }

    void add_periodic_task(std::string name, TimeNs period_ns, TimeNs offset_ns,
                           int priority, TaskAction action) {
        if (started_) {
            throw std::logic_error("periodic tasks must be registered before starting");
        }
        scheduler_->add_task(std::move(name), period_ns, offset_ns, priority,
                             std::move(action));
    }

    EventId schedule_event(TimeNs time_ns, int priority, EventAction action) {
        if (time_ns < time_ns_) {
            throw std::invalid_argument("event time must not be in the past");
        }
        if (!is_aligned(time_ns - config_.start_time_ns, config_.step_ns)) {
            throw std::invalid_argument(
                "event time must align with the simulation step");
        }
        return events_.schedule(time_ns, priority, std::move(action));
    }

    void start() {
        running_ = true;
        started_ = true;
    }

    void pause() noexcept { running_ = false; }

    // Advances exactly one step. Manual stepping is allowed while paused.
    void step() {
        started_ = true;
        events_.process_due(time_ns_, *this);
        scheduler_->process_due(time_ns_, *this);
        validate_dimensions();

        integrator_.step(*model_, to_seconds(time_ns_),
                         to_seconds(config_.step_ns), state_, inputs_, next_state_);
        state_.swap(next_state_);
        time_ns_ += config_.step_ns;

        for (double value : state_) {
            if (!std::isfinite(value)) {
                throw std::runtime_error("non-finite state produced by model");
            }
        }
        update_outputs();
    }

    // Advances an exact integral number of steps. Requires a running engine.
    void advance(TimeNs duration_ns) {
        if (!running_) {
            throw std::logic_error("advance requires a running simulation");
        }
        if (duration_ns < 0) {
            throw std::invalid_argument("advance duration must be non-negative");
        }
        if (!is_aligned(duration_ns, config_.step_ns)) {
            throw std::invalid_argument(
                "advance duration must be a multiple of the simulation step");
        }
        TimeNs remaining = duration_ns;
        while (remaining > 0 && running_) {
            step();
            remaining -= config_.step_ns;
        }
    }

    void reset() {
        running_ = false;
        started_ = false;
        time_ns_ = config_.start_time_ns;
        scheduler_->reset(config_.start_time_ns);
        events_.clear();
        initialize_state();
    }

    [[nodiscard]] Capture capture() const {
        validate_dimensions();
        Capture result;
        result.time_ns = time_ns_;
        result.seed = config_.seed;
        result.state = state_;
        result.inputs = inputs_;
        result.outputs.resize(schema_.outputs.size());
        model_->outputs(to_seconds(time_ns_), state_, inputs_, result.outputs);
        if (result.outputs.size() != schema_.outputs.size()) {
            throw std::logic_error("model outputs() changed the declared size");
        }
        result.sha256 = compute_hash(result);
        return result;
    }

    [[nodiscard]] const std::vector<PeriodicTask>& tasks() const noexcept {
        return scheduler_->tasks();
    }

private:
    void initialize_state() {
        time_ns_ = config_.start_time_ns;
        state_.assign(schema_.states.size(), 0.0);
        inputs_.assign(schema_.inputs.size(), 0.0);
        outputs_.assign(schema_.outputs.size(), 0.0);
        next_state_.assign(schema_.states.size(), 0.0);
        model_->initialize(state_, inputs_);
        if (state_.size() != schema_.states.size() ||
            inputs_.size() != schema_.inputs.size()) {
            throw std::invalid_argument(
                "model initialize() changed the declared vector sizes");
        }
        for (double value : state_) {
            if (!std::isfinite(value)) {
                throw std::invalid_argument("model produced a non-finite initial state");
            }
        }
        update_outputs();
    }

    void update_outputs() {
        outputs_.assign(schema_.outputs.size(), 0.0);
        model_->outputs(to_seconds(time_ns_), state_, inputs_, outputs_);
        if (outputs_.size() != schema_.outputs.size()) {
            throw std::logic_error("model outputs() changed the declared size");
        }
        for (double value : outputs_) {
            if (!std::isfinite(value)) {
                throw std::runtime_error("non-finite output produced by model");
            }
        }
    }

    void validate_dimensions() const {
        if (state_.size() != schema_.states.size() ||
            inputs_.size() != schema_.inputs.size()) {
            throw std::logic_error(
                "state or input vector size no longer matches the model schema");
        }
    }

    static double checked_value(double value, const char* what) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument(std::string(what) + " must be finite");
        }
        return value;
    }

    static void append_u64(std::vector<std::uint8_t>& bytes, std::uint64_t value) {
        for (int shift = 56; shift >= 0; shift -= 8) {
            bytes.push_back(static_cast<std::uint8_t>(value >> shift));
        }
    }

    static void append_double(std::vector<std::uint8_t>& bytes, double value) {
        append_u64(bytes, std::bit_cast<std::uint64_t>(value));
    }

    static std::string compute_hash(const Capture& capture) {
        std::vector<std::uint8_t> bytes;
        bytes.reserve(32 + capture.state.size() * 8 + capture.inputs.size() * 8 +
                      capture.outputs.size() * 8);
        append_u64(bytes, static_cast<std::uint64_t>(capture.time_ns));
        append_u64(bytes, capture.seed);
        append_u64(bytes, capture.state.size());
        append_u64(bytes, capture.inputs.size());
        append_u64(bytes, capture.outputs.size());
        for (double value : capture.state) append_double(bytes, value);
        for (double value : capture.inputs) append_double(bytes, value);
        for (double value : capture.outputs) append_double(bytes, value);
        return sha256_hex(bytes.data(), bytes.size());
    }

    EngineConfig config_;
    std::shared_ptr<PhysicalModel> model_;
    ModelSchema schema_;
    std::unique_ptr<Scheduler> scheduler_;
    EventQueue events_;
    Rk4Integrator integrator_;
    TimeNs time_ns_ = 0;
    State state_;
    Inputs inputs_;
    Outputs outputs_;
    State next_state_;
    bool running_ = false;
    bool started_ = false;
};

}  // namespace controlcore::sim
