#pragma once

#include "profinet.hpp"

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace controlcore::communication {

// GSDML configuration subset: device identity, station name, cyclic IO
// lengths and send clock. It is deliberately limited to the fields the
// virtual controller consumes; it does not validate the GSDML schema, module
// catalog or conformance classes. Those remain tool/vendor work.
struct GsdmlDeviceDescription {
    std::string station_name;
    std::uint16_t vendor_id = 0;
    std::uint16_t device_id = 0;
    std::size_t input_size = 0;
    std::size_t output_size = 0;
    std::int64_t send_clock_ns = 1'000'000;
    std::uint16_t reduction_ratio = 1;

    [[nodiscard]] std::int64_t cycle_ns() const noexcept {
        return send_clock_ns * static_cast<std::int64_t>(reduction_ratio);
    }

    void validate() const {
        if (station_name.empty() || station_name.size() > 240) {
            throw std::invalid_argument("GSDML station name is invalid");
        }
        if (vendor_id == 0 || device_id == 0) {
            throw std::invalid_argument("GSDML identity is missing");
        }
        if (input_size == 0 || output_size == 0 || input_size > 1440 ||
            output_size > 1440) {
            throw std::invalid_argument("GSDML IO length is invalid");
        }
        if (send_clock_ns <= 0 || reduction_ratio == 0) {
            throw std::invalid_argument("GSDML send clock is invalid");
        }
    }

    [[nodiscard]] ProfinetDeviceConfig device_config(
        std::uint16_t frame_id = kProfinetRtFrameIdBase) const {
        validate();
        ProfinetDeviceConfig config;
        config.frame_id = frame_id;
        config.input_size = input_size;
        config.output_size = output_size;
        config.watchdog_ns = 3 * cycle_ns();
        config.safe_output.assign(output_size, 0);
        config.station_name = station_name;
        return config;
    }

    [[nodiscard]] ProfinetControllerConfig controller_config(
        std::uint16_t frame_id = kProfinetRtFrameIdBase) const {
        validate();
        ProfinetControllerConfig config;
        config.frame_id = frame_id;
        config.input_size = input_size;
        config.output_size = output_size;
        config.watchdog_ns = 3 * cycle_ns();
        return config;
    }
};

namespace detail {

[[nodiscard]] inline std::string trim(std::string value) {
    const auto not_space = [](unsigned char c) {
        return std::isspace(c) == 0;
    };
    while (!value.empty() && !not_space(value.front())) value.erase(
        value.begin());
    while (!value.empty() && !not_space(value.back())) value.pop_back();
    return value;
}

[[nodiscard]] inline std::string attribute(const std::string& xml,
                                           const std::string& name) {
    std::size_t position = 0;
    while ((position = xml.find(name, position)) != std::string::npos) {
        const bool boundary_left =
            position == 0 ||
            !(std::isalnum(static_cast<unsigned char>(xml[position - 1])) ||
              xml[position - 1] == '_');
        std::size_t cursor = position + name.size();
        while (cursor < xml.size() &&
               std::isspace(static_cast<unsigned char>(xml[cursor]))) {
            ++cursor;
        }
        if (!boundary_left || cursor >= xml.size() || xml[cursor] != '=') {
            position += name.size();
            continue;
        }
        ++cursor;
        while (cursor < xml.size() &&
               std::isspace(static_cast<unsigned char>(xml[cursor]))) {
            ++cursor;
        }
        if (cursor >= xml.size() ||
            (xml[cursor] != '"' && xml[cursor] != '\'')) {
            position += name.size();
            continue;
        }
        const char quote = xml[cursor++];
        const std::size_t end = xml.find(quote, cursor);
        if (end == std::string::npos) return {};
        return xml.substr(cursor, end - cursor);
    }
    return {};
}

[[nodiscard]] inline std::uint16_t parse_u16(const std::string& text,
                                             const char* what) {
    if (text.empty()) {
        throw std::invalid_argument(std::string("missing GSDML ") + what);
    }
    char* end = nullptr;
    const unsigned long long value = std::strtoull(text.c_str(), &end, 0);
    if (end == nullptr || *end != '\0' || value > 0xFFFF) {
        throw std::invalid_argument(std::string("invalid GSDML ") + what);
    }
    return static_cast<std::uint16_t>(value);
}

[[nodiscard]] inline std::size_t count_attribute(
    const std::string& xml, const std::string& name) {
    std::size_t total = 0;
    std::size_t position = 0;
    while ((position = xml.find(name, position)) != std::string::npos) {
        const std::string value = attribute(xml.substr(position), name);
        if (!value.empty()) {
            total += static_cast<std::size_t>(parse_u16(value, name.c_str()));
        }
        position += name.size();
    }
    return total;
}

}  // namespace detail

[[nodiscard]] inline GsdmlDeviceDescription parse_gsdml(
    const std::string& xml) {
    GsdmlDeviceDescription description;
    description.vendor_id = detail::parse_u16(
        detail::attribute(xml, "VendorID"), "VendorID");
    description.device_id = detail::parse_u16(
        detail::attribute(xml, "DeviceID"), "DeviceID");

    const std::size_t name_open = xml.find("<Name>");
    if (name_open == std::string::npos) {
        throw std::invalid_argument("GSDML lacks a device Name element");
    }
    const std::size_t name_start = name_open + 6;
    const std::size_t name_close = xml.find("</Name>", name_start);
    if (name_close == std::string::npos) {
        throw std::invalid_argument("GSDML Name element is not closed");
    }
    description.station_name = detail::trim(
        xml.substr(name_start, name_close - name_start));

    description.input_size = detail::count_attribute(xml, "InputLength");
    description.output_size = detail::count_attribute(xml, "OutputLength");
    if (description.input_size == 0 || description.output_size == 0) {
        throw std::invalid_argument("GSDML declares no cyclic IO");
    }

    // GSDML SendClock is expressed in 31.25 us units.
    const std::string send_clock = detail::attribute(xml, "SendClock");
    if (send_clock.empty()) {
        throw std::invalid_argument("missing GSDML SendClock");
    }
    const std::uint16_t send_clock_units =
        detail::parse_u16(send_clock, "SendClock");
    description.send_clock_ns =
        static_cast<std::int64_t>(send_clock_units) * 31'250;
    const std::string reduction = detail::attribute(xml, "ReductionRatio");
    description.reduction_ratio =
        reduction.empty() ? 1 : detail::parse_u16(reduction, "ReductionRatio");
    description.validate();
    return description;
}

}  // namespace controlcore::communication
