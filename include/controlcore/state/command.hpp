#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>

namespace controlcore::state {

using TimeNs = std::int64_t;

enum class CommandType : std::uint8_t {
    Enable,
    Start,
    Stop,
    Disable,
    Reset
};

enum class CommandSource : std::uint8_t {
    Local,
    Remote
};

enum class RejectionReason : std::uint8_t {
    None,
    InvalidFormat,
    Unauthorized,
    Duplicate,
    Obsolete,
    OutOfSequence,
    Conflict,
    InvalidState,
    SafetyBlocked,
    QueueFull,
    ExecutionFailed,
    VerificationFailed
};

struct Command {
    CommandType type = CommandType::Enable;
    CommandSource source = CommandSource::Local;
    bool authorized = false;
    std::uint32_t sequence = 0;
    TimeNs timestamp_ns = 0;
    double reference_rpm = 0.0;
    bool reference_valid = true;
};

struct CommandOutcome {
    bool received = false;
    bool validated = false;
    bool accepted = false;
    bool executed = false;
    bool verified = false;
    RejectionReason reason = RejectionReason::None;
    CommandType type = CommandType::Enable;
    CommandSource source = CommandSource::Local;
    std::uint32_t sequence = 0;
    TimeNs received_ns = 0;
    TimeNs executed_ns = 0;
    TimeNs verified_ns = 0;
};

struct ExecutionResult {
    bool executed = false;
    bool verified = false;
    RejectionReason reason = RejectionReason::None;
};

using CommandExecutor = std::function<ExecutionResult(const Command&)>;

struct CommandArbiterConfig {
    TimeNs execution_timeout_ns = 100'000'000;
    TimeNs confirmation_timeout_ns = 200'000'000;
    double maximum_reference_rpm = 3000.0;
    std::size_t queue_capacity = 8;

    void validate() const {
        if (execution_timeout_ns <= 0 || confirmation_timeout_ns <= 0 ||
            !(maximum_reference_rpm > 0.0) || queue_capacity == 0) {
            throw std::invalid_argument("invalid command arbiter configuration");
        }
    }
};

// Validates, arbitrates and sequences ordinary commands. Protection priority
// is enforced by the caller: a protection stop is not an ordinary command and
// commands cannot override it.
class CommandArbiter {
public:
    static constexpr std::size_t kHistory = 16;

    explicit CommandArbiter(CommandArbiterConfig config = {})
        : config_(config) {
        config_.validate();
        if (config_.queue_capacity > kQueueCapacity) {
            throw std::invalid_argument("command queue capacity too large");
        }
    }

    CommandOutcome submit(const Command& command, TimeNs now_ns) {
        CommandOutcome outcome;
        outcome.received = true;
        outcome.type = command.type;
        outcome.source = command.source;
        outcome.sequence = command.sequence;
        outcome.received_ns = now_ns;

        const RejectionReason reason = validate(command, now_ns);
        if (reason != RejectionReason::None) {
            outcome.reason = reason;
            record(outcome);
            return outcome;
        }
        if (pending_count_ >= config_.queue_capacity) {
            outcome.reason = RejectionReason::QueueFull;
            record(outcome);
            return outcome;
        }

        outcome.validated = true;
        Command queued = command;
        if (queued.timestamp_ns == 0) queued.timestamp_ns = now_ns;
        pending_[pending_tail_] = queued;
        pending_tail_ = (pending_tail_ + 1) % kQueueCapacity;
        ++pending_count_;
        last_sequence_[index(command.source)] = command.sequence;
        record(outcome);
        return outcome;
    }

    bool process_next(TimeNs now_ns, const CommandExecutor& executor,
                      CommandOutcome& outcome) {
        if (pending_count_ == 0) return false;
        std::size_t selected = pending_head_;
        std::size_t selected_index = 0;
        for (std::size_t i = 1; i < pending_count_; ++i) {
            const std::size_t candidate =
                (pending_head_ + i) % kQueueCapacity;
            if (higher_priority(pending_[candidate], pending_[selected])) {
                selected = candidate;
                selected_index = i;
            }
        }
        const Command command = pending_[selected];
        remove_at(selected_index);

        outcome = CommandOutcome{};
        outcome.received = true;
        outcome.validated = true;
        outcome.type = command.type;
        outcome.source = command.source;
        outcome.sequence = command.sequence;
        outcome.received_ns = now_ns;

        if (now_ns - command.timestamp_ns > config_.execution_timeout_ns) {
            outcome.reason = RejectionReason::Obsolete;
            record(outcome);
            return true;
        }

        reject_conflicts(command, now_ns);

        outcome.accepted = true;
        const ExecutionResult result = executor(command);
        outcome.executed = result.executed;
        outcome.verified = result.verified;
        outcome.reason = result.reason;
        if (result.executed) outcome.executed_ns = now_ns;
        if (result.verified) outcome.verified_ns = now_ns;
        record(outcome);
        return true;
    }

