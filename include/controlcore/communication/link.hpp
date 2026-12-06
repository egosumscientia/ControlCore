#pragma once

#include "controlcore/communication/message.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace controlcore::communication {

struct LinkConfig {
    TimeNs heartbeat_ns = 50'000'000;
    TimeNs stale_timeout_ns = 200'000'000;
    TimeNs reconnect_delay_ns = 500'000'000;
    TimeNs reconnect_attempt_timeout_ns = 1'000'000'000;
    int max_reconnect_attempts = 3;
    bool auto_reconnect = true;

    void validate() const {
        if (heartbeat_ns <= 0 || stale_timeout_ns <= 0 ||
            reconnect_delay_ns <= 0 || reconnect_attempt_timeout_ns <= 0 ||
            max_reconnect_attempts < 0) {
            throw std::invalid_argument("invalid communication link configuration");
        }
        if (heartbeat_ns > stale_timeout_ns) {
            throw std::invalid_argument(
                "heartbeat period cannot exceed the stale timeout");
        }
    }
};

// Supervises one application link. It validates envelope integrity, framing
// sequence and timestamps, detects loss, and gates reconnection. Command
// duplicate, obsolete and out-of-sequence decisions remain B16's
// responsibility: command_sequence is never inspected here.
class LinkSupervisor {
public:
    static constexpr std::size_t kSequenceWindow = 64;

    explicit LinkSupervisor(LinkConfig config = {}) : config_(config) {
        config_.validate();
    }

    // Returns the classification of an inbound message. Only Accepted mutates
    // link state and sequence references.
    MessageStatus receive(const Message& message, TimeNs now_ns) {
        if (!valid_envelope(message, now_ns)) {
            ++invalid_;
            return MessageStatus::Invalid;
        }
        if (now_ns - message.timestamp_ns > config_.stale_timeout_ns) {
            ++stale_;
            return MessageStatus::Stale;
        }
        if (state_ == LinkState::Down) {
            return MessageStatus::NotReady;
        }
        if (seen(message.frame_sequence)) {
            ++duplicates_;
            return MessageStatus::Duplicate;
        }
        if (has_reference_ && message.frame_sequence < last_frame_sequence_) {
            ++out_of_sequence_;
            return MessageStatus::OutOfSequence;
        }

        record(message.frame_sequence);
        last_frame_sequence_ = message.frame_sequence;
        has_reference_ = true;
        last_valid_ns_ = now_ns;
        ++accepted_;
        if (state_ == LinkState::Connecting) {
            state_ = LinkState::Up;
            synchronized_ = false;
            ++recoveries_;
            if (losses_ > 0) recovery_pending_ = true;
            reconnect_attempts_ = 0;
        }
        return MessageStatus::Accepted;
    }

    void tick(TimeNs now_ns) {
        if (state_ == LinkState::Up && last_valid_ns_ != 0 &&
            now_ns - last_valid_ns_ > config_.stale_timeout_ns) {
            lose(now_ns);
        } else if (state_ == LinkState::Up && last_valid_ns_ == 0 &&
                   now_ns > config_.stale_timeout_ns) {
            lose(now_ns);
        }

        if (state_ == LinkState::Down) {
            if (config_.auto_reconnect &&
                reconnect_attempts_ < config_.max_reconnect_attempts &&
                now_ns >= reconnect_at_ns_) {
                begin_attempt(now_ns);
            }
        } else if (state_ == LinkState::Connecting &&
                   now_ns - attempt_started_ns_ >
                       config_.reconnect_attempt_timeout_ns) {
            state_ = LinkState::Down;
            reconnect_at_ns_ = now_ns + config_.reconnect_delay_ns;
        }
    }

    void request_reconnect(TimeNs now_ns) {
        if (state_ != LinkState::Down) return;
        begin_attempt(now_ns);
    }

    // Explicit transport loss (for example a disabled laboratory link). It
    // declares the link down immediately; the owner still applies the safe
    // response and records the loss.
    void force_down(TimeNs now_ns) noexcept {
        if (state_ == LinkState::Down) return;
        state_ = LinkState::Down;
        synchronized_ = false;
        ++losses_;
        reconnect_attempts_ = 0;
        reconnect_at_ns_ = now_ns + config_.reconnect_delay_ns;
    }

    void mark_synchronized() noexcept { synchronized_ = true; }
    [[nodiscard]] bool synchronized() const noexcept { return synchronized_; }
    void invalidate_synchronization() noexcept { synchronized_ = false; }

    [[nodiscard]] bool take_loss_event() noexcept {
        const bool value = loss_pending_;
        loss_pending_ = false;
        return value;
    }
    [[nodiscard]] bool take_recovery_event() noexcept {
        const bool value = recovery_pending_;
        recovery_pending_ = false;
        return value;
    }

