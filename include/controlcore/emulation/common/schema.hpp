#pragma once

#include "controlcore/sim/physical_model.hpp"

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>

namespace controlcore::emulation {

enum class PortKind { State, Input, Output };

[[nodiscard]] inline const std::vector<sim::Quantity>* ports_of(
    const sim::ModelSchema& schema, PortKind kind) {
    switch (kind) {
        case PortKind::State: return &schema.states;
        case PortKind::Input: return &schema.inputs;
        case PortKind::Output: return &schema.outputs;
    }
    return &schema.states;
}

[[nodiscard]] inline std::size_t find_port(const sim::ModelSchema& schema,
                                           PortKind kind,
                                           std::string_view name) {
    const auto* ports = ports_of(schema, kind);
    for (std::size_t i = 0; i < ports->size(); ++i) {
        if ((*ports)[i].name == name) return i;
    }
    throw std::invalid_argument("model '" + schema.name +
                                "' has no port named '" + std::string(name) +
                                "'");
}

[[nodiscard]] inline std::size_t find_input(const sim::ModelSchema& schema,
                                            std::string_view name) {
    return find_port(schema, PortKind::Input, name);
}

[[nodiscard]] inline std::size_t find_output(const sim::ModelSchema& schema,
                                             std::string_view name) {
    return find_port(schema, PortKind::Output, name);
}

[[nodiscard]] inline std::size_t find_state(const sim::ModelSchema& schema,
                                            std::string_view name) {
    return find_port(schema, PortKind::State, name);
}

[[nodiscard]] inline std::size_t find_first_named(
    const sim::ModelSchema& schema, PortKind kind,
    std::initializer_list<std::string_view> names) {
    const auto* ports = ports_of(schema, kind);
    for (std::string_view name : names) {
        for (std::size_t i = 0; i < ports->size(); ++i) {
            if ((*ports)[i].name == name) return i;
        }
    }
    return static_cast<std::size_t>(-1);
}

[[nodiscard]] inline std::size_t find_first_unit(const sim::ModelSchema& schema,
                                                 PortKind kind,
                                                 std::string_view unit) {
    const auto* ports = ports_of(schema, kind);
    for (std::size_t i = 0; i < ports->size(); ++i) {
        if ((*ports)[i].unit == unit) return i;
    }
    return static_cast<std::size_t>(-1);
}

[[nodiscard]] inline std::size_t find_input_named_or_unit(
    const sim::ModelSchema& schema,
    std::initializer_list<std::string_view> names, std::string_view unit) {
    const std::size_t named =
        find_first_named(schema, PortKind::Input, names);
    if (named != static_cast<std::size_t>(-1)) return named;
    const std::size_t by_unit =
        find_first_unit(schema, PortKind::Input, unit);
    if (by_unit == static_cast<std::size_t>(-1)) {
        throw std::invalid_argument("no input matching the required unit");
    }
    return by_unit;
}

[[nodiscard]] inline std::size_t find_output_named_or_unit(
    const sim::ModelSchema& schema,
    std::initializer_list<std::string_view> names, std::string_view unit) {
    const std::size_t named =
        find_first_named(schema, PortKind::Output, names);
    if (named != static_cast<std::size_t>(-1)) return named;
    const std::size_t by_unit =
        find_first_unit(schema, PortKind::Output, unit);
    if (by_unit == static_cast<std::size_t>(-1)) {
        throw std::invalid_argument("no output matching the required unit");
    }
    return by_unit;
}

}  // namespace controlcore::emulation
