// CC-IVV-21 — Probe over the productive ControlCore implementation.
//
// This program compiles the original headers and calls the original model,
// control and power classes. It only reads their outputs; it does not modify
// or reimplement their behaviour. Parameter values are supplied by the
// harness so the external comparator can use exactly the same conditions.
#include "controlcore/control/controller.hpp"
#include "controlcore/control/current_loop.hpp"
#include "controlcore/control/modulation.hpp"
#include "controlcore/control/observers.hpp"
#include "controlcore/motion/pi.hpp"
#include "controlcore/motors/bldc/bldc_motor.hpp"
#include "controlcore/motors/dc/dc_motor.hpp"
#include "controlcore/motors/induction/induction_motor.hpp"
#include "controlcore/motors/pmsm/pmsm_motor.hpp"
#include "controlcore/motors/srm/flux_map.hpp"
#include "controlcore/motors/srm/srm_motor.hpp"
#include "controlcore/motors/stepper/stepper_motor.hpp"
#include "controlcore/motors/synchronous/synchronous_motor.hpp"
#include "controlcore/power/converters/dc_dc.hpp"
#include "controlcore/power/inverters/inverter.hpp"
#include "controlcore/power/rectifiers/rectifier.hpp"
#include "controlcore/sim/rk4.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using controlcore::sim::Inputs;
using controlcore::sim::Outputs;
using controlcore::sim::PhysicalModel;
using controlcore::sim::State;

struct Args {
    std::map<std::string, std::string> kv;
    std::map<std::string, std::vector<double>> arrays;

    explicit Args(int argc, char** argv) {
        for (int i = 2; i < argc; ++i) {
            const std::string item = argv[i];
            const auto eq = item.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = item.substr(0, eq);
            const std::string value = item.substr(eq + 1);
            kv[key] = value;
            std::vector<double> values;
            if (!value.empty()) {
                std::stringstream stream(value);
                std::string token;
                bool numeric = true;
                while (std::getline(stream, token, ',')) {
                    char* end = nullptr;
                    const double parsed = std::strtod(token.c_str(), &end);
                    if (end == token.c_str() || *end != '\0') {
                        numeric = false;
                        break;
                    }
                    values.push_back(parsed);
                }
                if (numeric) arrays[key] = values;
            }
        }
    }

    bool has(const std::string& key) const { return kv.count(key) > 0; }

    double number(const std::string& key, double fallback = 0.0) const {
        const auto it = kv.find(key);
        if (it == kv.end() || it->second.empty()) return fallback;
        return std::strtod(it->second.c_str(), nullptr);
    }

    int integer(const std::string& key, int fallback = 0) const {
        return static_cast<int>(std::lround(number(key, fallback)));
    }

    std::string text(const std::string& key, const std::string& fallback = "") const {
        const auto it = kv.find(key);
        return it == kv.end() ? fallback : it->second;
    }

    std::vector<double> array(const std::string& key) const {
        const auto it = arrays.find(key);
        return it == arrays.end() ? std::vector<double>{} : it->second;
    }
};

controlcore::motors::ThermalParameters isothermal(std::size_t nodes) {
    controlcore::motors::ThermalParameters thermal;
    thermal.capacity.assign(nodes, 1.0e12);
    thermal.initial_temperature.assign(nodes, 293.15);
    thermal.ambient_temperature = 293.15;
    thermal.ambient_conductance.assign(nodes, 0.0);
    thermal.conductance.assign(nodes, std::vector<double>(nodes, 0.0));
    return thermal;
}

controlcore::motors::MechanicalParameters mechanical(double inertia) {
    controlcore::motors::MechanicalParameters value;
    value.rotor_inertia = inertia;
    return value;
}

std::string json_array(const std::vector<double>& values) {
    std::string out = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out += ",";
        char buffer[64];
        std::snprintf(buffer, sizeof(buffer), "%.17g", values[i]);
        out += buffer;
    }
    return out + "]";
}

std::string json_row(const std::vector<double>& values) {
    return json_array(values);
}

void emit_sim(const std::vector<double>& times,
              const std::vector<std::vector<double>>& states,
              const std::vector<std::vector<double>>& outputs,
              const std::vector<std::string>& output_names) {
    std::printf("{\"t\":%s,\"x\":[", json_array(times).c_str());
    for (std::size_t i = 0; i < states.size(); ++i) {
        if (i) std::printf(",");
        std::printf("%s", json_row(states[i]).c_str());
    }
    std::printf("],\"y\":[");
    for (std::size_t i = 0; i < outputs.size(); ++i) {
        if (i) std::printf(",");
        std::printf("%s", json_row(outputs[i]).c_str());
    }
    std::printf("],\"y_names\":[");
    for (std::size_t i = 0; i < output_names.size(); ++i) {
        if (i) std::printf(",");
        std::printf("\"%s\"", output_names[i].c_str());
    }
    std::printf("]}\n");
}

