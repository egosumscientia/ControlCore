#pragma once

#include <string>

namespace controlcore::motors {

// Every parameter set declares its provenance. Reference-virtual values are
// reproducible test inputs, never manufacturer or validated industrial data.
enum class ParameterSource {
    ReferenceVirtual,
    Manufacturer,
    Experimental
};

struct ParameterMetadata {
    ParameterSource source = ParameterSource::ReferenceVirtual;
    std::string reference;
    std::string limitations;
};

[[nodiscard]] inline const char* to_string(ParameterSource source) noexcept {
    switch (source) {
        case ParameterSource::ReferenceVirtual: return "reference-virtual";
        case ParameterSource::Manufacturer: return "manufacturer";
        case ParameterSource::Experimental: return "experimental";
    }
    return "unknown";
}

}  // namespace controlcore::motors