    [[nodiscard]] std::size_t pending_count() const noexcept {
        return pending_count_;
    }
    [[nodiscard]] const std::array<CommandOutcome, kHistory>& history()
        const noexcept {
        return history_;
    }
    [[nodiscard]] std::size_t history_count() const noexcept {
        return history_count_;
    }
    [[nodiscard]] const CommandOutcome& last_outcome() const noexcept {
        return history_[(history_count_ == 0 ? 0 : history_count_ - 1) %
                        kHistory];
    }
    bool apply_config(CommandArbiterConfig config) {
        try {
            config.validate();
        } catch (const std::invalid_argument&) {
            return false;
        }
        if (config.queue_capacity > kQueueCapacity) return false;
        config_ = config;
        return true;
    }

    [[nodiscard]] const CommandArbiterConfig& config() const noexcept {
        return config_;
    }

private:
    static constexpr std::size_t kQueueCapacity = 8;

    static std::size_t index(CommandSource source) noexcept {
        return source == CommandSource::Local ? 0 : 1;
    }

    static int type_priority(CommandType type) noexcept {
        switch (type) {
            case CommandType::Disable: return 5;
            case CommandType::Stop: return 4;
            case CommandType::Reset: return 3;
            case CommandType::Enable: return 2;
            case CommandType::Start: return 1;
        }
        return 0;
    }

    static int source_priority(CommandSource source) noexcept {
        return source == CommandSource::Local ? 1 : 0;
    }

    static bool higher_priority(const Command& a, const Command& b) noexcept {
        const int pa = type_priority(a.type);
        const int pb = type_priority(b.type);
        if (pa != pb) return pa > pb;
        return source_priority(a.source) > source_priority(b.source);
    }

    [[nodiscard]] RejectionReason validate(const Command& command,
                                           TimeNs now_ns) const {
        if (command.sequence == 0) return RejectionReason::InvalidFormat;
        if (command.timestamp_ns > now_ns) {
            return RejectionReason::InvalidFormat;
        }
        const auto source = index(command.source);
        if (command.sequence <= last_sequence_[source]) {
            return command.sequence == last_sequence_[source]
                       ? RejectionReason::Duplicate
                       : RejectionReason::OutOfSequence;
        }
        if (!command.authorized) return RejectionReason::Unauthorized;
        if (command.timestamp_ns != 0 &&
            now_ns - command.timestamp_ns > config_.execution_timeout_ns) {
            return RejectionReason::Obsolete;
        }
        if (command.type == CommandType::Start) {
            if (!command.reference_valid ||
                !std::isfinite(command.reference_rpm) ||
                std::abs(command.reference_rpm) >
                    config_.maximum_reference_rpm) {
                return RejectionReason::InvalidFormat;
            }
        }
        return RejectionReason::None;
    }

    void reject_conflicts(const Command& selected, TimeNs now_ns) {
        if (!(selected.type == CommandType::Stop ||
              selected.type == CommandType::Disable ||
              selected.type == CommandType::Reset)) {
            return;
        }
        std::size_t kept = 0;
        const std::size_t count = pending_count_;
        std::array<Command, kQueueCapacity> copy{};
        for (std::size_t i = 0; i < count; ++i) {
            copy[i] = pending_[(pending_head_ + i) % kQueueCapacity];
        }
        pending_head_ = 0;
        pending_tail_ = 0;
        pending_count_ = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const bool conflict =
                copy[i].type == CommandType::Start ||
                copy[i].type == CommandType::Enable;
            if (!conflict) {
                pending_[pending_tail_] = copy[i];
                pending_tail_ = (pending_tail_ + 1) % kQueueCapacity;
                ++pending_count_;
                ++kept;
            } else {
                CommandOutcome rejected;
                rejected.received = true;
                rejected.validated = true;
                rejected.accepted = false;
                rejected.reason = RejectionReason::Conflict;
                rejected.type = copy[i].type;
                rejected.source = copy[i].source;
                rejected.sequence = copy[i].sequence;
                rejected.received_ns = now_ns;
                record(rejected);
            }
        }
        (void)kept;
    }

    void remove_at(std::size_t offset) {
        for (std::size_t i = offset; i + 1 < pending_count_; ++i) {
            const std::size_t current = (pending_head_ + i) % kQueueCapacity;
            const std::size_t next = (pending_head_ + i + 1) % kQueueCapacity;
            pending_[current] = pending_[next];
        }
        pending_tail_ =
            (pending_tail_ + kQueueCapacity - 1) % kQueueCapacity;
        --pending_count_;
    }

    void record(const CommandOutcome& outcome) {
        history_[history_count_ % kHistory] = outcome;
        ++history_count_;
    }

    CommandArbiterConfig config_;
    std::array<Command, kQueueCapacity> pending_{};
    std::size_t pending_head_ = 0;
    std::size_t pending_tail_ = 0;
    std::size_t pending_count_ = 0;
    std::array<std::uint32_t, 2> last_sequence_{};
    std::array<CommandOutcome, kHistory> history_{};
    std::size_t history_count_ = 0;
};

}  // namespace controlcore::state