std::unique_ptr<PhysicalModel> build_model(const Args& args) {
    using namespace controlcore::motors;
    const std::string model = args.text("model");
    if (model == "pmsm") {
        PmsmParameters p;
        p.variant = args.text("variant", "spm") == "ipm" ? PmsmVariant::Interior
                                                         : PmsmVariant::SurfaceMounted;
        p.stator_resistance = args.number("rs");
        p.d_inductance = args.number("ld");
        p.q_inductance = args.number("lq", args.number("ld"));
        p.permanent_magnet_flux = args.number("psi");
        p.pole_pairs = args.integer("pp", 1);
        p.mechanical = mechanical(args.number("j", 1.0e-3));
        p.thermal = isothermal(3);
        return std::make_unique<PmsmMotorModel>(p);
    }
    if (model == "dc") {
        DcMotorParameters p;
        const std::string variant = args.text("variant", "pmdc");
        p.variant = variant == "separately_excited" ? DcVariant::SeparatelyExcited
                    : variant == "shunt"             ? DcVariant::Shunt
                    : variant == "series"            ? DcVariant::Series
                                                     : DcVariant::PermanentMagnet;
        p.armature_resistance = args.number("ra");
        p.armature_inductance = args.number("la");
        p.field_resistance = args.number("rf", 1.0);
        p.field_inductance = args.number("lf", 1.0);
        p.series_resistance = args.number("rse", 0.0);
        p.series_inductance = args.number("lse", 0.1);
        p.back_emf_constant = args.number("ke");
        p.torque_constant = args.number("kt");
        p.flux_reference_current = args.number("flux_ref", 1.0);
        p.flux_saturation_current = args.number("flux_sat", 100.0);
        p.mechanical = mechanical(args.number("j", 1.0e-3));
        p.thermal = isothermal(2);
        return std::make_unique<DcMotorModel>(p);
    }
    if (model == "bldc") {
        BldcParameters p;
        p.phase_resistance = args.number("r");
        p.phase_inductance = args.number("l");
        p.mutual_inductance = args.number("m", 0.0);
        p.back_emf_constant = args.number("ke");
        p.torque_constant = args.number("kt");
        p.pole_pairs = args.integer("pp", 1);
        p.mechanical = mechanical(args.number("j", 1.0e-3));
        p.thermal = isothermal(2);
        return std::make_unique<BldcMotorModel>(p);
    }
    if (model == "induction") {
        InductionParameters p;
        p.rotor = args.text("variant", "squirrel_cage") == "wound_rotor"
                      ? InductionRotor::WoundRotor
                      : InductionRotor::SquirrelCage;
        p.stator_resistance = args.number("rs");
        p.rotor_resistance = args.number("rr");
        p.stator_inductance = args.number("ls");
        p.rotor_inductance = args.number("lr");
        p.magnetizing_inductance = args.number("lm");
        p.pole_pairs = args.integer("pp", 1);
        p.mechanical = mechanical(args.number("j", 1.0e-3));
        p.thermal = isothermal(3);
        return std::make_unique<InductionMotorModel>(p);
    }
    if (model == "synchronous") {
        SynchronousParameters p;
        p.stator_resistance = args.number("rs");
        p.d_inductance = args.number("ld");
        p.q_inductance = args.number("lq");
        p.field_inductance = args.number("lf");
        p.magnetizing_inductance = args.number("lm");
        p.field_resistance = args.number("rf");
        p.pole_pairs = args.integer("pp", 1);
        p.mechanical = mechanical(args.number("j", 1.0e-3));
        p.thermal = isothermal(3);
        return std::make_unique<SynchronousMotorModel>(p);
    }
    if (model == "stepper") {
        StepperParameters p;
        const std::string variant = args.text("variant", "hybrid");
        p.variant = variant == "permanent_magnet" ? StepperVariant::PermanentMagnet
                    : variant == "variable_reluctance"
                        ? StepperVariant::VariableReluctance
                        : StepperVariant::Hybrid;
        p.phase_count = args.integer("phases", 2);
        p.rotor_teeth = args.integer("teeth", 50);
        p.phase_resistance = args.number("r");
        p.inductance_base = args.number("l0");
        p.inductance_amplitude = args.number("dl", 0.0);
        p.magnet_flux = args.number("magnet", 0.0);
        p.detent_torque = args.number("detent", 0.0);
        p.mechanical = mechanical(args.number("j", 1.0e-5));
        p.thermal = isothermal(2);
        return std::make_unique<StepperMotorModel>(p);
    }
    if (model == "dcdc") {
        controlcore::power::DcDcParameters p;
        const std::string topology = args.text("topology", "buck");
        p.topology = topology == "boost" ? controlcore::power::DcDcTopology::Boost
                     : topology == "buckboost" ? controlcore::power::DcDcTopology::BuckBoost
                                               : controlcore::power::DcDcTopology::Buck;
        p.mode = controlcore::power::DcDcMode::Averaged;
        p.inductance = args.number("l");
        p.inductor_resistance = args.number("rl", 0.0);
        p.switch_device = controlcore::power::reference_ideal_switch();
        p.freewheel_device = controlcore::power::reference_ideal_switch();
        return std::make_unique<controlcore::power::DcDcConverterModel>(p);
    }
    if (model == "srm") {
        SrmParameters p;
        p.phase_count = args.integer("phases", 3);
        p.rotor_teeth = args.integer("teeth", 6);
        p.phase_resistance = args.number("r");
        p.flux_map = std::make_shared<AnalyticSrmFluxMap>(
            args.number("lmin"), args.number("lmax"), args.number("isat"),
            p.rotor_teeth);
        p.mechanical = mechanical(args.number("j", 1.0e-4));
        p.thermal = isothermal(2);
        return std::make_unique<SrmMotorModel>(p);
    }
    std::fprintf(stderr, "unknown model %s\n", model.c_str());
    std::exit(2);
}