    [[nodiscard]] LinkState state() const noexcept { return state_; }
    [[nodiscard]] const LinkConfig& config() const noexcept { return config_; }
    [[nodiscard]] TimeNs last_valid_ns() const noexcept { return last_valid_ns_; }
    [[nodiscard]] std::uint32_t last_frame_sequence() const noexcept {
        return last_frame_sequence_;
    }
    [[nodiscard]] std::uint64_t accepted_count() const noexcept {
        return accepted_;
    }
    [[nodiscard]] std::uint64_t invalid_count() const noexcept {
        return invalid_;
    }
    [[nodiscard]] std::uint64_t duplicate_count() const noexcept {
        return duplicates_;
    }
    [[nodiscard]] std::uint64_t out_of_sequence_count() const noexcept {
        return out_of_sequence_;
    }
    [[nodiscard]] std::uint64_t stale_count() const noexcept { return stale_; }
    [[nodiscard]] std::uint64_t loss_count() const noexcept { return losses_; }
    [[nodiscard]] std::uint64_t recovery_count() const noexcept {
        return recoveries_;
    }
    [[nodiscard]] int reconnect_attempts() const noexcept {
        return reconnect_attempts_;
    }

private:
    [[nodiscard]] bool valid_envelope(const Message& message,
                                      TimeNs now_ns) const noexcept {
        if (message.frame_sequence == 0) return false;
        if (message.timestamp_ns < 0 || message.timestamp_ns > now_ns) {
            return false;
        }
        if (static_cast<std::uint8_t>(message.kind) >
            static_cast<std::uint8_t>(MessageKind::ResyncResponse)) {
            return false;
        }
        return verify_message(message);
    }

    [[nodiscard]] bool seen(std::uint32_t sequence) const noexcept {
        for (std::size_t i = 0; i < seen_count_; ++i) {
            if (seen_[i] == sequence) return true;
        }
        return false;
    }

    void record(std::uint32_t sequence) noexcept {
        seen_[seen_head_] = sequence;
        seen_head_ = (seen_head_ + 1) % kSequenceWindow;
        if (seen_count_ < kSequenceWindow) ++seen_count_;
    }

    void lose(TimeNs now_ns) noexcept {
        state_ = LinkState::Down;
        synchronized_ = false;
        ++losses_;
        loss_pending_ = true;
        reconnect_attempts_ = 0;
        reconnect_at_ns_ = now_ns + config_.reconnect_delay_ns;
    }

    void begin_attempt(TimeNs now_ns) noexcept {
        state_ = LinkState::Connecting;
        attempt_started_ns_ = now_ns;
        ++reconnect_attempts_;
        has_reference_ = false;
        seen_count_ = 0;
        seen_head_ = 0;
    }

    LinkConfig config_;
    LinkState state_ = LinkState::Down;
    bool synchronized_ = false;
    bool has_reference_ = false;
    std::uint32_t last_frame_sequence_ = 0;
    TimeNs last_valid_ns_ = 0;
    TimeNs reconnect_at_ns_ = 0;
    TimeNs attempt_started_ns_ = 0;
    int reconnect_attempts_ = 0;
    bool loss_pending_ = false;
    bool recovery_pending_ = false;
    std::array<std::uint32_t, kSequenceWindow> seen_{};
    std::size_t seen_head_ = 0;
    std::size_t seen_count_ = 0;
    std::uint64_t accepted_ = 0;
    std::uint64_t invalid_ = 0;
    std::uint64_t duplicates_ = 0;
    std::uint64_t out_of_sequence_ = 0;
    std::uint64_t stale_ = 0;
    std::uint64_t losses_ = 0;
    std::uint64_t recoveries_ = 0;
};

// Remote authorization. Authentication and transport security are B20; B19
// only gates critical functions on an authenticated session and role.
class RemoteSession {
public:
    RemoteSession() = default;

    void set(config::Actor value) { actor_ = std::move(value); }
    void clear() noexcept { actor_ = config::Actor{}; }
    [[nodiscard]] const config::Actor& actor() const noexcept { return actor_; }

    [[nodiscard]] bool control_authorized(TimeNs now_ns) const noexcept {
        return actor_.authenticated(now_ns) &&
               config::role_allows(actor_.role, config::Role::Operator);
    }
    [[nodiscard]] bool configuration_authorized(TimeNs now_ns) const noexcept {
        return actor_.authenticated(now_ns) &&
               config::role_allows(actor_.role, config::Role::Technician);
    }

private:
    config::Actor actor_{};
};

}  // namespace controlcore::communication
