#pragma once

#include "../config/configuration.hpp"
#include "../diagnostics/task.hpp"
#include "../integration/family_bench.hpp"
#include "../motors/bldc/bldc_motor.hpp"
#include "../motors/dc/dc_motor.hpp"
#include "../motors/induction/induction_motor.hpp"
#include "../motors/pmsm/pmsm_motor.hpp"
#include "../motors/srm/srm_motor.hpp"
#include "../motors/stepper/stepper_motor.hpp"
#include "../motors/synchronous/synchronous_motor.hpp"

#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::api {

// Virtual laboratory catalog over the seven B7 families and their variants.
// Every entry builds a real FamilyBench: B6-B8 plant and power stage, the
// family controller, B15 protection, the family guard and B16 state machine.
class FamilyRuntime {
public:
    FamilyRuntime() { (void)select("dc", "pmdc"); }

    // Factory used by the multi-axis coordinator. The returned bench keeps
    // its own B15/B16 state; coordination never shares control state.
    static std::unique_ptr<integration::FamilyBench> make_bench(
        const std::string& family, const std::string& variant) {
        const CatalogEntry* entry = find(family, variant);
        if (entry == nullptr) {
            throw std::invalid_argument("unknown family/variant: " + family +
                                        "/" + variant);
        }
        return std::make_unique<integration::FamilyBench>(build_config(*entry));
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> families()
        const {
        std::vector<std::map<std::string, std::string>> result;
        for (const CatalogEntry& entry : catalog()) {
            result.push_back({{"family", entry.family},
                              {"variant", entry.variant},
                              {"label", entry.label}});
        }
        return result;
    }

    bool select(const std::string& family, const std::string& variant) {
        const CatalogEntry* entry = find(family, variant);
        if (entry == nullptr) {
            throw std::invalid_argument("unknown family/variant: " + family +
                                        "/" + variant);
        }
        bench_ = std::make_unique<integration::FamilyBench>(
            build_config(*entry));
        family_ = family;
        variant_ = variant;
        label_ = entry->label;
        return true;
    }

    // B17 application point. The configuration is already validated and
    // authorized by ConfigurationManager; this method maps the family
    // parameters onto the bench and verifies the applied values.
    bool configure(const config::Configuration& configuration) {
        const int family_code = static_cast<int>(
            configuration.value(config::ParameterId::FamilyMotor));
        const int variant_code = static_cast<int>(
            configuration.value(config::ParameterId::FamilyVariant));
        if (variant_code < 0 ||
            static_cast<std::size_t>(variant_code) >= catalog().size()) {
            return false;
        }
        const CatalogEntry& entry = catalog()[static_cast<std::size_t>(variant_code)];
        if (family_code != family_code_of(entry.family)) return false;
        if (entry.family != family_ || entry.variant != variant_) {
            (void)select(entry.family, entry.variant);
        }
        control::ControllerConfig controller = bench_->controller().config();
        controller.speed.kp = configuration.value(config::ParameterId::FamilySpeedKp);
        controller.speed.ki = configuration.value(config::ParameterId::FamilySpeedKi);
        controller.speed.tracking_time_s =
            configuration.value(config::ParameterId::AntiwindupS);
        controller.maximum_current_a =
            configuration.value(config::ParameterId::FamilyMaxCurrentA);
        controller.maximum_speed_rpm =
            configuration.value(config::ParameterId::FamilyMaxSpeedRpm);
        controller.position_gain_rad_s_per_rad =
            configuration.value(config::ParameterId::FamilyPositionGain);
        controller.position_profile.maximum_speed_rad_s =
            configuration.value(config::ParameterId::FamilyPositionMaxSpeed);
        controller.position_profile.acceleration_rad_s2 =
            configuration.value(config::ParameterId::FamilyPositionAccel);
        controller.position_profile.deceleration_rad_s2 =
            configuration.value(config::ParameterId::FamilyPositionAccel);
        controller.current_loop.d_axis.kp =
            configuration.value(config::ParameterId::FamilyCurrentKp);
        controller.current_loop.d_axis.ki =
            configuration.value(config::ParameterId::FamilyCurrentKi);
        controller.current_loop.q_axis.kp =
            configuration.value(config::ParameterId::FamilyCurrentKp);
        controller.current_loop.q_axis.ki =
            configuration.value(config::ParameterId::FamilyCurrentKi);
        controller.field_current_reference_a =
            configuration.value(config::ParameterId::FamilyFieldCurrentA);
        controller.vf_boost =
            configuration.value(config::ParameterId::FamilyVfBoost);
        controller.vf_nominal_frequency_hz =
            configuration.value(config::ParameterId::FamilyVfNominalHz);
        controller.slip_gain_rad_s_per_a =
            configuration.value(config::ParameterId::FamilySlipGain);
        controller.stepper_amplitude =
            configuration.value(config::ParameterId::FamilyStepperAmplitude);
        controller.srm_turn_on_rad =
            configuration.value(config::ParameterId::FamilySrmTurnOnDeg) *
            motors::kPi / 180.0;
        controller.srm_turn_off_rad =
            configuration.value(config::ParameterId::FamilySrmTurnOffDeg) *
            motors::kPi / 180.0;
        controller.srm_current_hysteresis_a =
            configuration.value(config::ParameterId::FamilySrmHysteresisA);
        const int mode_code = static_cast<int>(
            configuration.value(config::ParameterId::FamilyMode));
        switch (mode_code) {
            case 0: controller.mode = control::ControlMode::Idle; break;
            case 1: controller.mode = control::ControlMode::Speed; break;
            case 2: controller.mode = control::ControlMode::Position; break;
            case 3: controller.mode = control::ControlMode::Torque; break;
            default: return false;
        }
        if (!bench_->apply_controller_config(controller)) return false;

        protection::ProtectionThresholds thresholds = bench_->thresholds();
        thresholds.oc_preventive_a =
            configuration.value(config::ParameterId::OcPreventiveA);
        thresholds.oc_timed_a =
            configuration.value(config::ParameterId::OcTimedA);
        thresholds.oc_instantaneous_a =
            configuration.value(config::ParameterId::OcInstantaneousA);
        thresholds.overvoltage_v =
            configuration.value(config::ParameterId::OvervoltageV);
        thresholds.undervoltage_v =
            configuration.value(config::ParameterId::UndervoltageV);
        thresholds.motor_warning_c =
            configuration.value(config::ParameterId::MotorWarningC);
        thresholds.motor_stop_c =
            configuration.value(config::ParameterId::MotorStopC);
        thresholds.power_warning_c =
            configuration.value(config::ParameterId::PowerWarningC);
        thresholds.power_stop_c =
            configuration.value(config::ParameterId::PowerStopC);
        if (!bench_->apply_thresholds(thresholds)) return false;
        protection::FamilyGuardConfig guard = bench_->family_guard().config();
        guard.maximum_speed_rpm = controller.maximum_speed_rpm * 1.1;
        bench_->apply_guard_config(guard);
        return verify(configuration);
    }

    [[nodiscard]] bool verify(const config::Configuration& configuration) const {
        if (bench_ == nullptr) return false;
        const control::ControllerConfig& controller =
            bench_->controller().config();
        const protection::ProtectionThresholds& thresholds =
            bench_->thresholds();
        const auto equal = [](double a, double b) {
            return std::abs(a - b) <= 1e-9 * std::max(1.0, std::abs(a));
        };
        const int family_code = static_cast<int>(
            configuration.value(config::ParameterId::FamilyMotor));
        const int mode_code = static_cast<int>(
            configuration.value(config::ParameterId::FamilyMode));
        const bool family_ok =
            static_cast<int>(controller.family) == family_code &&
            static_cast<int>(controller.mode) == mode_code;
        return family_ok &&
               equal(controller.speed.kp,
                     configuration.value(config::ParameterId::FamilySpeedKp)) &&
               equal(controller.speed.ki,
                     configuration.value(config::ParameterId::FamilySpeedKi)) &&
               equal(controller.maximum_current_a,
                     configuration.value(config::ParameterId::FamilyMaxCurrentA)) &&
               equal(controller.maximum_speed_rpm,
                     configuration.value(config::ParameterId::FamilyMaxSpeedRpm)) &&
               equal(controller.position_gain_rad_s_per_rad,
                     configuration.value(config::ParameterId::FamilyPositionGain)) &&
               equal(controller.position_profile.maximum_speed_rad_s,
                     configuration.value(config::ParameterId::FamilyPositionMaxSpeed)) &&
               equal(controller.current_loop.d_axis.kp,
                     configuration.value(config::ParameterId::FamilyCurrentKp)) &&
               equal(controller.current_loop.d_axis.ki,
                     configuration.value(config::ParameterId::FamilyCurrentKi)) &&
               equal(controller.field_current_reference_a,
                     configuration.value(config::ParameterId::FamilyFieldCurrentA)) &&
               equal(controller.vf_boost,
                     configuration.value(config::ParameterId::FamilyVfBoost)) &&
               equal(controller.vf_nominal_frequency_hz,
                     configuration.value(config::ParameterId::FamilyVfNominalHz)) &&
               equal(controller.slip_gain_rad_s_per_a,
                     configuration.value(config::ParameterId::FamilySlipGain)) &&
               equal(controller.stepper_amplitude,
                     configuration.value(config::ParameterId::FamilyStepperAmplitude)) &&
               equal(controller.srm_current_hysteresis_a,
                     configuration.value(config::ParameterId::FamilySrmHysteresisA)) &&
               equal(thresholds.oc_timed_a,
                     configuration.value(config::ParameterId::OcTimedA)) &&
               equal(thresholds.overvoltage_v,
                     configuration.value(config::ParameterId::OvervoltageV)) &&
               equal(controller.srm_turn_on_rad,
                     configuration.value(config::ParameterId::FamilySrmTurnOnDeg) *
                         motors::kPi / 180.0) &&
               equal(controller.srm_turn_off_rad,
                     configuration.value(config::ParameterId::FamilySrmTurnOffDeg) *
                         motors::kPi / 180.0) &&
               equal(bench_->family_guard().config().maximum_speed_rpm,
                     controller.maximum_speed_rpm * 1.1);
    }

    void advance_ms(int milliseconds) {
        ensure();
        if (milliseconds < 0 || milliseconds > 60'000) {
            throw std::invalid_argument("invalid advance interval");
        }
        bench_->advance_ms(milliseconds);
    }

    [[nodiscard]] std::map<std::string, std::string> command(
        const std::string& type, double reference_rpm = 0.0) {
        ensure();
        if (type == "enable") bench_->enable();
        else if (type == "start") bench_->start_speed(reference_rpm);
        else if (type == "stop") bench_->stop();
        else if (type == "disable") bench_->disable();
        else if (type == "reset") bench_->reset();
        else throw std::invalid_argument("unknown command: " + type);
        bench_->advance_ms(10);
        const state::CommandOutcome& outcome = bench_->commands().last_outcome();
        std::map<std::string, std::string> result;
        result["type"] = type;
        result["received"] = outcome.received ? "true" : "false";
        result["validated"] = outcome.validated ? "true" : "false";
        result["accepted"] = outcome.accepted ? "true" : "false";
        result["executed"] = outcome.executed ? "true" : "false";
        result["verified"] = outcome.verified ? "true" : "false";
        result["reason"] = diagnostics::command_rejection_name(outcome.reason);
        result["state"] = diagnostics::state_name(
            bench_->state_machine().state());
        return result;
    }

    void set_speed_reference(double rpm) {
        ensure();
        bench_->set_speed_reference(rpm);
    }

    void set_position_reference(double position_rad) {
        ensure();
        bench_->set_position_target(position_rad);
    }

    void set_torque_reference(double torque_nm) {
        ensure();
        bench_->set_torque_reference(torque_nm);
    }

    void inject_fault(const std::string& fault, bool active) {
        ensure();
        if (fault == "bus_undervoltage") {
            bench_->inject_bus_voltage(active ? 5.0 : 24.0);
        } else if (fault == "bus_overvoltage") {
            bench_->inject_bus_voltage(active ? 32.0 : 24.0);
        } else if (fault == "motor_overtemperature") {
            bench_->inject_motor_temperature(active ? 140.0 : 25.0);
        } else if (fault == "phase_loss") {
            bench_->inject_phase_loss(active ? 0 : -1);
        } else if (fault == "encoder_loss") {
            bench_->inject_encoder_loss(active);
        } else {
            throw std::invalid_argument("unknown fault: " + fault);
        }
    }

    void clear_faults() {
        ensure();
        bench_->clear_bench_faults();
    }

    [[nodiscard]] std::map<std::string, std::string> snapshot() const {
        ensure();
        const integration::FamilyBenchSnapshot state = bench_->snapshot();
        std::map<std::string, std::string> result;
        result["family"] = family_;
        result["variant"] = variant_;
        result["label"] = label_;
        result["mode"] = control::mode_name(bench_->controller().config().mode);
        result["state"] = diagnostics::state_name(state.state);
        result["state_code"] = std::to_string(static_cast<int>(state.state));
        result["enabled"] = state.enabled ? "true" : "false";
        result["speed_rpm"] = number(state.speed_rpm);
        result["reference_rpm"] = number(state.reference_rpm);
        result["position_rad"] = number(state.position_rad);
        result["position_reference_rad"] = number(state.position_reference_rad);
        result["current_a"] = number(state.current_a);
        result["bus_voltage_v"] = number(state.bus_voltage_v);
        result["d_current_a"] = number(state.d_current_a);
        result["q_current_a"] = number(state.q_current_a);
        result["field_current_a"] = number(state.field_current_a);
        result["motor_temperature_c"] = number(state.motor_temperature_c);
        result["torque_reference_nm"] = number(state.torque_reference_nm);
        result["torque_estimate_nm"] = number(state.torque_estimate_nm);
        result["valid"] = state.valid ? "true" : "false";
        result["saturated"] = state.saturated ? "true" : "false";
        result["protection_trip"] = state.protection_trip ? "true" : "false";
        result["protection_latched"] =
            state.protection_latched ? "true" : "false";
        result["family_latched"] = state.family_latched ? "true" : "false";
        result["family_fault"] =
            protection::family_fault_name(state.family_fault);
        result["maximum_current_a"] =
            number(bench_->controller().config().maximum_current_a);
        result["phase_count"] = std::to_string(
            bench_->controller().config().phase_count);
        return result;
    }

    bool acknowledge_alarm(const std::string& id,
                           const std::string& identity, int role) {
        ensure();
        constexpr const char* prefix = "family-";
        if (id.rfind(prefix, 0) != 0) return false;
        config::Actor actor;
        actor.identity = identity;
        actor.role = static_cast<config::Role>(std::clamp(role, 0, 3));
        return bench_->alarms().acknowledge(id.substr(7), actor,
                                             bench_->time_ns());
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> events()
        const {
        ensure();
        std::vector<std::map<std::string, std::string>> result;
        for (const diagnostics::Event& event : bench_->events().events()) {
            result.push_back({
                {"id", std::to_string(event.id + 1'000'000'000ULL)},
                {"timestamp_ns", std::to_string(event.timestamp_ns)},
                {"type", std::to_string(static_cast<int>(event.type))},
                {"severity", std::to_string(static_cast<int>(event.severity))},
                {"source", std::to_string(static_cast<int>(event.source))},
                {"state", std::to_string(static_cast<int>(event.state))},
                {"code", event.code},
                {"cause", event.cause},
                {"context", event.context},
                {"correlation", "family:" + event.correlation},
                {"previous_hash", event.previous_hash},
                {"entry_hash", event.entry_hash}});
        }
        return result;
    }

    [[nodiscard]] std::vector<std::map<std::string, std::string>> alarms()
        const {
        ensure();
        std::vector<std::map<std::string, std::string>> result;
        for (const diagnostics::Alarm& alarm : bench_->alarms().alarms()) {
            result.push_back({
                {"id", "family-" + alarm.id},
                {"code", alarm.code},
                {"severity", std::to_string(static_cast<int>(alarm.severity))},
                {"source", std::to_string(static_cast<int>(alarm.source))},
                {"state", std::to_string(static_cast<int>(alarm.state))},
                {"activated_ns", std::to_string(alarm.activated_ns)},
                {"acknowledged_ns", std::to_string(alarm.acknowledged_ns)},
                {"resolved_ns", std::to_string(alarm.resolved_ns)},
                {"correlation", "family:" + alarm.correlation}});
        }
        return result;
    }

    [[nodiscard]] const std::string& family() const noexcept { return family_; }
    [[nodiscard]] const std::string& variant() const noexcept { return variant_; }

    // B25 integration point: the firmware/HIL device link drives the same
    // bench that the virtual laboratory exposes. No second plant is created.
    [[nodiscard]] integration::FamilyBench& bench() {
        ensure();
        return *bench_;
    }
    [[nodiscard]] const integration::FamilyBench& bench() const {
        ensure();
        return *bench_;
    }

private:
    struct CatalogEntry {
        const char* family;
        const char* variant;
        const char* label;
    };

    [[nodiscard]] static const std::vector<CatalogEntry>& catalog() {
        static const std::vector<CatalogEntry> entries = {
            {"dc", "pmdc", "DC permanent magnet"},
            {"dc", "separately_excited", "DC separately excited"},
            {"dc", "shunt", "DC shunt"},
            {"dc", "series", "DC series"},
            {"bldc", "trapezoidal", "BLDC trapezoidal"},
            {"pmsm", "spm", "PMSM surface mounted"},
            {"pmsm", "ipm", "PMSM interior"},
            {"induction", "squirrel_cage", "Induction squirrel cage"},
            {"induction", "wound_rotor", "Induction wound rotor"},
            {"synchronous", "salient", "Synchronous salient"},
            {"synchronous", "cylindrical", "Synchronous cylindrical"},
            {"stepper", "hybrid", "Stepper hybrid"},
            {"stepper", "permanent_magnet", "Stepper permanent magnet"},
            {"stepper", "variable_reluctance", "Stepper variable reluctance"},
            {"srm", "analytic_map", "SRM analytic flux map"},
            {"srm", "tabulated_map", "SRM tabulated flux map"}};
        return entries;
    }

    [[nodiscard]] static int family_code_of(const std::string& family) {
        if (family == "dc") return 0;
        if (family == "bldc") return 1;
        if (family == "pmsm") return 2;
        if (family == "induction") return 3;
        if (family == "synchronous") return 4;
        if (family == "stepper") return 5;
        if (family == "srm") return 6;
        return -1;
    }

    [[nodiscard]] static const CatalogEntry* find(
        const std::string& family, const std::string& variant) {
        for (const CatalogEntry& entry : catalog()) {
            if (family == entry.family && variant == entry.variant) {
                return &entry;
            }
        }
        return nullptr;
    }

    static void ensure() {
        // select() is called by the constructor, so this is a defensive check.
    }

    [[nodiscard]] static std::string number(double value) {
        if (!std::isfinite(value)) return "nan";
        return std::to_string(value);
    }

    static motors::MechanicalParameters mechanical(double inertia,
                                                   double viscous) {
        motors::MechanicalParameters result;
        result.rotor_inertia = inertia;
        result.viscous_friction = viscous;
        result.dry_friction = 0.0;
        result.constant_load_torque = 0.0;
        result.stiction_epsilon = 1.0e-3;
        return result;
    }

    static motors::ThermalParameters two_node() {
        return motors::ThermalParameters::two_node(80.0, 5.0, 2.5, 0.5,
                                                   293.15);
    }

    static motors::ThermalParameters three_node() {
        return motors::ThermalParameters::three_node(50.0, 20.0, 5.0, 1.0, 0.5,
                                                     0.5, 0.5, 293.15);
    }

    static double reference_speed(const std::string& family) {
        if (family == "stepper") return 60.0;
        if (family == "srm") return 90.0;
        if (family == "induction" || family == "synchronous") return 500.0;
        return 600.0;
    }

    static integration::FamilyBenchConfig build_config(
        const CatalogEntry& entry) {
        using namespace controlcore;
        const std::string family = entry.family;
        const std::string variant = entry.variant;
        integration::FamilyBenchConfig config;
        config.controller.family = control::MotorFamily::Dc;
        config.controller.variant = control::Variant::DcPermanentMagnet;
        config.controller.maximum_speed_rpm = reference_speed(family);

        if (family == "dc") {
            motors::DcMotorParameters p;
            p.armature_resistance = 1.2;
            p.armature_inductance = 0.004;
            p.back_emf_constant = 0.055;
            p.torque_constant = 0.055;
            p.flux_reference_current = 1.0;
            p.mechanical = mechanical(0.0005, 5.0e-5);
            p.mechanical.constant_load_torque = 0.1;
            p.thermal = two_node();
            if (variant == "pmdc") {
                p.variant = motors::DcVariant::PermanentMagnet;
                config.controller.variant = control::Variant::DcPermanentMagnet;
            } else if (variant == "separately_excited") {
                p.variant = motors::DcVariant::SeparatelyExcited;
                p.field_resistance = 10.0;
                p.field_inductance = 0.1;
                config.controller.variant =
                    control::Variant::DcSeparatelyExcited;
                config.controller.field_resistance_ohm = 10.0;
            } else if (variant == "shunt") {
                p.variant = motors::DcVariant::Shunt;
                p.field_resistance = 10.0;
                p.field_inductance = 0.1;
                config.controller.variant = control::Variant::DcShunt;
            } else {
                p.variant = motors::DcVariant::Series;
                p.series_resistance = 0.2;
                p.series_inductance = 0.002;
                config.controller.variant = control::Variant::DcSeries;
            }
            config.motor = std::make_shared<motors::DcMotorModel>(p);
            config.controller.speed =
                motion::PiConfig{0.015, 0.0785, 0.0033, -1.0, 1.0};
            config.controller.maximum_current_a = 10.0;
            config.controller.torque_constant_nm_per_a = 0.055;
            config.controller.armature_resistance_ohm = 1.2;
            config.controller.back_emf_constant_v_per_rad_s = 0.055;
        } else if (family == "bldc") {
            motors::BldcParameters p;
            p.phase_resistance = 0.5;
            p.phase_inductance = 0.005;
            p.mutual_inductance = 0.001;
            p.back_emf_constant = 0.05;
            p.torque_constant = 0.05;
            p.pole_pairs = 2;
            p.mechanical = mechanical(0.0002, 1.0e-5);
            p.thermal = two_node();
            config.motor = std::make_shared<motors::BldcMotorModel>(p);
            config.controller.family = control::MotorFamily::Bldc;
            config.controller.variant = control::Variant::BldcTrapezoidal;
            config.controller.pole_pairs = 2;
            config.controller.phase_count = 3;
            config.controller.speed =
                motion::PiConfig{0.01, 0.05, 0.01, -1.0, 1.0};
            config.controller.maximum_current_a = 5.0;
            config.controller.torque_constant_nm_per_a = 0.05;
        } else if (family == "pmsm") {
            motors::PmsmParameters p;
            p.variant = variant == "ipm" ? motors::PmsmVariant::Interior
                                         : motors::PmsmVariant::SurfaceMounted;
            p.stator_resistance = 0.5;
            p.d_inductance = variant == "ipm" ? 0.0015 : 0.002;
            p.q_inductance = variant == "ipm" ? 0.0030 : 0.002;
            p.permanent_magnet_flux = 0.05;
            p.pole_pairs = 2;
            p.mechanical = mechanical(0.0002, 1.0e-5);
            p.thermal = three_node();
            config.motor = std::make_shared<motors::PmsmMotorModel>(p);
            config.controller.family = control::MotorFamily::Pmsm;
            config.controller.variant = variant == "ipm"
                                            ? control::Variant::PmsmInterior
                                            : control::Variant::PmsmSurfaceMounted;
            config.controller.pole_pairs = 2;
            config.controller.phase_count = 3;
            config.controller.speed =
                motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
            config.controller.maximum_current_a = 4.0;
            config.controller.torque_constant_nm_per_a = 0.15;
            config.controller.current_loop.stator_resistance_ohm = 0.5;
            config.controller.current_loop.d_inductance_h = p.d_inductance;
            config.controller.current_loop.q_inductance_h = p.q_inductance;
            config.controller.current_loop.flux_linkage_wb =
                p.permanent_magnet_flux;
            config.controller.current_loop.maximum_voltage_v = 20.0;
            config.controller.current_loop.d_axis =
                motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
            config.controller.current_loop.q_axis =
                motion::PiConfig{0.4, 200.0, 0.002, -20.0, 20.0};
        } else if (family == "induction") {
            motors::InductionParameters p;
            p.rotor = variant == "wound_rotor"
                          ? motors::InductionRotor::WoundRotor
                          : motors::InductionRotor::SquirrelCage;
            p.stator_resistance = 0.5;
            p.rotor_resistance = 0.4;
            p.stator_inductance = 0.08;
            p.rotor_inductance = 0.08;
            p.magnetizing_inductance = 0.075;
            p.pole_pairs = 2;
            p.mechanical = mechanical(0.001, 1.0e-4);
            p.thermal = three_node();
            config.motor = std::make_shared<motors::InductionMotorModel>(p);
            config.controller.family = control::MotorFamily::Induction;
            config.controller.variant =
                variant == "wound_rotor"
                    ? control::Variant::InductionWoundRotor
                    : control::Variant::InductionSquirrelCage;
            config.controller.pole_pairs = 2;
            config.controller.phase_count = 3;
            config.controller.speed =
                motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
            config.controller.maximum_current_a = 5.0;
            config.controller.vf_boost = 0.08;
            config.controller.vf_nominal_frequency_hz = 50.0;
            config.controller.slip_gain_rad_s_per_a = 2.0;
            config.controller.speed_filter_time_s = 0.002;
        } else if (family == "synchronous") {
            motors::SynchronousParameters p;
            p.stator_resistance = 0.5;
            p.d_inductance = 0.02;
            p.q_inductance = variant == "salient" ? 0.03 : 0.02;
            p.field_inductance = 0.04;
            p.magnetizing_inductance = 0.018;
            p.field_resistance = 2.0;
            p.pole_pairs = 2;
            p.mechanical = mechanical(0.001, 1.0e-4);
            p.thermal = three_node();
            config.motor = std::make_shared<motors::SynchronousMotorModel>(p);
            config.controller.family = control::MotorFamily::Synchronous;
            config.controller.variant =
                variant == "salient" ? control::Variant::SynchronousSalient
                                     : control::Variant::SynchronousCylindrical;
            config.controller.pole_pairs = 2;
            config.controller.phase_count = 3;
            config.controller.speed =
                motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
            config.controller.maximum_current_a = 5.0;
            config.controller.vf_boost = 0.08;
            config.controller.vf_nominal_frequency_hz = 50.0;
            config.controller.field_resistance_ohm = 2.0;
            config.controller.field_inductance_h = p.field_inductance;
            config.controller.field_magnetizing_inductance_h =
                p.magnetizing_inductance;
            config.controller.field_current_reference_a = 1.0;
            config.controller.speed_filter_time_s = 0.001;
            // Rotor-referenced current control. The d axis carries the field
            // flux, so the torque current is the q axis.
            config.controller.current_loop.stator_resistance_ohm = 0.5;
            config.controller.current_loop.d_inductance_h = p.d_inductance;
            config.controller.current_loop.q_inductance_h = p.q_inductance;
            config.controller.current_loop.flux_linkage_wb =
                p.magnetizing_inductance * 1.0;
            config.controller.current_loop.maximum_voltage_v = 20.0;
            config.controller.current_loop.d_axis =
                motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
            config.controller.current_loop.q_axis =
                motion::PiConfig{4.0, 800.0, 0.002, -20.0, 20.0};
        } else if (family == "stepper") {
            motors::StepperParameters p;
            p.phase_count = 3;
            p.rotor_teeth = 50;
            p.phase_resistance = 1.0;
            p.inductance_base = 0.01;
            p.inductance_amplitude = 0.005;
            p.magnet_flux = variant == "variable_reluctance" ? 0.0 : 0.001;
            p.detent_torque =
                variant == "variable_reluctance" ? 0.0 : 0.01;
            p.variant = variant == "variable_reluctance"
                            ? motors::StepperVariant::VariableReluctance
                            : (variant == "permanent_magnet"
                                   ? motors::StepperVariant::PermanentMagnet
                                   : motors::StepperVariant::Hybrid);
            p.mechanical = mechanical(1.0e-5, 1.0e-4);
            p.thermal = motors::ThermalParameters::two_node(10.0, 3.0, 1.0,
                                                            0.5);
            config.motor = std::make_shared<motors::StepperMotorModel>(p);
            config.controller.family = control::MotorFamily::Stepper;
            config.controller.variant =
                variant == "variable_reluctance"
                    ? control::Variant::StepperVariableReluctance
                    : (variant == "permanent_magnet"
                           ? control::Variant::StepperPermanentMagnet
                           : control::Variant::StepperHybrid);
            config.controller.phase_count = 3;
            config.controller.rotor_teeth = 50;
            config.controller.speed =
                motion::PiConfig{0.02, 0.2, 0.005, -1.0, 1.0};
            config.controller.maximum_current_a = 0.5;
            // Per-phase current regulation must track the sinusoidal
            // microstep vector at the electrical frequency (50 Hz at 60 rpm
            // with 50 rotor teeth). The loop is sampled at 20 kHz and has
            // enough bandwidth for that reference.
            config.controller.stepper_current =
                motion::PiConfig{1.0, 400.0, 0.0002, -1.0, 1.0};
            config.controller.speed_filter_time_s = 0.005;
            config.control_period_ns = 50'000;
            config.guard.check_following_error = true;
            config.guard.maximum_following_error_rad = 0.50;
        } else {
            motors::SrmParameters p;
            p.phase_count = 3;
            p.rotor_teeth = 6;
            p.phase_resistance = 0.5;
            if (variant == "tabulated_map") {
                std::vector<double> currents;
                std::vector<double> angles;
                std::vector<std::vector<double>> flux;
                for (int i = -10; i <= 10; ++i) currents.push_back(i * 5.0);
                for (int a = 0; a < 24; ++a) {
                    angles.push_back(motors::kTwoPi * a / 24.0);
                }
                for (double current : currents) {
                    std::vector<double> row;
                    for (double angle : angles) {
                        const double inductance =
                            0.001 + 0.0045 *
                                        (1.0 + std::cos(6.0 * angle));
                        row.push_back(inductance * 5.0 *
                                      std::tanh(current / 5.0));
                    }
                    flux.push_back(std::move(row));
                }
                p.flux_map = std::make_shared<motors::TabulatedFluxMap>(
                    std::move(currents), std::move(angles), std::move(flux));
                config.controller.variant = control::Variant::SrmTabulatedMap;
            } else {
                p.flux_map = std::make_shared<motors::AnalyticSrmFluxMap>(
                    0.001, 0.01, 5.0, 6);
                config.controller.variant = control::Variant::SrmAnalyticMap;
            }
            p.mechanical = mechanical(0.001, 1.0e-4);
            p.thermal = motors::ThermalParameters::two_node(10.0, 3.0, 1.0,
                                                            0.5);
            config.motor = std::make_shared<motors::SrmMotorModel>(p);
            config.controller.family = control::MotorFamily::Srm;
            config.controller.phase_count = 3;
            config.controller.rotor_teeth = 6;
            // Damping of the speed loop against the SRM inertia: with the
            // former kp the closed loop had zeta ~= 0.16 and a multi-second
            // limit cycle. kp = 0.15 gives a damped response without
            // reducing current or torque limits.
            config.controller.speed =
                motion::PiConfig{0.3, 0.3, 0.005, -1.0, 1.0};
            config.controller.speed_filter_time_s = 0.003;
            config.controller.maximum_current_a = 0.7;
            config.controller.srm_turn_on_rad = motors::kPi;
            config.controller.srm_turn_off_rad = 1.95 * motors::kPi;
            config.controller.srm_current_hysteresis_a = 0.03;
            config.control_period_ns = 50'000;
        }

        config.thresholds.overvoltage_v = 30.0;
        config.thresholds.undervoltage_v = 10.0;
        config.thresholds.power_loss_voltage_v = 8.0;
        config.thresholds.oc_timed_a = 12.0;
        config.thresholds.oc_instantaneous_a = 18.0;
        config.thresholds.oc_preventive_a = 10.0;
        config.thresholds.motor_stop_c = 130.0;
        config.thresholds.motor_warning_c = 110.0;
        config.thresholds.power_stop_c = 110.0;
        config.thresholds.power_warning_c = 100.0;
        config.overcurrent_threshold_a = 20.0;
        return config;
    }

    std::unique_ptr<integration::FamilyBench> bench_;
    std::string family_ = "dc";
    std::string variant_ = "pmdc";
    std::string label_ = "DC permanent magnet";
};

}  // namespace controlcore::api
