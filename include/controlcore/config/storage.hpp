#pragma once

#include "controlcore/config/configuration.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace controlcore::config {

enum class Slot : std::uint8_t { A, B };

// Portable non-volatile storage contract. The physical medium is selected in
// B22; simulation and future firmware provide the same two-slot interface.
class NonVolatileStorage {
public:
    virtual ~NonVolatileStorage() = default;
    [[nodiscard]] virtual bool read(Slot slot, std::string& data) const = 0;
    virtual bool write(Slot slot, const std::string& data) = 0;
    virtual bool erase(Slot slot) = 0;
};

// Deterministic simulation medium with explicit write-failure injection.
class MemoryNvStorage final : public NonVolatileStorage {
public:
    enum class FailureMode : std::uint8_t { None, RefuseWrite, PartialWrite };

    [[nodiscard]] bool read(Slot slot, std::string& data) const override {
        data = data_[index(slot)];
        return !data.empty();
    }

    bool write(Slot slot, const std::string& data) override {
        if (next_failure == FailureMode::RefuseWrite) {
            next_failure = FailureMode::None;
            return false;
        }
        if (next_failure == FailureMode::PartialWrite) {
            next_failure = FailureMode::None;
            data_[index(slot)] = data.substr(0, data.size() / 2);
            return false;
        }
        data_[index(slot)] = data;
        return true;
    }

    bool erase(Slot slot) override {
        data_[index(slot)].clear();
        return true;
    }

    [[nodiscard]] const std::string& raw(Slot slot) const {
        return data_[index(slot)];
    }

    FailureMode next_failure = FailureMode::None;

private:
    static constexpr std::size_t index(Slot slot) noexcept {
        return slot == Slot::A ? 0 : 1;
    }

    std::array<std::string, 2> data_{};
};

struct LoadResult {
    bool valid = false;
    bool recovered = false;
    bool ambiguous = false;
    bool slot_a_present = false;
    bool slot_b_present = false;
    bool slot_a_valid = false;
    bool slot_b_valid = false;
    Slot slot = Slot::A;
    Configuration configuration;
    std::string error;
};

// Two-slot store. A commit always writes the inactive slot and verifies it by
// reading it back. An interrupted or corrupted write therefore cannot destroy
// the previously valid slot; recovery selects the highest valid version.
class DualSlotStore {
public:
    explicit DualSlotStore(NonVolatileStorage& storage) : storage_(storage) {}

    [[nodiscard]] LoadResult load() const {
        LoadResult result;
        Configuration a;
        Configuration b;
        std::string text_a;
        std::string text_b;
        result.slot_a_present = storage_.read(Slot::A, text_a);
        result.slot_b_present = storage_.read(Slot::B, text_b);
        std::string error_a;
        std::string error_b;
        result.slot_a_valid =
            result.slot_a_present && Configuration::parse_frame(text_a, a, error_a);
        result.slot_b_valid =
            result.slot_b_present && Configuration::parse_frame(text_b, b, error_b);

        const bool one_invalid_present =
            (result.slot_a_present && !result.slot_a_valid) ||
            (result.slot_b_present && !result.slot_b_valid);

        if (result.slot_a_valid && result.slot_b_valid) {
            if (a.version() == b.version()) {
                if (a.sha256() != b.sha256()) {
                    result.ambiguous = true;
                    result.recovered = true;
                    result.error = "equal versions with different digests";
                    return result;
                }
                result.valid = true;
                result.slot = Slot::A;
                result.configuration = a;
            } else if (a.version() > b.version()) {
                result.valid = true;
                result.slot = Slot::A;
                result.configuration = a;
            } else {
                result.valid = true;
                result.slot = Slot::B;
                result.configuration = b;
            }
            result.recovered = one_invalid_present;
            return result;
        }
        if (result.slot_a_valid || result.slot_b_valid) {
            result.valid = true;
            result.slot = result.slot_a_valid ? Slot::A : Slot::B;
            result.configuration = result.slot_a_valid ? a : b;
            result.recovered = one_invalid_present;
            return result;
        }
        result.recovered = one_invalid_present;
        result.error = result.slot_a_present || result.slot_b_present
                           ? "no valid configuration slot"
                           : "no configuration stored";
        return result;
    }

    struct CommitResult {
        bool success = false;
        Slot slot = Slot::A;
        std::string error;
    };

    CommitResult commit(const Configuration& configuration) {
        if (!configuration.validate().valid()) {
            return {false, Slot::A, "configuration is invalid"};
        }
        const LoadResult current = load();
        if (current.ambiguous) {
            return {false, Slot::A, "ambiguous stored configuration"};
        }
        const Slot target =
            (current.valid && current.slot == Slot::A) ? Slot::B : Slot::A;
        const std::string frame = configuration.frame();
        if (!storage_.write(target, frame)) {
            return {false, target, "non-volatile write failed"};
        }
        std::string readback;
        Configuration stored;
        std::string error;
        if (!storage_.read(target, readback) ||
            !Configuration::parse_frame(readback, stored, error)) {
            (void)storage_.erase(target);
            return {false, target, "read-back verification failed"};
        }
        if (stored.version() != configuration.version() ||
            stored.sha256() != configuration.sha256() ||
            !stored.same_values(configuration)) {
            (void)storage_.erase(target);
            return {false, target, "read-back does not match the image"};
        }
        active_slot_ = target;
        has_active_ = true;
        return {true, target, {}};
    }

    bool invalidate(Slot slot) {
        if (!storage_.erase(slot)) return false;
        if (has_active_ && active_slot_ == slot) {
            has_active_ = false;
        }
        return true;
    }

    [[nodiscard]] Slot active_slot() const noexcept {
        return has_active_ ? active_slot_ : Slot::A;
    }

private:
    NonVolatileStorage& storage_;
    Slot active_slot_ = Slot::A;
    bool has_active_ = false;
};

}  // namespace controlcore::config