void run_sim(const Args& args) {
    auto model = build_model(args);
    const auto schema = model->schema();
    State state;
    Inputs inputs;
    model->initialize(state, inputs);
    const auto x0 = args.array("x0");
    const auto u = args.array("u");
    std::vector<std::vector<double>> schedules(inputs.size());
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        schedules[i] = args.array("usched" + std::to_string(i));
    }
    const auto schedule = schedules.empty() ? std::vector<double>{} : schedules[0];
    for (std::size_t i = 0; i < x0.size() && i < state.size(); ++i) state[i] = x0[i];
    for (std::size_t i = 0; i < u.size() && i < inputs.size(); ++i) inputs[i] = u[i];

    const int steps = std::max(1, args.integer("steps", 100));
    const double h = args.number("h", 1.0e-4);
    const int stride = std::max(1, args.integer("stride", 1));
    std::vector<std::string> names;
    for (const auto& q : schema.outputs) names.push_back(q.name);

    controlcore::sim::Rk4Integrator rk4;
    State next(state.size());
    Outputs outputs;
    std::vector<double> times;
    std::vector<std::vector<double>> states;
    std::vector<std::vector<double>> values;
    for (int k = 0; k <= steps; ++k) {
        if (k % stride == 0) {
            model->outputs(k * h, state, inputs, outputs);
            times.push_back(k * h);
            states.push_back(state);
            values.push_back(outputs);
        }
        if (k == steps) break;
        {
            const double t = k * h;
            for (std::size_t j = 0; j < schedules.size(); ++j) {
                const auto& sched = schedules[j];
                if (sched.empty()) continue;
                double value = sched.size() >= 2 ? sched[1] : 0.0;
                for (std::size_t i = 0; i + 1 < sched.size(); i += 2) {
                    if (t >= sched[i]) value = sched[i + 1];
                }
                inputs[j] = value;
            }
        }
        rk4.step(*model, k * h, h, state, inputs, next);
        state = next;
    }
    emit_sim(times, states, values, names);
}

void run_fluxmap(const Args& args) {
    const int teeth = args.integer("teeth", 6);
    controlcore::motors::AnalyticSrmFluxMap map(
        args.number("lmin"), args.number("lmax"), args.number("isat"), teeth);
    const auto currents = args.array("current");
    const auto angles = args.array("theta");
    std::printf("{\"rows\":[");
    bool first = true;
    for (double current : currents) {
        for (double theta : angles) {
            if (!first) std::printf(",");
            first = false;
            std::printf("{\"i\":%.17g,\"theta\":%.17g,\"flux\":%.17g,"
                        "\"coenergy\":%.17g,\"torque\":%.17g}",
                        current, theta, map.flux(current, theta),
                        map.coenergy(current, theta), map.torque(current, theta));
        }
    }
    std::printf("]}\n");
}

void run_ac(const Args& args) {
    auto model = build_model(args);
    const std::string kind = args.text("model");
    State state;
    Inputs inputs;
    model->initialize(state, inputs);
    const auto x0 = args.array("x0");
    for (std::size_t i = 0; i < x0.size() && i < state.size(); ++i) state[i] = x0[i];
    const double h = args.number("h", 1.0e-4);
    const int steps = std::max(1, args.integer("steps", 2000));
    const int stride = std::max(1, args.integer("stride", 200));
    const double vd = args.number("vd", 0.0);
    const double vq = args.number("vq", 0.0);
    const double vpk = args.number("vpk", 10.0);
    const double freq = args.number("freq", 300.0);
    const double load = args.number("load", 0.0);
    const double vfield = args.number("vfield", 0.0);
    controlcore::sim::Rk4Integrator rk4;
    State next(state.size());
    Outputs outputs;
    std::vector<double> times;
    std::vector<std::vector<double>> states, values;
    std::vector<std::string> names;
    for (const auto& q : model->schema().outputs) names.push_back(q.name);
    for (int k = 0; k <= steps; ++k) {
        const double t = k * h;
        if (kind == "pmsm") {
            const double theta_e = args.number("pp", 1) * state[3];
            double a = 0.0, b = 0.0, c = 0.0;
            controlcore::motors::dq_to_abc(vd, vq, theta_e, a, b, c);
            inputs[0] = a; inputs[1] = b; inputs[2] = c; inputs[3] = load;
        } else if (kind == "induction") {
            const double base = freq * t;
            inputs[0] = vpk * std::cos(base);
            inputs[1] = vpk * std::cos(base - 2.0 * M_PI / 3.0);
            inputs[2] = vpk * std::cos(base + 2.0 * M_PI / 3.0);
            inputs[3] = 0.0; inputs[4] = 0.0; inputs[5] = freq; inputs[6] = load;
        } else if (kind == "synchronous") {
            const double base = freq * t;
            inputs[0] = vpk * std::cos(base);
            inputs[1] = vpk * std::cos(base - 2.0 * M_PI / 3.0);
            inputs[2] = vpk * std::cos(base + 2.0 * M_PI / 3.0);
            inputs[3] = vfield; inputs[4] = freq; inputs[5] = load;
        }
        if (k % stride == 0) {
            model->outputs(t, state, inputs, outputs);
            times.push_back(t);
            states.push_back(state);
            values.push_back(outputs);
        }
        if (k == steps) break;
        rk4.step(*model, t, h, state, inputs, next);
        state = next;
    }
    emit_sim(times, states, values, names);
}

