#pragma once

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace controlcore::peripherals {

// Minimal register contract shared by virtual peripherals and bus-attached
// register devices. Addresses are register indices, not byte offsets.
struct RegisterSpec {
    std::uint32_t reset_value = 0;
    std::uint32_t writable_mask = 0xFFFFFFFFu;
    bool readable = true;
    bool read_clear = false;
    bool write_one_clear = false;
};

class RegisterBank {
public:
    enum Error : std::uint32_t {
        kUnmapped = 1u << 0,
        kReadProtected = 1u << 1,
        kWriteProtected = 1u << 2,
        kMaskedWrite = 1u << 3
    };

    explicit RegisterBank(std::vector<RegisterSpec> specs)
        : specs_(std::move(specs)),
          values_(specs_.size(), 0) {
        reset();
    }

    [[nodiscard]] std::size_t size() const noexcept { return specs_.size(); }

    void reset() {
        for (std::size_t i = 0; i < specs_.size(); ++i) {
            values_[i] = specs_[i].reset_value;
        }
        errors_ = 0;
    }

    [[nodiscard]] std::uint32_t read(std::uint32_t index) {
        if (index >= specs_.size()) {
            errors_ |= kUnmapped;
            return 0;
        }
        if (!specs_[index].readable) {
            errors_ |= kReadProtected;
            return 0;
        }
        const std::uint32_t value = values_[index];
        if (specs_[index].read_clear) values_[index] = 0;
        return value;
    }

    void write(std::uint32_t index, std::uint32_t value) {
        if (index >= specs_.size()) {
            errors_ |= kUnmapped;
            return;
        }
        const RegisterSpec& spec = specs_[index];
        if (spec.writable_mask == 0) {
            errors_ |= kWriteProtected;
            return;
        }
        if ((value & ~spec.writable_mask) != 0) {
            errors_ |= kMaskedWrite;
        }
        if (spec.write_one_clear) {
            values_[index] &= ~(value & spec.writable_mask);
        } else {
            values_[index] =
                (values_[index] & ~spec.writable_mask) |
                (value & spec.writable_mask);
        }
    }

    [[nodiscard]] std::uint32_t value(std::uint32_t index) const noexcept {
        return index < values_.size() ? values_[index] : 0;
    }

    void set_value(std::uint32_t index, std::uint32_t value) noexcept {
        if (index < values_.size()) values_[index] = value;
    }

    [[nodiscard]] std::uint32_t error_status() const noexcept {
        return errors_;
    }

    void clear_errors() noexcept { errors_ = 0; }

private:
    std::vector<RegisterSpec> specs_;
    std::vector<std::uint32_t> values_;
    std::uint32_t errors_ = 0;
};

}  // namespace controlcore::peripherals
