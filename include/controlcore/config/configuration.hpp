#pragma once

#include "controlcore/config/parameter.hpp"
#include "controlcore/crypto/sha256.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace controlcore::config {

using TimeNs = std::int64_t;

inline constexpr std::uint32_t kConfigurationSchema = 2;
inline constexpr const char* kConfigurationMagic = "CCCFG1";

struct ValidationIssue {
    ParameterId parameter = ParameterId::None;
    std::string message;
};

struct ValidationResult {
    std::vector<ValidationIssue> issues;

    [[nodiscard]] bool valid() const noexcept { return issues.empty(); }
    [[nodiscard]] std::size_t count() const noexcept { return issues.size(); }
};

// Immutable-by-contract parameter set. Every persisted implementation carries
// the full set; a partial set is rejected instead of merged with defaults.
class Configuration {
public:
    Configuration() = default;

    static Configuration defaults(std::uint64_t version, TimeNs created_ns) {
        Configuration configuration;
        for (const ParameterDescriptor& item : kParameters) {
            configuration.values_[index(item.id)] = item.default_value;
        }
        configuration.version_ = version;
        configuration.created_ns_ = created_ns;
        return configuration;
    }

    void set(ParameterId id, double value) noexcept {
        values_[index(id)] = value;
    }

    [[nodiscard]] double value(ParameterId id) const noexcept {
        return values_[index(id)];
    }

    [[nodiscard]] double value(std::string_view key) const noexcept {
        const ParameterId id = parameter_from_key(key);
        return id == ParameterId::None ? 0.0 : value(id);
    }

    [[nodiscard]] std::uint64_t version() const noexcept { return version_; }
    void set_version(std::uint64_t value) noexcept { version_ = value; }

    [[nodiscard]] TimeNs created_ns() const noexcept { return created_ns_; }
    void set_created_ns(TimeNs value) noexcept { created_ns_ = value; }

    [[nodiscard]] std::uint32_t schema_version() const noexcept { return schema_; }

    // Canonical payload. Field order is fixed by kParameters so equal values
    // always produce the same bytes and therefore the same SHA-256.
    [[nodiscard]] std::string payload() const {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << kConfigurationMagic << "\n";
        out << "schema=" << schema_ << "\n";
        out << "version=" << version_ << "\n";
        out << "created_ns=" << created_ns_ << "\n";
        out << std::setprecision(17);
        for (const ParameterDescriptor& item : kParameters) {
            out << item.key << '=' << value(item.id) << "\n";
        }
        return out.str();
    }

    [[nodiscard]] std::string sha256() const { return crypto::sha256_hex(payload()); }

    [[nodiscard]] std::string frame() const {
        return payload() + "sha256=" + sha256() + "\n";
    }

    static bool parse_frame(std::string_view frame, Configuration& output,
                            std::string& error) {
        if (frame.empty() || frame.back() != '\n') {
            error = "frame is not newline terminated";
            return false;
        }
        const std::string_view without_terminator =
            frame.substr(0, frame.size() - 1);
        const std::size_t last_newline = without_terminator.rfind('\n');
        if (last_newline == std::string_view::npos) {
            error = "invalid frame";
            return false;
        }
        const std::string_view payload = frame.substr(0, last_newline + 1);
        const std::string_view hash_line =
            without_terminator.substr(last_newline + 1);
        constexpr std::string_view prefix = "sha256=";
        if (hash_line.substr(0, prefix.size()) != prefix) {
            error = "missing sha256 line";
            return false;
        }
        const std::string expected = crypto::sha256_hex(std::string(payload));
        if (hash_line.substr(prefix.size()) != expected) {
            error = "sha256 mismatch";
            return false;
        }

        Configuration parsed;
        std::array<bool, kParameterCount> seen{};
        std::size_t line_start = 0;
        std::size_t line_number = 0;
        bool has_schema = false;
        bool has_version = false;
        bool has_created = false;
        while (line_start < payload.size()) {
            std::size_t line_end = payload.find('\n', line_start);
            if (line_end == std::string_view::npos) line_end = payload.size();
            const std::string_view line = payload.substr(line_start,
                                                         line_end - line_start);
            line_start = line_end + 1;
            ++line_number;
            if (line_number == 1) {
                if (line != kConfigurationMagic) {
                    error = "unsupported configuration magic";
                    return false;
                }
                continue;
            }
            const std::size_t equal = line.find('=');
            if (equal == std::string_view::npos || equal == 0) {
                error = "malformed configuration line";
                return false;
            }
            const std::string_view key = line.substr(0, equal);
            const std::string_view text = line.substr(equal + 1);
            if (key == "schema") {
                std::uint64_t value = 0;
                if (!parse_unsigned(text, value) ||
                    value != kConfigurationSchema) {
                    error = "unsupported configuration schema";
                    return false;
                }
                parsed.schema_ = static_cast<std::uint32_t>(value);
                has_schema = true;
            } else if (key == "version") {
                std::uint64_t value = 0;
                if (!parse_unsigned(text, value)) {
                    error = "invalid configuration version";
                    return false;
                }
                parsed.version_ = value;
                has_version = true;
            } else if (key == "created_ns") {
                std::int64_t value = 0;
                if (!parse_signed(text, value) || value < 0) {
                    error = "invalid configuration timestamp";
                    return false;
                }
                parsed.created_ns_ = value;
                has_created = true;
            } else {
                const ParameterId id = parameter_from_key(key);
                if (id == ParameterId::None) {
                    error = "unknown configuration parameter";
                    return false;
                }
                const std::size_t position = index(id);
                if (seen[position]) {
                    error = "duplicate configuration parameter";
                    return false;
                }
                double value = 0.0;
                if (!parse_double(text, value)) {
                    error = "invalid parameter value";
                    return false;
                }
                parsed.values_[position] = value;
                seen[position] = true;
            }
        }
        if (!has_schema || !has_version || !has_created) {
            error = "missing configuration metadata";
            return false;
        }
        for (bool present : seen) {
            if (!present) {
                error = "missing configuration parameter";
                return false;
            }
        }
        const ValidationResult validation = parsed.validate();
        if (!validation.valid()) {
            error = validation.issues.front().message;
            return false;
        }
        output = parsed;
        return true;
    }