void run_transforms(const Args& args) {
    using controlcore::motors::abc_to_dq;
    using controlcore::motors::dq_to_abc;
    const auto phases = args.array("abc");
    const auto angles = args.array("theta");
    std::printf("{\"rows\":[");
    bool first = true;
    for (double theta : angles) {
        const auto dq = abc_to_dq(phases.at(0), phases.at(1), phases.at(2), theta);
        double a = 0.0, b = 0.0, c = 0.0;
        dq_to_abc(dq.d, dq.q, theta, a, b, c);
        if (!first) std::printf(",");
        first = false;
        std::printf("{\"theta\":%.17g,\"d\":%.17g,\"q\":%.17g,\"a\":%.17g,\"b\":%.17g,\"c\":%.17g}",
                    theta, dq.d, dq.q, a, b, c);
    }
    std::printf("]}\n");
}

void run_modulation(const Args& args) {
    const auto angles = args.array("theta");
    const double m = args.number("m", 1.0);
    std::printf("{\"spwm\":[");
    bool first = true;
    for (double theta : angles) {
        const auto duty = controlcore::control::sine_phase_duties(theta, m);
        if (!first) std::printf(",");
        first = false;
        std::printf("[%.17g,%.17g,%.17g]", duty[0], duty[1], duty[2]);
    }
    std::printf("],\"sixstep\":[");
    first = true;
    for (double theta : angles) {
        const auto duty = controlcore::control::six_step_duties(theta, m);
        if (!first) std::printf(",");
        first = false;
        std::printf("[%.17g,%.17g,%.17g]", duty[0], duty[1], duty[2]);
    }
    std::printf("],\"svm\":[");
    const auto alpha = args.array("alpha");
    const auto beta = args.array("beta");
    const double bus = args.number("bus", 24.0);
    first = true;
    for (std::size_t i = 0; i < alpha.size() && i < beta.size(); ++i) {
        const auto r = controlcore::control::voltage_to_svm(alpha[i], beta[i], bus);
        if (!first) std::printf(",");
        first = false;
        std::printf("{\"m\":%.17g,\"angle\":%.17g,\"limited\":%s,\"valid\":%s}",
                    r.modulation_index, r.angle_rad,
                    r.limited ? "true" : "false", r.valid ? "true" : "false");
    }
    std::printf("]}\n");
}

void run_waveform(const Args& args) {
    const auto angles = args.array("theta");
    std::printf("{\"rows\":[");
    bool first = true;
    for (double theta : angles) {
        double a = 0.0, b = 0.0, c = 0.0;
        controlcore::motors::bldc_waveforms(theta, a, b, c);
        if (!first) std::printf(",");
        first = false;
        std::printf("{\"theta\":%.17g,\"single\":%.17g,\"a\":%.17g,\"b\":%.17g,\"c\":%.17g}",
                    theta, controlcore::motors::trapezoid_wave(theta), a, b, c);
    }
    std::printf("]}\n");
}

void run_pi(const Args& args) {
    controlcore::motion::PiConfig config;
    config.kp = args.number("kp");
    config.ki = args.number("ki");
    config.tracking_time_s = args.number("tt", 0.01);
    config.output_min = args.number("umin", -1.0);
    config.output_max = args.number("umax", 1.0);
    controlcore::motion::PiController pi(config);
    const double h = args.number("h", 1.0e-4);
    const int steps = std::max(1, args.integer("steps", 1000));
    const auto schedule = args.array("esched");
    std::vector<double> times, values;
    for (int k = 0; k <= steps; ++k) {
        const double t = k * h;
        double error = schedule.size() >= 2 ? schedule[1] : 0.0;
        for (std::size_t i = 0; i + 1 < schedule.size(); i += 2) {
            if (t >= schedule[i]) error = schedule[i + 1];
        }
        if (k > 0) {
            const auto out = pi.update(error, h);
            times.push_back(t);
            values.push_back(out.value);
        }
    }
    std::printf("{\"t\":%s,\"y\":%s}\n", json_array(times).c_str(),
                json_array(values).c_str());
}

