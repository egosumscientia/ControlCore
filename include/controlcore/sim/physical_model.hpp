#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace controlcore::sim {

// SI units are mandatory in the schema. Models may have any number of states,
// inputs and outputs; the engine never assumes a particular motor topology.
struct Quantity {
    std::string name;
    std::string unit;
};

struct ModelSchema {
    std::string name;
    std::vector<Quantity> states;
    std::vector<Quantity> inputs;
    std::vector<Quantity> outputs;
};

using State = std::vector<double>;
using Inputs = std::vector<double>;
using Outputs = std::vector<double>;

// Contract for electrical, electromagnetic, mechanical, thermal or coupled
// models. Implementations must be deterministic for identical inputs.
class PhysicalModel {
public:
    virtual ~PhysicalModel() = default;

    [[nodiscard]] virtual ModelSchema schema() const = 0;

    // Fills the state with the model's initial condition and the inputs with
    // their initial values. The engine pre-sizes both vectors from schema().
    virtual void initialize(State& state, Inputs& inputs) const = 0;

    // Computes dx/dt at time_s. derivative must be pre-sized by the engine.
    virtual void derivative(double time_s, const State& state,
                            const Inputs& inputs, State& derivative) const = 0;

    // Computes algebraic outputs from state and inputs. outputs is pre-sized.
    virtual void outputs(double time_s, const State& state, const Inputs& inputs,
                         Outputs& outputs) const = 0;
};

}  // namespace controlcore::sim