    [[nodiscard]] ValidationResult validate() const {
        ValidationResult result;
        if (schema_ != kConfigurationSchema) {
            result.issues.push_back(
                {ParameterId::None, "unsupported configuration schema"});
        }
        if (version_ == 0) {
            result.issues.push_back(
                {ParameterId::None, "configuration version must be positive"});
        }
        if (created_ns_ < 0) {
            result.issues.push_back(
                {ParameterId::None, "configuration timestamp is invalid"});
        }
        for (const ParameterDescriptor& item : kParameters) {
            const double current = value(item.id);
            if (!std::isfinite(current)) {
                result.issues.push_back({item.id, "value is not finite"});
            } else if (current < item.minimum || current > item.maximum) {
                result.issues.push_back({item.id, "value is outside its range"});
            }
        }
        cross_check(result, ParameterId::OcPreventiveA, ParameterId::OcTimedA,
                    "preventive overcurrent must be below timed overcurrent");
        cross_check(result, ParameterId::OcTimedA,
                    ParameterId::OcInstantaneousA,
                    "timed overcurrent must be below instantaneous overcurrent");
        cross_check(result, ParameterId::UndervoltageV, ParameterId::OvervoltageV,
                    "undervoltage must be below overvoltage");
        cross_check(result, ParameterId::MotorWarningC, ParameterId::MotorStopC,
                    "motor warning must be below motor stop");
        cross_check(result, ParameterId::PowerWarningC, ParameterId::PowerStopC,
                    "power warning must be below power stop");
        const double family = value(ParameterId::FamilyMotor);
        const double variant = value(ParameterId::FamilyVariant);
        const double mode = value(ParameterId::FamilyMode);
        if (family != std::floor(family)) {
            result.issues.push_back(
                {ParameterId::FamilyMotor, "family code must be an integer"});
        }
        if (variant != std::floor(variant)) {
            result.issues.push_back(
                {ParameterId::FamilyVariant, "variant code must be an integer"});
        }
        if (mode != std::floor(mode)) {
            result.issues.push_back(
                {ParameterId::FamilyMode, "control mode code must be an integer"});
        }
        if (!(value(ParameterId::FamilyPositionMaxSpeed) > 0.0) ||
            !(value(ParameterId::FamilyPositionAccel) > 0.0)) {
            result.issues.push_back(
                {ParameterId::FamilyPositionMaxSpeed,
                 "position profile must be positive"});
        }
        if (!(value(ParameterId::FamilyCurrentKp) > 0.0) ||
            !(value(ParameterId::FamilyCurrentKi) > 0.0)) {
            result.issues.push_back(
                {ParameterId::FamilyCurrentKp, "current loop gains must be positive"});
        }
        if (!(value(ParameterId::FamilyVfNominalHz) > 0.0)) {
            result.issues.push_back(
                {ParameterId::FamilyVfNominalHz,
                 "nominal V/f frequency must be positive"});
        }
        if (value(ParameterId::FamilySrmTurnOnDeg) ==
            value(ParameterId::FamilySrmTurnOffDeg)) {
            result.issues.push_back(
                {ParameterId::FamilySrmTurnOffDeg,
                 "SRM turn-on and turn-off must differ"});
        }
        return result;
    }

    [[nodiscard]] bool same_values(const Configuration& other) const noexcept {
        if (schema_ != other.schema_) return false;
        for (std::size_t i = 0; i < values_.size(); ++i) {
            if (values_[i] != other.values_[i]) return false;
        }
        return true;
    }

private:
    static constexpr std::size_t index(ParameterId id) noexcept {
        return static_cast<std::size_t>(id) - 1;
    }

    static bool parse_double(std::string_view text, double& value) {
        std::istringstream input{std::string(text)};
        input.imbue(std::locale::classic());
        double parsed = 0.0;
        input >> parsed;
        if (input.fail() || !input.eof() || !std::isfinite(parsed)) {
            return false;
        }
        value = parsed;
        return true;
    }

    static bool parse_unsigned(std::string_view text, std::uint64_t& value) {
        if (text.empty()) return false;
        const auto result = std::from_chars(text.data(),
                                            text.data() + text.size(), value);
        return result.ec == std::errc{} &&
               result.ptr == text.data() + text.size();
    }

    static bool parse_signed(std::string_view text, std::int64_t& value) {
        if (text.empty()) return false;
        const auto result = std::from_chars(text.data(),
                                            text.data() + text.size(), value);
        return result.ec == std::errc{} &&
               result.ptr == text.data() + text.size();
    }

    void cross_check(ValidationResult& result, ParameterId lower,
                     ParameterId upper, const char* message) const {
        if (!(value(lower) < value(upper))) {
            result.issues.push_back({upper, message});
        }
    }

    std::uint32_t schema_ = kConfigurationSchema;
    std::uint64_t version_ = 0;
    TimeNs created_ns_ = 0;
    std::array<double, kParameterCount> values_{};
};

}  // namespace controlcore::config