void run_current_loop(const Args& args) {
    controlcore::control::CurrentLoopConfig config;
    config.stator_resistance_ohm = args.number("rs");
    config.d_inductance_h = args.number("ld");
    config.q_inductance_h = args.number("lq", args.number("ld"));
    config.flux_linkage_wb = args.number("psi", 0.0);
    config.maximum_voltage_v = args.number("vmax", 20.0);
    config.d_axis.kp = args.number("kp");
    config.d_axis.ki = args.number("ki");
    config.d_axis.tracking_time_s = args.number("tt", 0.01);
    config.q_axis = config.d_axis;
    controlcore::control::CurrentLoop loop(config);
    const int steps = std::max(1, args.integer("steps", 100));
    const double h = args.number("h", 1.0e-4);
    const double dref = args.number("dref");
    const double qref = args.number("qref");
    const double omega = args.number("omega", 0.0);
    const double dcur = args.number("dcur", 0.0);
    const double qcur = args.number("qcur", 0.0);
    std::printf("{\"steps\":[");
    bool first = true;
    for (int k = 0; k < steps; ++k) {
        const auto out = loop.update(dref, qref, dcur, qcur, omega, h);
        if (!first) std::printf(",");
        first = false;
        std::printf("{\"dv\":%.17g,\"qv\":%.17g,\"sat\":%s}",
                    out.d_voltage_v, out.q_voltage_v,
                    out.saturated ? "true" : "false");
    }
    std::printf("]}\n");
}

void run_cl(const Args& args) {
    controlcore::motors::PmsmParameters p;
    p.variant = controlcore::motors::PmsmVariant::SurfaceMounted;
    p.stator_resistance = args.number("rs");
    p.d_inductance = args.number("ld");
    p.q_inductance = args.number("ld");
    p.permanent_magnet_flux = args.number("psi", 0.05);
    p.pole_pairs = args.integer("pp", 1);
    p.mechanical = mechanical(1.0e6);
    p.thermal = isothermal(3);
    controlcore::motors::PmsmMotorModel model(p);
    State state;
    Inputs inputs;
    model.initialize(state, inputs);
    state[2] = args.number("omega", 0.0);
    controlcore::control::CurrentLoopConfig config;
    config.stator_resistance_ohm = p.stator_resistance;
    config.d_inductance_h = p.d_inductance;
    config.q_inductance_h = p.q_inductance;
    config.flux_linkage_wb = p.permanent_magnet_flux;
    config.maximum_voltage_v = args.number("vmax", 20.0);
    config.d_axis.kp = args.number("kp");
    config.d_axis.ki = args.number("ki");
    config.d_axis.tracking_time_s = args.number("tt", 0.01);
    config.q_axis = config.d_axis;
    controlcore::control::CurrentLoop loop(config);
    const double h = args.number("h", 1.0e-4);
    const int steps = std::max(1, args.integer("steps", 200));
    const double dref = args.number("dref");
    const double qref = args.number("qref");
    const double omega = args.number("omega", 0.0);
    const std::size_t stride = static_cast<std::size_t>(std::max(1, args.integer("stride", 1)));
    controlcore::sim::Rk4Integrator rk4;
    State next(state.size());
    std::vector<double> times, dcur, qcur, dv, qv;
    for (int k = 0; k <= steps; ++k) {
        const auto out = loop.update(dref, qref, state[0], state[1], omega, h);
        if (k % stride == 0) {
            times.push_back(k * h);
            dcur.push_back(state[0]);
            qcur.push_back(state[1]);
            dv.push_back(out.d_voltage_v);
            qv.push_back(out.q_voltage_v);
        }
        if (k == steps) break;
        const double theta_e = p.pole_pairs * state[3];
        double a = 0.0, b = 0.0, c = 0.0;
        controlcore::motors::dq_to_abc(out.d_voltage_v, out.q_voltage_v, theta_e, a, b, c);
        inputs[0] = a; inputs[1] = b; inputs[2] = c; inputs[3] = 0.0;
        rk4.step(model, k * h, h, state, inputs, next);
        state = next;
    }
    std::printf("{\"t\":%s,\"id\":%s,\"iq\":%s,\"vd\":%s,\"vq\":%s}\n",
                json_array(times).c_str(), json_array(dcur).c_str(),
                json_array(qcur).c_str(), json_array(dv).c_str(),
                json_array(qv).c_str());
}

