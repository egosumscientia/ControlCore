#pragma once

#include "controlcore/sim/physical_model.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

namespace controlcore::power {

enum class PortKind { State, Input, Output };

[[nodiscard]] inline std::size_t find_port(const sim::ModelSchema& schema,
                                           PortKind kind,
                                           std::string_view name) {
    const std::vector<sim::Quantity>* ports = nullptr;
    const char* label = "";
    switch (kind) {
        case PortKind::State:
            ports = &schema.states;
            label = "state";
            break;
        case PortKind::Input:
            ports = &schema.inputs;
            label = "input";
            break;
        case PortKind::Output:
            ports = &schema.outputs;
            label = "output";
            break;
    }
    for (std::size_t i = 0; i < ports->size(); ++i) {
        if ((*ports)[i].name == name) return i;
    }
    throw std::invalid_argument("model '" + schema.name + "' has no " + label +
                                " named '" + std::string(name) + "'");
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

}  // namespace controlcore::power