void run_observer(const Args& args) {
    controlcore::control::BackEmfObserverConfig config;
    config.resistance_ohm = args.number("rs");
    config.inductance_h = args.number("l");
    config.flux_linkage_wb = args.number("psi");
    config.bandwidth_rad_s = args.number("bw", 150.0);
    config.pll_bandwidth_rad_s = args.number("pllbw", 80.0);
    config.minimum_emf_v = args.number("minemf", 0.05);
    config.maximum_speed_rad_s = args.number("maxspeed", 400.0);
    config.confidence_time_s = args.number("conf", 0.002);
    controlcore::control::BackEmfObserver observer(config);
    const double h = args.number("h", 1.0e-4);
    const int steps = std::max(1, args.integer("steps", 1000));
    const double omega = args.number("omega", 100.0);
    const double current = args.number("current", 2.0);
    const double phase = args.number("phase", 0.0);
    std::vector<double> times, positions, speeds, confidences;
    for (int k = 0; k <= steps; ++k) {
        const double t = k * h;
        const double theta = omega * t + phase;
        // Balanced alpha/beta signals of an ideal back-EMF vector.
        const double emf_alpha = -omega * config.flux_linkage_wb * std::sin(theta);
        const double emf_beta = omega * config.flux_linkage_wb * std::cos(theta);
        const double i_alpha = current * std::cos(theta);
        const double i_beta = current * std::sin(theta);
        const double u_alpha = config.resistance_ohm * i_alpha + emf_alpha;
        const double u_beta = config.resistance_ohm * i_beta + emf_beta;
        const auto estimate = observer.update(u_alpha, u_beta, i_alpha, i_beta, h, true);
        if (k % std::max(1, args.integer("stride", 10)) == 0) {
            times.push_back(t);
            positions.push_back(estimate.position_rad);
            speeds.push_back(estimate.speed_rad_s);
            confidences.push_back(estimate.confidence);
        }
    }
    std::printf("{\"t\":%s,\"position\":%s,\"speed\":%s,\"confidence\":%s}\n",
                json_array(times).c_str(), json_array(positions).c_str(),
                json_array(speeds).c_str(), json_array(confidences).c_str());
}

void run_dcobserver(const Args& args) {
    controlcore::control::DcBackEmfObserverConfig config;
    config.resistance_ohm = args.number("rs");
    config.inductance_h = args.number("l");
    config.back_emf_constant_v_per_rad_s = args.number("ke");
    config.bandwidth_rad_s = args.number("bw", 150.0);
    config.minimum_emf_v = args.number("minemf", 0.02);
    config.maximum_speed_rad_s = args.number("maxspeed", 400.0);
    config.confidence_time_s = args.number("conf", 0.002);
    controlcore::control::DcBackEmfObserver observer(config);
    const double h = args.number("h", 1.0e-4);
    const int steps = std::max(1, args.integer("steps", 5000));
    const double omega = args.number("omega", 100.0);
    const double current = args.number("current", 0.5);
    std::vector<double> times, speeds, emfs;
    for (int k = 0; k <= steps; ++k) {
        const double t = k * h;
        const double emf = config.back_emf_constant_v_per_rad_s * omega;
        const double voltage = config.resistance_ohm * current + emf;
        const auto estimate = observer.update(voltage, current, h, true);
        if (k % std::max(1, args.integer("stride", 100)) == 0) {
            times.push_back(t);
            speeds.push_back(estimate.speed_rad_s);
            emfs.push_back(estimate.back_emf_v);
        }
    }
    std::printf("{\"t\":%s,\"speed\":%s,\"emf\":%s}\n",
                json_array(times).c_str(), json_array(speeds).c_str(),
                json_array(emfs).c_str());
}

void run_controller(const Args& args) {
    using namespace controlcore::control;
    ControllerConfig config;
    const std::string family = args.text("family", "pmsm");
    config.family = family == "dc"      ? MotorFamily::Dc
                    : family == "bldc"  ? MotorFamily::Bldc
                    : family == "induction" ? MotorFamily::Induction
                    : family == "synchronous" ? MotorFamily::Synchronous
                    : family == "stepper" ? MotorFamily::Stepper
                    : family == "srm"   ? MotorFamily::Srm
                                        : MotorFamily::Pmsm;
    const std::string variant = args.text("variant", "spm");
    config.variant = variant == "ipm" ? Variant::PmsmInterior
                     : variant == "pmdc" ? Variant::DcPermanentMagnet
                     : variant == "separately_excited" ? Variant::DcSeparatelyExcited
                     : variant == "shunt" ? Variant::DcShunt
                     : variant == "series" ? Variant::DcSeries
                     : variant == "trapezoidal" ? Variant::BldcTrapezoidal
                     : variant == "salient" ? Variant::SynchronousSalient
                     : variant == "cylindrical" ? Variant::SynchronousCylindrical
                     : variant == "squirrel_cage" ? Variant::InductionSquirrelCage
                     : variant == "wound_rotor" ? Variant::InductionWoundRotor
                     : variant == "hybrid" ? Variant::StepperHybrid
                     : variant == "variable_reluctance" ? Variant::StepperVariableReluctance
                     : variant == "permanent_magnet" ? Variant::StepperPermanentMagnet
                     : Variant::PmsmSurfaceMounted;
    const std::string mode = args.text("mode", "torque");
    config.mode = mode == "speed" ? ControlMode::Speed
                  : mode == "position" ? ControlMode::Position
                  : mode == "idle" ? ControlMode::Idle
                                   : ControlMode::Torque;
    config.pole_pairs = args.integer("pp", 1);
    config.phase_count = static_cast<std::uint8_t>(args.integer("phases", 3));
    config.rotor_teeth = args.integer("teeth", 50);
    config.maximum_current_a = args.number("imax", 10.0);
    config.maximum_modulation = args.number("mmax", kSvmLinearLimit);
    config.maximum_speed_rpm = args.number("nmax", 3000.0);
    config.nominal_bus_voltage_v = args.number("bus", 24.0);
    config.torque_constant_nm_per_a = args.number("kt", 0.05);
    config.armature_resistance_ohm = args.number("ra", 1.2);
    config.back_emf_constant_v_per_rad_s = args.number("ke", 0.055);
    config.field_resistance_ohm = args.number("rf", 10.0);
    config.field_current_reference_a = args.number("field_ref", 1.0);
    config.field_magnetizing_inductance_h = args.number("lm", 0.018);
    config.field_inductance_h = args.number("lf", 0.04);
    config.minimum_d_current_a = args.number("idmin", -1.0e9);
    config.minimum_field_current_a = args.number("ifmin", 0.05);
    config.current_loop.stator_resistance_ohm = args.number("rs", 0.5);
    config.current_loop.d_inductance_h = args.number("ld", 0.002);
    config.current_loop.q_inductance_h = args.number("lq", args.number("ld", 0.002));
    config.current_loop.flux_linkage_wb = args.number("psi", 0.05);
    config.current_loop.maximum_voltage_v = args.number("vmax", 20.0);
    config.current_loop.d_axis.kp = args.number("kp", 0.5);
    config.current_loop.d_axis.ki = args.number("ki", 300.0);
    config.current_loop.d_axis.tracking_time_s = args.number("tt", 0.002);
    config.current_loop.q_axis = config.current_loop.d_axis;
    config.speed.kp = args.number("kp_s", config.speed.kp);
    config.speed.ki = args.number("ki_s", config.speed.ki);
    config.speed.tracking_time_s = args.number("tt_s", config.speed.tracking_time_s);
    config.dc_current.kp = args.number("kp_dc", config.dc_current.kp);
    config.dc_current.ki = args.number("ki_dc", config.dc_current.ki);
    config.vf_boost = args.number("vf_boost", config.vf_boost);
    config.vf_nominal_frequency_hz = args.number("vf_f", config.vf_nominal_frequency_hz);
    config.stepper_amplitude = args.number("stepper_amp", config.stepper_amplitude);
    config.srm_turn_on_rad = args.number("srm_on", config.srm_turn_on_rad);
    config.srm_turn_off_rad = args.number("srm_off", config.srm_turn_off_rad);

    MotorController controller(config);
    controller.set_enabled(true);
    controller.set_speed_reference_rpm(args.number("speed_ref", 0.0));
    controller.set_torque_reference_nm(args.number("torque_ref", 0.0));

    FamilyFeedback feedback;
    feedback.speed_rpm = args.number("fb_speed", 0.0);
    feedback.speed_valid = args.integer("fb_speed_valid", 1) != 0;
    feedback.mechanical_angle_rad = args.number("fb_angle", 0.0);
    feedback.mechanical_angle_valid = true;
    feedback.electrical_angle_rad = args.number("fb_angle", 0.0) * config.pole_pairs;
    feedback.electrical_angle_valid = true;
    feedback.d_current_a = args.number("fb_d", 0.0);
    feedback.q_current_a = args.number("fb_q", 0.0);
    feedback.dq_valid = true;
    feedback.field_current_a = args.number("fb_field", 1.0);
    feedback.field_valid = true;
    feedback.bus_voltage_v = args.number("fb_bus", 24.0);
    feedback.bus_valid = true;

    const int steps = std::max(1, args.integer("steps", 1));
    const double h = args.number("h", 1.0e-4);
    std::printf("{\"steps\":[");
    for (int k = 0; k < steps; ++k) {
        const auto out = controller.update(feedback, h);
        const auto& snap = controller.snapshot();
        if (k) std::printf(",");
        std::printf("{\"duty\":%.17g,\"mod\":%.17g,\"angle\":%.17g,"
                    "\"torque_ref\":%.17g,\"torque_est\":%.17g,"
                    "\"current_ref\":%.17g,\"d_ref\":%.17g,\"q_ref\":%.17g,"
                    "\"sat\":%s,\"valid\":%s}",
                    out.duty, out.modulation_index, out.electrical_angle_rad,
                    snap.torque_reference_nm, snap.torque_estimate_nm,
                    snap.current_reference_a, snap.d_current_reference_a,
                    snap.q_current_reference_a, snap.saturated ? "true" : "false",
                    out.valid ? "true" : "false");
    }
    std::printf("]}\n");
}

void run_inverter(const Args& args) {
    controlcore::power::InverterParameters p;
    p.mode = controlcore::power::BridgeMode::Averaged;
    p.modulation = args.text("modulation", "sine") == "space"
                       ? controlcore::power::PwmModulation::SpaceVector
                       : controlcore::power::PwmModulation::Sinusoidal;
    p.switch_device = controlcore::power::reference_ideal_switch();
    p.diode_device = controlcore::power::reference_ideal_switch();
    controlcore::power::ThreePhaseInverterModel model(p);
    State state;
    Inputs inputs;
    model.initialize(state, inputs);
    const auto u = args.array("u");
    for (std::size_t i = 0; i < u.size() && i < inputs.size(); ++i) inputs[i] = u[i];
    const double currents[3] = {inputs[1], inputs[2], inputs[3]};
    const auto result = model.evaluate(0.0, inputs[0], currents, inputs[4],
                                       inputs[5], inputs[6] >= 0.5);
    std::printf("{\"phase\":[%.17g,%.17g,%.17g],\"line_ab\":%.17g,"
                "\"input_power\":%.17g,\"output_power\":%.17g,"
                "\"conduction_loss\":%.17g,\"saturated\":%s}\n",
                result.phase_voltage[0], result.phase_voltage[1],
                result.phase_voltage[2], result.line_voltage_ab,
                result.input_power, result.output_power,
                result.conduction_loss,
                result.modulation_saturated ? "true" : "false");
}

void run_rectifier(const Args& args) {
    controlcore::power::RectifierParameters p;
    const std::string topology = args.text("topology", "three");
    p.topology = topology == "half" ? controlcore::power::RectifierTopology::SinglePhaseHalfWave
                 : topology == "full" ? controlcore::power::RectifierTopology::SinglePhaseFullWave
                                      : controlcore::power::RectifierTopology::ThreePhaseSixPulse;
    p.mode = controlcore::power::RectifierMode::Averaged;
    p.diode = controlcore::power::reference_ideal_switch();
    p.source_peak_voltage = args.number("vpk");
    p.source_frequency_hz = args.number("f", 50.0);
    p.source_resistance = args.number("rsrc", 0.1);
    p.bus_capacitance = args.number("cap", 0.0);
    controlcore::power::RectifierModel model(p);
    State state;
    Inputs inputs;
    model.initialize(state, inputs);
    const auto u = args.array("u");
    for (std::size_t i = 0; i < u.size() && i < inputs.size(); ++i) inputs[i] = u[i];
    const double source[3] = {inputs[0], inputs.size() > 3 ? inputs[1] : 0.0,
                              inputs.size() > 3 ? inputs[2] : 0.0};
    const std::size_t phases = p.topology ==
                                       controlcore::power::RectifierTopology::ThreePhaseSixPulse
                                   ? 3
                                   : 1;
    const auto result = model.evaluate(0.0, source, phases, inputs.back());
    std::printf("{\"dc_current\":%.17g,\"input_power\":%.17g,"
                "\"output_power\":%.17g,\"conduction_loss\":%.17g,"
                "\"ripple\":%.17g,\"conducting\":%s}\n",
                result.dc_current, result.input_power, result.output_power,
                result.conduction_loss, result.ripple_voltage_estimate,
                result.conducting ? "true" : "false");
}

void run_dcdc(const Args& args) {
    controlcore::power::DcDcParameters p;
    const std::string topology = args.text("topology", "buck");
    p.topology = topology == "boost" ? controlcore::power::DcDcTopology::Boost
                 : topology == "buckboost" ? controlcore::power::DcDcTopology::BuckBoost
                                           : controlcore::power::DcDcTopology::Buck;
    p.mode = controlcore::power::DcDcMode::Averaged;
    p.inductance = args.number("l");
    p.inductor_resistance = args.number("rl", 0.0);
    p.switch_device = controlcore::power::reference_ideal_switch();
    p.freewheel_device = controlcore::power::reference_ideal_switch();
    controlcore::power::DcDcConverterModel model(p);
    State state;
    Inputs inputs;
    model.initialize(state, inputs);
    const auto u = args.array("u");
    for (std::size_t i = 0; i < u.size() && i < inputs.size(); ++i) inputs[i] = u[i];
    const auto r = model.evaluate(state[0], inputs[0], inputs[1], inputs[2],
                                  inputs[3] >= 0.5);
    std::printf("{\"il\":%.17g,\"iin\":%.17g,\"iout\":%.17g,"
                "\"pin\":%.17g,\"pout\":%.17g}\n",
                r.inductor_current, r.input_current, r.output_current,
                r.input_power, r.output_power);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: cc21_probe <scenario> key=value...\n");
        return 2;
    }
    const std::string scenario = argv[1];
    Args args(argc, argv);
    if (scenario == "sim") run_sim(args);
    else if (scenario == "fluxmap") run_fluxmap(args);
    else if (scenario == "ac") run_ac(args);
    else if (scenario == "transforms") run_transforms(args);
    else if (scenario == "modulation") run_modulation(args);
    else if (scenario == "waveform") run_waveform(args);
    else if (scenario == "pi") run_pi(args);
    else if (scenario == "currentloop") run_current_loop(args);
    else if (scenario == "cl") run_cl(args);
    else if (scenario == "observer") run_observer(args);
    else if (scenario == "dcobserver") run_dcobserver(args);
    else if (scenario == "controller") run_controller(args);
    else if (scenario == "inverter") run_inverter(args);
    else if (scenario == "rectifier") run_rectifier(args);
    else if (scenario == "dcdc") run_dcdc(args);
    else {
        std::fprintf(stderr, "unknown scenario %s\n", scenario.c_str());
        return 2;
    }
    return 0;
}
