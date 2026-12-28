#pragma once

#include "../control/bldc_sensorless.hpp"
#include "../control/controller.hpp"
#include "../control/observers.hpp"
#include "../control/srm_low_speed_startup.hpp"
#include "../control/srm_pulse_sequencer.hpp"
#include "../diagnostics/alarm.hpp"
#include "../diagnostics/task.hpp"
#include "../power/common/semiconductor.hpp"
#include "../power/dc_link/dc_link.hpp"
#include "../power/h_bridges/h_bridge.hpp"
#include "../power/integration/dc_motor_drive.hpp"
#include "../power/integration/multiphase_drive.hpp"
#include "../power/integration/three_phase_drive.hpp"
#include "../power/inverters/inverter.hpp"
#include "../power/inverters/multiphase_bridge.hpp"
#include "../protection/family_guard.hpp"
#include "../protection/supervisor.hpp"
#include "../sim/simulation_engine.hpp"
#include "../state/command.hpp"
#include "../state/state_machine.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::integration {

struct FamilyBenchConfig {
    std::shared_ptr<sim::PhysicalModel> motor;
    control::ControllerConfig controller;
    protection::ProtectionThresholds thresholds;
    protection::FamilyGuardConfig guard;
    state::CommandArbiterConfig commands;

    double source_voltage_v = 24.0;
    double source_resistance_ohm = 0.05;
    double source_current_limit_a = 20.0;
    double link_capacitance_f = 470.0e-6;
    double link_esr_ohm = 0.01;
    double link_bleed_resistance_ohm = 1000.0;
    double initial_bus_voltage_v = 24.0;
    double load_torque_nm = 0.0;
    double overcurrent_threshold_a = 20.0;
    // Optional braking actuator and energy sink. The coordinator decides
    // whether the converter may return energy and whether the brake is on.
    bool braking_available = false;
    bool regenerative_requested = false;
    bool absorber_available = false;
    power::BrakingParameters braking;

    // Sensorless back-EMF observer for PMSM. It runs continuously while the
    // encoder is available and can only replace it after an explicit
    // authorization (see authorize_sensorless). Induction, SRM, BLDC and
    // wound-field machines need other observability models and are rejected.
    bool sensorless_observer = false;
    double observer_bandwidth_rad_s = 400.0;
    double observer_pll_bandwidth_rad_s = 150.0;
    double observer_minimum_emf_v = 0.05;
    double observer_confidence_time_s = 0.005;
    double dc_observer_inductance_h = 0.004;
    double induction_observer_stator_resistance_ohm = 0.5;
    double induction_observer_rotor_resistance_ohm = 0.4;
    double induction_observer_stator_inductance_h = 0.08;
    double induction_observer_rotor_inductance_h = 0.08;
    double induction_observer_magnetizing_inductance_h = 0.075;
    double induction_observer_kp = 2.0;
    double induction_observer_ki = 50.0;
    double wfsm_observer_gain_v = 20.0;
    double wfsm_observer_filter_cutoff_rad_s = 1000.0;
    // The SRM observer needs the same flux map as the plant; it is declared
    // separately because the plant interface does not expose it.
    std::shared_ptr<const motors::FluxMap> srm_flux_map;
    // Diagnostic pulse injection for the SRM at standstill. Pulses are
    // sequenced through the converter only while no torque is demanded and
    // the mechanical speed is inside the injection window. The measured
    // incremental inductances feed SrmInjectionObserver; the flux observer
    // takes over once normal commutation provides enough excitation.
    bool srm_pulse_estimation = false;
    double srm_pulse_phase_resistance_ohm = 0.5;
    double srm_pulse_voltage_fraction = 0.2;
    double srm_pulse_target_current_a = 0.5;
    double srm_pulse_maximum_current_a = 1.5;
    double srm_pulse_time_s = 0.002;
    double srm_pulse_settle_time_s = 0.001;
    double srm_pulse_maximum_speed_rad_s = 2.0;
    double srm_pulse_maximum_residual_h = 5.0e-4;
    // Encoderless start from standstill: short torque bursts alternated with
    // a full injection measurement, so the angle is refreshed before the
    // rotor can slip out of the motoring window. The flux observer takes over
    // as soon as it becomes valid.
    bool srm_low_speed_start = false;
    double srm_startup_target_current_a = 0.6;
    double srm_startup_hysteresis_a = 0.05;
    double srm_startup_drive_time_s = 0.01;
    double srm_startup_settle_time_s = 0.03;
    double srm_startup_measure_time_s = 0.005;
    double srm_startup_handover_speed_rad_s = 50.0;
    double srm_startup_flux_confidence_time_s = 0.005;
    double srm_startup_grace_time_s = 0.5;
    // Hand-over: the flux angle and speed must agree with the trusted probing
    // estimate for a sustained dwell; short interleaved-excitation gaps pause
    // (not reset) the dwell. After the switch a sustained loss, beyond the
    // chopping gaps and after a minimum time in flux mode, returns to probing.
    double srm_startup_handover_dwell_s = 0.3;
    double srm_startup_handover_angle_coherence_rad = 0.1;
    double srm_startup_handover_speed_coherence_fraction = 0.25;
    double srm_startup_handover_speed_coherence_margin_rad_s = 0.5;
    double srm_startup_flux_gap_tolerance_s = 0.04;
    double srm_startup_minimum_handover_time_s = 0.5;
    double srm_startup_reversion_time_s = 0.4;
    double srm_startup_maximum_time_s = 20.0;
    // Start envelope supervised while probing: estimator resolution,
    // acceleration, travel, blocked rotor and wrong direction. They are
    // virtual-bench values, not industrial safety limits.
    double srm_startup_maximum_speed_rad_s = 12.0;
    double srm_startup_maximum_acceleration_rad_s2 = 100.0;
    double srm_startup_maximum_displacement_rad = 125.0;
    double srm_startup_stall_speed_rad_s = 0.5;
    double srm_startup_acquisition_time_s = 0.6;
    double srm_startup_reversal_speed_rad_s = 0.5;
    double srm_startup_maximum_position_age_s = 0.2;

    sim::TimeNs simulation_step_ns = 5'000;
    sim::TimeNs control_period_ns = 1'000'000;
    std::uint64_t seed = 1000;

    void validate() const {
        if (!motor) throw std::invalid_argument("bench motor is null");
        if (simulation_step_ns <= 0 || control_period_ns <= 0) {
            throw std::invalid_argument("invalid bench timing");
        }
        if (control_period_ns % simulation_step_ns != 0) {
            throw std::invalid_argument(
                "control period must be a simulation-step multiple");
        }
        if (!(source_voltage_v > 0.0) || !(source_resistance_ohm > 0.0) ||
            !(link_capacitance_f > 0.0) || !(initial_bus_voltage_v > 0.0)) {
            throw std::invalid_argument("invalid bench power stage");
        }
        controller.validate();
        guard.validate();
        if (sensorless_observer &&
            controller.family != control::MotorFamily::Pmsm &&
            controller.family != control::MotorFamily::Dc &&
            controller.family != control::MotorFamily::Induction &&
            controller.family != control::MotorFamily::Synchronous &&
            controller.family != control::MotorFamily::Srm &&
            controller.family != control::MotorFamily::Bldc) {
            throw std::invalid_argument(
                "unsupported sensorless observer family");
        }
        if (sensorless_observer &&
            controller.family == control::MotorFamily::Srm &&
            !srm_flux_map) {
            throw std::invalid_argument("SRM sensorless needs a flux map");
        }
        if (srm_pulse_estimation &&
            (controller.family != control::MotorFamily::Srm ||
             !srm_flux_map)) {
            throw std::invalid_argument(
                "SRM pulse estimation needs an SRM and a flux map");
        }
        if (srm_pulse_estimation &&
            (!(srm_pulse_phase_resistance_ohm >= 0.0) ||
             !(srm_pulse_voltage_fraction > 0.0) ||
             !(srm_pulse_voltage_fraction <= 1.0) ||
             !(srm_pulse_target_current_a > 0.0) ||
             !(srm_pulse_maximum_current_a >
               srm_pulse_target_current_a) ||
             !(srm_pulse_time_s > 0.0) ||
             !(srm_pulse_settle_time_s > 0.0) ||
             !(srm_pulse_maximum_speed_rad_s > 0.0) ||
             !(srm_pulse_maximum_residual_h > 0.0))) {
            throw std::invalid_argument(
                "invalid SRM pulse estimation parameters");
        }
        if (srm_low_speed_start &&
            (!srm_pulse_estimation ||
             controller.family != control::MotorFamily::Srm ||
             !(srm_startup_target_current_a > 0.0) ||
             !(srm_startup_hysteresis_a >= 0.0) ||
             !(srm_startup_drive_time_s > 0.0) ||
             !(srm_startup_settle_time_s >= 0.0) ||
             !(srm_startup_measure_time_s >= 0.0) ||
             !(srm_startup_handover_speed_rad_s > 0.0) ||
             !(srm_startup_flux_confidence_time_s > 0.0) ||
             !(srm_startup_grace_time_s > 0.0) ||
             !(srm_startup_handover_dwell_s > 0.0) ||
             !(srm_startup_handover_angle_coherence_rad > 0.0) ||
             !(srm_startup_handover_speed_coherence_fraction > 0.0) ||
             !(srm_startup_handover_speed_coherence_margin_rad_s >= 0.0) ||
             !(srm_startup_flux_gap_tolerance_s > 0.0) ||
             !(srm_startup_minimum_handover_time_s > 0.0) ||
             !(srm_startup_reversion_time_s > 0.0) ||
             !(srm_startup_maximum_time_s > 0.0) ||
             !(srm_startup_maximum_speed_rad_s > 0.0) ||
             !(srm_startup_maximum_acceleration_rad_s2 > 0.0) ||
             !(srm_startup_maximum_displacement_rad > 0.0) ||
             !(srm_startup_stall_speed_rad_s > 0.0) ||
             !(srm_startup_acquisition_time_s > 0.0) ||
             !(srm_startup_reversal_speed_rad_s > 0.0) ||
             !(srm_startup_maximum_position_age_s >
               srm_startup_measure_time_s))) {
            throw std::invalid_argument(
                "SRM low-speed start needs pulse estimation and valid "
                "parameters");
        }
    }
};

struct FamilyBenchSnapshot {
    control::MotorFamily family = control::MotorFamily::Dc;
    control::Variant variant = control::Variant::DcPermanentMagnet;
    control::ControlMode mode = control::ControlMode::Idle;
    state::State state = state::State::Boot;
    bool enabled = false;
    bool protection_trip = false;
    bool protection_latched = false;
    bool family_latched = false;
    protection::FamilyFault family_fault = protection::FamilyFault::None;
    double speed_rpm = 0.0;
    double reference_rpm = 0.0;
    double position_rad = 0.0;
    double position_reference_rad = 0.0;
    double current_a = 0.0;
    double bus_voltage_v = 0.0;
    double d_current_a = 0.0;
    double q_current_a = 0.0;
    double field_current_a = 0.0;
    double motor_temperature_c = 0.0;
    double torque_reference_nm = 0.0;
    double torque_estimate_nm = 0.0;
    double brake_power_w = 0.0;
    bool valid = false;
    bool saturated = false;
};

// Family-independent virtual bench: B8 power stage + B7 plant + B14-style
// regulation implemented by the new family controller + B15 generic
// supervision + family guard + B16 state machine and command arbitration. The
// only measurement source is the simulated plant; no expected values are
// injected into the control path.
class FamilyBench {
public:
    explicit FamilyBench(FamilyBenchConfig config)
        : config_(std::move(config)),
          controller_(config_.controller),
          supervisor_(config_.thresholds),
          guard_(config_.guard),
          commands_(config_.commands) {
        config_.validate();
        if (config_.sensorless_observer) {
            if (config_.controller.family == control::MotorFamily::Pmsm) {
                control::BackEmfObserverConfig observer;
                observer.resistance_ohm =
                    config_.controller.current_loop.stator_resistance_ohm;
                observer.inductance_h =
                    0.5 * (config_.controller.current_loop.d_inductance_h +
                           config_.controller.current_loop.q_inductance_h);
                observer.flux_linkage_wb =
                    config_.controller.current_loop.flux_linkage_wb;
                observer.bandwidth_rad_s = config_.observer_bandwidth_rad_s;
                observer.pll_bandwidth_rad_s =
                    config_.observer_pll_bandwidth_rad_s;
                observer.minimum_emf_v = config_.observer_minimum_emf_v;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm) *
                    static_cast<double>(config_.controller.pole_pairs);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                observer_ =
                    std::make_unique<control::BackEmfObserver>(observer);
            } else if (config_.controller.family == control::MotorFamily::Dc) {
                control::DcBackEmfObserverConfig observer;
                observer.resistance_ohm =
                    config_.controller.armature_resistance_ohm;
                observer.inductance_h = config_.dc_observer_inductance_h;
                observer.back_emf_constant_v_per_rad_s =
                    config_.controller.back_emf_constant_v_per_rad_s;
                observer.bandwidth_rad_s = config_.observer_bandwidth_rad_s;
                observer.minimum_emf_v = config_.observer_minimum_emf_v;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                dc_observer_ =
                    std::make_unique<control::DcBackEmfObserver>(observer);
            } else if (config_.controller.family ==
                       control::MotorFamily::Srm) {
                control::SrmFluxObserverConfig observer;
                observer.phase_count =
                    static_cast<int>(config_.controller.phase_count);
                observer.rotor_teeth = config_.controller.rotor_teeth;
                observer.phase_resistance_ohm = 0.5;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                srm_observer_ = std::make_unique<control::SrmFluxObserver>(
                    observer, config_.srm_flux_map);
            } else if (config_.controller.family ==
                       control::MotorFamily::Synchronous) {
                control::WoundFieldSmoConfig observer;
                observer.stator_resistance_ohm =
                    config_.controller.current_loop.stator_resistance_ohm;
                observer.q_inductance_h =
                    config_.controller.current_loop.q_inductance_h;
                observer.sliding_gain_v = config_.wfsm_observer_gain_v;
                observer.filter_cutoff_rad_s =
                    config_.wfsm_observer_filter_cutoff_rad_s;
                observer.minimum_field_current_a =
                    config_.controller.minimum_field_current_a;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm) *
                    static_cast<double>(config_.controller.pole_pairs);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                wfsm_observer_ =
                    std::make_unique<control::WoundFieldSmoObserver>(observer);
                control::WoundFieldInjectionConfig injection;
                injection.stator_inductance_h =
                    config_.controller.current_loop.d_inductance_h;
                injection.field_inductance_h =
                    config_.controller.field_inductance_h;
                injection.field_resistance_ohm =
                    config_.controller.field_resistance_ohm;
                injection.field_mutual_inductance_h =
                    config_.controller.field_magnetizing_inductance_h;
                injection.pole_pairs = config_.controller.pole_pairs;
                injection.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm) *
                    static_cast<double>(config_.controller.pole_pairs);
                injection.confidence_time_s =
                    config_.observer_confidence_time_s;
                wfsm_injection_observer_ =
                    std::make_unique<control::WoundFieldInjectionObserver>(
                        injection);
            } else if (config_.controller.family ==
                       control::MotorFamily::Bldc) {
                control::BldcSensorlessConfig observer;
                observer.pole_pairs = config_.controller.pole_pairs;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm) *
                    static_cast<double>(config_.controller.pole_pairs);
                observer.minimum_speed_rad_s =
                    std::min(10.0, 0.05 * observer.maximum_speed_rad_s);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                bldc_observer_ =
                    std::make_unique<control::BldcSensorlessObserver>(
                        observer);
            } else {
                control::InductionMrsConfig observer;
                observer.stator_resistance_ohm =
                    config_.induction_observer_stator_resistance_ohm;
                observer.rotor_resistance_ohm =
                    config_.induction_observer_rotor_resistance_ohm;
                observer.stator_inductance_h =
                    config_.induction_observer_stator_inductance_h;
                observer.rotor_inductance_h =
                    config_.induction_observer_rotor_inductance_h;
                observer.magnetizing_inductance_h =
                    config_.induction_observer_magnetizing_inductance_h;
                observer.pole_pairs = config_.controller.pole_pairs;
                observer.adaptation_kp = config_.induction_observer_kp;
                observer.adaptation_ki = config_.induction_observer_ki;
                observer.maximum_speed_rad_s =
                    control::rpm_to_rad_s(
                        config_.controller.maximum_speed_rpm) *
                    static_cast<double>(config_.controller.pole_pairs);
                observer.confidence_time_s =
                    config_.observer_confidence_time_s;
                induction_observer_ =
                    std::make_unique<control::InductionMrsObserver>(observer);
            }
        }
        if (config_.controller.family == control::MotorFamily::Srm &&
            config_.srm_pulse_estimation) {
            control::SrmPulseConfig pulse;
            pulse.phase_count =
                static_cast<int>(config_.controller.phase_count);
            pulse.phase_resistance_ohm =
                config_.srm_pulse_phase_resistance_ohm;
            pulse.voltage_fraction = config_.srm_pulse_voltage_fraction;
            pulse.target_current_a = config_.srm_pulse_target_current_a;
            pulse.maximum_current_a = config_.srm_pulse_maximum_current_a;
            pulse.maximum_pulse_time_s = config_.srm_pulse_time_s;
            pulse.settle_time_s = config_.srm_pulse_settle_time_s;
            srm_pulse_sequencer_ =
                std::make_unique<control::SrmPulseSequencer>(pulse);
            control::SrmInjectionConfig injection;
            injection.phase_count =
                static_cast<int>(config_.controller.phase_count);
            injection.rotor_teeth = config_.controller.rotor_teeth;
            injection.target_current_a = config_.srm_pulse_target_current_a;
            injection.maximum_residual_h =
                config_.srm_pulse_maximum_residual_h;
            srm_injection_observer_ =
                std::make_unique<control::SrmInjectionObserver>(
                    injection, config_.srm_flux_map);
        }
        if (config_.srm_low_speed_start) {
            control::SrmStartupConfig startup;
            startup.phase_count =
                static_cast<int>(config_.controller.phase_count);
            startup.rotor_teeth = config_.controller.rotor_teeth;
            startup.turn_on_rad = config_.controller.srm_turn_on_rad;
            startup.turn_off_rad = config_.controller.srm_turn_off_rad;
            startup.target_current_a =
                config_.srm_startup_target_current_a;
            startup.hysteresis_a = config_.srm_startup_hysteresis_a;
            startup.drive_time_s = config_.srm_startup_drive_time_s;
            startup.settle_time_s = config_.srm_startup_settle_time_s;
            startup.measure_time_s = config_.srm_startup_measure_time_s;
            startup.maximum_speed_rad_s =
                config_.srm_startup_maximum_speed_rad_s;
            startup.maximum_position_age_s =
                config_.srm_startup_maximum_position_age_s;
            srm_startup_ =
                std::make_unique<control::SrmLowSpeedStartup>(startup);
        }
        build_drive();
        bind_ports();
        engine_ = std::make_unique<sim::SimulationEngine>(
            sim::EngineConfig{0, config_.simulation_step_ns, config_.seed},
            drive_);
        engine_->set_input(port(LoadTorque), config_.load_torque_nm);
        engine_->set_input(port(StageEnable), 0.0);
        engine_->set_input(port(SourceEnable), 1.0);
        engine_->set_input(port(BleedEnable), 1.0);
        engine_->set_input(port(RegenAllowed), 1.0);
        set_neutral_inputs();
        engine_->add_periodic_task(
            "family_control", config_.control_period_ns, 0, 0,
            [this](sim::SimulationEngine& engine) { control_step(engine); });
        state_.boot(0);
        const bool self_test = state_.self_test(0, true, true);
        if (!self_test) {
            throw std::runtime_error("family bench self-test failed");
        }
        engine_->start();
    }

    void advance_ms(int milliseconds) {
        if (milliseconds < 0) {
            throw std::invalid_argument("advance requires non-negative ms");
        }
        engine_->advance(static_cast<sim::TimeNs>(milliseconds) * 1'000'000);
    }

    void enable() { submit(state::CommandType::Enable, 0.0); }
    void start_speed(double rpm) {
        submit(state::CommandType::Start, rpm);
    }
    void stop() { submit(state::CommandType::Stop, 0.0); }
    void disable() { submit(state::CommandType::Disable, 0.0); }
    void reset() { submit(state::CommandType::Reset, 0.0); }

    void set_load_torque(double torque_nm) {
        if (!std::isfinite(torque_nm)) {
            throw std::invalid_argument("invalid load torque");
        }
        config_.load_torque_nm = torque_nm;
        engine_->set_input(port(LoadTorque), torque_nm);
    }

    void set_mode(control::ControlMode mode) { controller_.set_mode(mode); }
    void set_speed_reference(double rpm) {
        if (!std::isfinite(rpm)) {
            throw std::invalid_argument("invalid speed reference");
        }
        controller_.set_mode(control::ControlMode::Speed);
        controller_.set_speed_reference_rpm(rpm);
    }

    [[nodiscard]] double maximum_speed_rpm() const noexcept {
        return controller_.config().maximum_speed_rpm;
    }
    void set_position_target(double position_rad) {
        controller_.set_position_reference_rad(position_rad);
    }
    void set_torque_reference(double torque_nm) {
        controller_.set_torque_reference_nm(torque_nm);
    }

    // Virtual-bench fault injection. Only physical inputs are changed; the
    // controller and protections produce the response.
    void inject_bus_voltage(double voltage) {
        bench_bus_override_ = std::isfinite(voltage);
        bench_bus_voltage_ = voltage;
    }
    void inject_motor_temperature(double temperature_c) {
        bench_motor_temperature_override_ = std::isfinite(temperature_c);
        bench_motor_temperature_c_ = temperature_c;
    }
    void inject_phase_loss(int phase) {
        bench_phase_loss_ = phase;
    }
    void inject_encoder_loss(bool active) {
        bench_encoder_loss_ = active;
        if (!active) sensorless_authorized_ = false;
    }
    // Virtual-bench mechanical jam: hold the shaft at its current angle.
    void inject_rotor_lock(bool locked) {
        if (locked && !bench_rotor_locked_) {
            locked_rotor_angle_ = state_value(rotor_angle_state_);
        }
        bench_rotor_locked_ = locked;
    }
    void clear_bench_faults() {
        bench_bus_override_ = false;
        bench_motor_temperature_override_ = false;
        bench_phase_loss_ = -1;
        bench_encoder_loss_ = false;
        sensorless_authorized_ = false;
    }

    // Explicit authorization to keep running on the estimated feedback after
    // the encoder is lost. It requires a currently valid observer estimate and
    // is refused in position mode, where an absolute multi-turn position is
    // not observable from the back-EMF. A later loss of observability clears
    // the authorization and requires a new one, mirroring R05.2.
    bool authorize_sensorless() {
        if ((!observer_ && !dc_observer_ && !induction_observer_ &&
             !wfsm_observer_ && !srm_observer_ &&
             !srm_injection_observer_ && !bldc_observer_) ||
            !bench_encoder_loss_) {
            return false;
        }
        if (controller_.config().mode == control::ControlMode::Position) {
            return false;
        }
        if (observer_) {
            if (!observer_->estimate().position_valid) return false;
        } else if (dc_observer_) {
            if (!dc_observer_->estimate().speed_valid) return false;
        } else if (wfsm_observer_) {
            const bool valid = wfsm_observer_->estimate().position_valid ||
                               (wfsm_injection_observer_ &&
                                wfsm_injection_observer_->estimate()
                                    .position_valid);
            if (!valid) return false;
        } else if (srm_observer_ || srm_injection_observer_) {
            const bool flux_valid =
                srm_observer_ && srm_observer_->estimate().position_valid;
            const bool injection_valid =
                srm_injection_observer_ &&
                srm_injection_observer_->estimate().position_valid;
            if (!flux_valid && !injection_valid) return false;
        } else if (bldc_observer_) {
            if (!bldc_observer_->estimate().valid) return false;
        } else if (!induction_observer_->estimate().speed_valid) {
            return false;
        }
        sensorless_authorized_ = true;
        return true;
    }

    [[nodiscard]] bool sensorless_active() const noexcept {
        return sensorless_authorized_ && bench_encoder_loss_;
    }
    [[nodiscard]] bool srm_startup_finished() const noexcept {
        return srm_startup_done_;
    }
    [[nodiscard]] double srm_startup_speed_rad_s() const noexcept {
        return srm_startup_speed_rad_s_;
    }
    // Commutation angle the start sequencer is presenting to the controller,
    // with the measurement-latency compensation applied.
    [[nodiscard]] double srm_startup_position_rad() const noexcept {
        return srm_startup_output_.position_rad;
    }
    [[nodiscard]] const control::SrmStartupOutput& srm_startup_state()
        const noexcept {
        return srm_startup_output_;
    }
    // Virtual-bench condition: place the rotor at a known mechanical angle
    // before an encoderless start. It is a plant state, never fed to the
    // controller.
    void inject_rotor_angle(double angle_rad) {
        if (!std::isfinite(angle_rad)) {
            throw std::invalid_argument("invalid rotor angle");
        }
        if (rotor_angle_state_ != kMissing) {
            engine_->state().at(rotor_angle_state_) = angle_rad;
        }
    }
    // Plant speed, independent of any sensorless substitution. Used to
    // validate estimators against the physical model rather than against the
    // feedback they produce.
    [[nodiscard]] double plant_speed_rad_s() const noexcept {
        return state_value(speed_state_);
    }
    [[nodiscard]] double plant_position_rad() const noexcept {
        return state_value(rotor_angle_state_);
    }
    [[nodiscard]] const control::ObserverEstimate& observer_estimate()
        const noexcept {
        static const control::ObserverEstimate empty{};
        return observer_ ? observer_->estimate() : empty;
    }
    [[nodiscard]] const control::DcObserverEstimate& dc_observer_estimate()
        const noexcept {
        static const control::DcObserverEstimate empty{};
        return dc_observer_ ? dc_observer_->estimate() : empty;
    }
    [[nodiscard]] const control::InductionMrsEstimate&
    induction_observer_estimate() const noexcept {
        static const control::InductionMrsEstimate empty{};
        return induction_observer_ ? induction_observer_->estimate() : empty;
    }
    [[nodiscard]] const control::SrmFluxEstimate& srm_observer_estimate()
        const noexcept {
        static const control::SrmFluxEstimate empty{};
        return srm_observer_ ? srm_observer_->estimate() : empty;
    }
    [[nodiscard]] const control::SrmInjectionEstimate&
    srm_injection_estimate() const noexcept {
        static const control::SrmInjectionEstimate empty{};
        return srm_injection_observer_ ? srm_injection_observer_->estimate()
                                       : empty;
    }

    [[nodiscard]] const control::SrmPulseCycle& srm_pulse_cycle()
        const noexcept {
        static const control::SrmPulseCycle empty{};
        return srm_pulse_sequencer_ ? srm_pulse_sequencer_->cycle() : empty;
    }

    [[nodiscard]] const control::ObserverEstimate& wfsm_observer_estimate()
        const noexcept {
        static const control::ObserverEstimate empty{};
        return wfsm_observer_ ? wfsm_observer_->estimate() : empty;
    }
    [[nodiscard]] const control::WoundFieldInjectionEstimate&
    wfsm_injection_estimate() const noexcept {
        static const control::WoundFieldInjectionEstimate empty{};
        return wfsm_injection_observer_
                   ? wfsm_injection_observer_->estimate()
                   : empty;
    }
    [[nodiscard]] const control::BldcSensorlessEstimate&
    bldc_observer_estimate() const noexcept {
        static const control::BldcSensorlessEstimate empty{};
        return bldc_observer_ ? bldc_observer_->estimate() : empty;
    }

    [[nodiscard]] FamilyBenchSnapshot snapshot() const {
        FamilyBenchSnapshot result;
        result.family = config_.controller.family;
        result.variant = config_.controller.variant;
        result.mode = controller_.config().mode;
        result.state = state_.state();
        result.enabled = state_.state() == state::State::Enabled ||
                         state_.state() == state::State::Running;
        result.protection_trip = status_.trip;
        result.protection_latched = status_.latched;
        result.family_latched = guard_.latched();
        result.family_fault = guard_.output().fault;
        result.speed_rpm = last_feedback_.speed_rpm;
        result.reference_rpm = controller_.current_speed_reference_rpm();
        result.position_rad = last_feedback_.mechanical_angle_rad;
        result.position_reference_rad =
            controller_.snapshot().position_reference_rad;
        result.current_a = last_feedback_.current_magnitude_a();
        result.bus_voltage_v = last_feedback_.bus_voltage_v;
        result.d_current_a = last_feedback_.d_current_a;
        result.q_current_a = last_feedback_.q_current_a;
        result.field_current_a = last_feedback_.field_current_a;
        result.motor_temperature_c = last_feedback_.motor_temperature_c;
        result.torque_reference_nm = controller_.snapshot().torque_reference_nm;
        result.torque_estimate_nm = controller_.snapshot().torque_estimate_nm;
        result.brake_power_w = output_value(brake_power_output_);
        result.valid = controller_.snapshot().valid;
        result.saturated = controller_.snapshot().saturated;
        return result;
    }

    [[nodiscard]] const control::MotorController& controller() const noexcept {
        return controller_;
    }
    [[nodiscard]] const state::StateMachine& state_machine() const noexcept {
        return state_;
    }
    [[nodiscard]] const state::CommandArbiter& commands() const noexcept {
        return commands_;
    }
    bool apply_thresholds(const protection::ProtectionThresholds& thresholds) {
        return supervisor_.apply_thresholds(thresholds);
    }
    [[nodiscard]] const protection::ProtectionThresholds& thresholds()
        const noexcept {
        return supervisor_.thresholds();
    }
    bool apply_controller_config(control::ControllerConfig config) {
        return controller_.apply_config(std::move(config));
    }
    void apply_guard_config(protection::FamilyGuardConfig config) {
        guard_.apply_config(config);
    }

    [[nodiscard]] const protection::ProtectionOutput& protection() const noexcept {
        return status_;
    }
    [[nodiscard]] const protection::FamilyGuard& family_guard() const noexcept {
        return guard_;
    }
    [[nodiscard]] const diagnostics::EventLog& events() const noexcept {
        return events_;
    }
    [[nodiscard]] const diagnostics::AlarmManager& alarms() const noexcept {
        return alarms_;
    }
    [[nodiscard]] diagnostics::AlarmManager& alarms() noexcept {
        return alarms_;
    }
    [[nodiscard]] const control::FamilyFeedback& feedback() const noexcept {
        return last_feedback_;
    }
    [[nodiscard]] const control::DriveOutput& drive_output() const noexcept {
        return controller_.output();
    }
    [[nodiscard]] sim::TimeNs time_ns() const noexcept {
        return engine_->time_ns();
    }
    [[nodiscard]] bool write_enabled() const noexcept { return stage_enabled_; }
    [[nodiscard]] const sim::Inputs& raw_inputs() const noexcept {
        return engine_->inputs();
    }
    [[nodiscard]] const sim::State& raw_state() const noexcept {
        return engine_->state();
    }
    [[nodiscard]] const sim::Outputs& raw_outputs() const noexcept {
        return engine_->outputs();
    }

private:
    static constexpr std::size_t kMissing = static_cast<std::size_t>(-1);

    enum InputPort {
        LoadTorque,
        Duty,
        Modulation,
        Angle,
        StageEnable,
        SourceEnable,
        BrakeEnable,
        RegenAllowed,
        BleedEnable,
        FieldVoltage,
        SynchronousSpeed,
        StatorFrequency,
        RotorDVoltage,
        RotorQVoltage,
        ConverterDuty,
        PhaseDutyBase,
        PortCount = PhaseDutyBase + 8
    };

    static std::size_t find_port(const sim::ModelSchema& schema,
                                 const std::string& name) {
        for (std::size_t i = 0; i < schema.inputs.size(); ++i) {
            if (schema.inputs[i].name == name) return i;
        }
        return kMissing;
    }

    static std::size_t find_state(const sim::ModelSchema& schema,
                                  const std::string& name) {
        for (std::size_t i = 0; i < schema.states.size(); ++i) {
            if (schema.states[i].name == name) return i;
        }
        return kMissing;
    }

    static std::size_t find_output(const sim::ModelSchema& schema,
                                   const std::string& name) {
        for (std::size_t i = 0; i < schema.outputs.size(); ++i) {
            if (schema.outputs[i].name == name) return i;
        }
        return kMissing;
    }

    [[nodiscard]] std::size_t port(InputPort item) const {
        if (item >= PortCount) {
            throw std::invalid_argument("invalid bench input port");
        }
        const std::size_t index = input_ports_[item];
        if (index == kMissing) {
            throw std::logic_error("bench input port is not mapped");
        }
        return index;
    }

    void build_drive() {
        const control::MotorFamily family = config_.controller.family;
        switch (family) {
            case control::MotorFamily::Dc: {
                power::DcDriveConfig config;
                config.motor = config_.motor;
                config.source = source();
                config.link = link();
                config.bridge.mode = power::BridgeMode::Averaged;
                config.bridge.modulation = power::BridgeModulation::Unipolar;
                config.bridge.switch_device = power::reference_ideal_switch();
                config.bridge.diode_device = power::reference_ideal_switch();
                config.overcurrent_threshold = config_.overcurrent_threshold_a;
                config.has_braking = config_.braking_available;
                config.braking = config_.braking;
                config.simulation_step_s =
                    static_cast<double>(config_.simulation_step_ns) * 1.0e-9;
                drive_ = std::make_shared<power::DcMotorDriveModel>(config);
                break;
            }
            case control::MotorFamily::Pmsm:
            case control::MotorFamily::Induction:
            case control::MotorFamily::Synchronous: {
                power::ThreePhaseDriveConfig config;
                config.motor = config_.motor;
                config.front_end = power::DriveFrontEnd::DcDirect;
                config.dc_source = source();
                config.link = link();
                config.inverter.mode = power::BridgeMode::Averaged;
                // The controller emits a space-vector modulation index whose
                // linear range extends to 2/sqrt(3); the inverter must apply
                // the matching common-mode offset.
                config.inverter.modulation =
                    power::PwmModulation::SpaceVector;
                config.inverter.switch_device =
                    power::reference_ideal_switch();
                config.inverter.diode_device = power::reference_ideal_switch();
                config.motor_pole_pairs = config_.controller.pole_pairs;
                config.overcurrent_threshold = config_.overcurrent_threshold_a;
                config.has_braking = config_.braking_available;
                config.braking = config_.braking;
                config.simulation_step_s =
                    static_cast<double>(config_.simulation_step_ns) * 1.0e-9;
                drive_ =
                    std::make_shared<power::ThreePhaseDriveModel>(config);
                break;
            }
            case control::MotorFamily::Bldc:
            case control::MotorFamily::Stepper:
            case control::MotorFamily::Srm: {
                power::MultiPhaseDriveConfig config;
                config.motor = config_.motor;
                config.source = source();
                config.link = link();
                config.bridge.phase_count = config_.controller.phase_count;
                config.bridge.full_bridge = family !=
                                            control::MotorFamily::Srm;
                config.bridge.mode = power::BridgeMode::Averaged;
                config.bridge.modulation = power::BridgeModulation::Unipolar;
                config.bridge.switch_device =
                    power::reference_ideal_switch();
                config.bridge.diode_device = power::reference_ideal_switch();
                config.overcurrent_threshold = config_.overcurrent_threshold_a;
                config.has_braking = config_.braking_available;
                config.braking = config_.braking;
                config.simulation_step_s =
                    static_cast<double>(config_.simulation_step_ns) * 1.0e-9;
                drive_ =
                    std::make_shared<power::MultiPhaseDriveModel>(config);
                break;
            }
        }
        schema_ = drive_->schema();
    }

    [[nodiscard]] power::DcSourceParameters source() const {
        power::DcSourceParameters result;
        result.open_circuit_voltage = config_.source_voltage_v;
        result.series_resistance = config_.source_resistance_ohm;
        result.current_limit = config_.source_current_limit_a;
        result.foldback_resistance = 0.5;
        return result;
    }

    [[nodiscard]] power::DcLinkParameters link() const {
        power::DcLinkParameters result;
        result.cell_capacitance = config_.link_capacitance_f;
        result.cell_esr = config_.link_esr_ohm;
        result.series_cells = 1;
        result.parallel_cells = 1;
        result.bleed_resistance = config_.link_bleed_resistance_ohm;
        result.initial_voltage = config_.initial_bus_voltage_v;
        result.overvoltage_threshold =
            config_.thresholds.overvoltage_v * 1.2;
        result.undervoltage_threshold = 10.0;
        return result;
    }

    void bind_ports() {
        input_ports_.fill(kMissing);
        input_ports_[LoadTorque] = find_port(schema_, "external_load_torque");
        input_ports_[Duty] = find_port(schema_, "duty");
        input_ports_[Modulation] = find_port(schema_, "modulation_index");
        input_ports_[Angle] = find_port(schema_, "electrical_angle");
        input_ports_[StageEnable] = find_port(schema_, "stage_enable");
        input_ports_[SourceEnable] = find_port(schema_, "source_enable");
        input_ports_[BrakeEnable] = find_port(schema_, "brake_enable");
        input_ports_[RegenAllowed] = find_port(schema_, "regen_allowed");
        input_ports_[BleedEnable] = find_port(schema_, "bleed_enable");
        input_ports_[FieldVoltage] = find_port(schema_, "field_voltage");
        input_ports_[SynchronousSpeed] =
            find_port(schema_, "synchronous_speed");
        input_ports_[StatorFrequency] =
            find_port(schema_, "stator_frequency");
        input_ports_[RotorDVoltage] = find_port(schema_, "rotor_d_voltage");
        input_ports_[RotorQVoltage] = find_port(schema_, "rotor_q_voltage");
        input_ports_[ConverterDuty] = find_port(schema_, "converter_duty");
        for (std::uint8_t k = 0; k < 8; ++k) {
            input_ports_[static_cast<InputPort>(PhaseDutyBase + k)] =
                find_port(schema_, "phase_" + std::to_string(k + 1) + "_duty");
        }

        bus_state_ = find_state(schema_, "bus_voltage");
        speed_state_ = find_state(schema_, "rotor_speed");
        rotor_angle_state_ = find_state(schema_, "rotor_angle");
        stator_angle_state_ = find_state(schema_, "stator_angle");
        field_current_state_ = find_state(schema_, "field_current");
        field_current_output_ = find_output(schema_, "motor_field_current");
        winding_temperature_state_ =
            find_state(schema_, "winding_temperature");
        if (winding_temperature_state_ == kMissing) {
            winding_temperature_state_ =
                find_state(schema_, "stator_temperature");
        }
        frame_temperature_state_ = find_state(schema_, "frame_temperature");
        for (std::uint8_t k = 0; k < 8; ++k) {
            phase_current_states_[k] = find_state(
                schema_, "phase_" + std::string(1, static_cast<char>('a' + k)) +
                             "_current");
            if (phase_current_states_[k] == kMissing) {
                phase_current_states_[k] = find_state(
                    schema_, "phase_" + std::to_string(k + 1) + "_current");
            }
        }
        d_current_state_ = find_state(schema_, "d_current");
        q_current_state_ = find_state(schema_, "q_current");
        stator_d_current_output_ =
            find_output(schema_, "motor_stator_d_current");
        stator_q_current_output_ =
            find_output(schema_, "motor_stator_q_current");
        armature_current_state_ = find_state(schema_, "armature_current");
        brake_power_output_ = find_output(schema_, "brake_power");
        for (std::size_t k = 0; k < phase_voltage_outputs_.size(); ++k) {
            phase_voltage_outputs_[k] = find_output(
                schema_, "phase_" +
                             std::string(1, static_cast<char>('a' + k)) +
                             "_voltage");
            bldc_terminal_outputs_[k] = find_output(
                schema_, "motor_phase_" +
                             std::string(1, static_cast<char>('a' + k)) +
                             "_terminal_voltage");
        }
        if (speed_state_ == kMissing ||
            bus_state_ == kMissing) {
            throw std::logic_error(
                "drive schema lacks speed or bus state");
        }
    }

    void submit(state::CommandType type, double reference_rpm) {
        state::Command command;
        command.type = type;
        command.source = state::CommandSource::Local;
        command.authorized = true;
        command.sequence = ++command_sequence_;
        command.timestamp_ns = engine_->time_ns();
        command.reference_rpm = reference_rpm;
        command.reference_valid = std::isfinite(reference_rpm);
        (void)commands_.submit(command, engine_->time_ns());
    }

    void set_neutral_inputs() {
        if (port_if_valid(Duty) != kMissing) {
            // The DC H-bridge is unipolar in signed-duty terms: 0.5 is zero
            // voltage. Writing 0.0 would command full reverse.
            engine_->set_input(port(Duty), 0.5);
        }
        if (port_if_valid(Modulation) != kMissing) {
            engine_->set_input(port(Modulation), 0.0);
            engine_->set_input(port(Angle), 0.0);
        }
        for (std::uint8_t k = 0; k < config_.controller.phase_count; ++k) {
            if (port_if_valid(static_cast<InputPort>(PhaseDutyBase + k)) !=
                kMissing) {
                engine_->set_input(
                    static_cast<std::size_t>(input_ports_
                        [static_cast<InputPort>(PhaseDutyBase + k)]),
                    0.5);
            }
        }
        if (port_if_valid(FieldVoltage) != kMissing) {
            engine_->set_input(port(FieldVoltage), 0.0);
        }
    }

    [[nodiscard]] std::size_t port_if_valid(InputPort item) const {
        return input_ports_[item];
    }

    void update_braking(const control::DriveOutput& output) {
        const double omega =
            control::rpm_to_rad_s(last_feedback_.speed_rpm);
        const double torque =
            controller_.snapshot().torque_estimate_nm != 0.0
                ? controller_.snapshot().torque_estimate_nm
                : output.torque_reference_nm;
        const bool braking = omega != 0.0 && torque * omega < 0.0;
        const bool bus_over =
            last_feedback_.bus_voltage_v >
            config_.thresholds.overvoltage_v * 0.95;
        const bool dynamic_available =
            config_.braking_available &&
            (config_.braking.mode == power::BrakeMode::Chopper ||
             config_.braking.mode == power::BrakeMode::DynamicResistor);
        const motion::BrakingOptions options{
            config_.absorber_available, dynamic_available,
            config_.regenerative_requested};
        const motion::BrakingActuation actuation =
            braking_coordinator_.decide(braking, bus_over, options);
        if (input_ports_[BrakeEnable] != kMissing) {
            engine_->set_input(
                port(BrakeEnable),
                (config_.braking_available && actuation.enable_brake) ? 1.0
                                                                      : 0.0);
        }
        if (input_ports_[RegenAllowed] != kMissing) {
            engine_->set_input(
                port(RegenAllowed),
                (config_.braking_available || bus_over)
                    ? (actuation.allow_regeneration ? 1.0 : 0.0)
                    : 1.0);
        }
    }

    void write_drive_output(const control::DriveOutput& output,
                            bool enabled) {
        const control::MotorFamily family = config_.controller.family;
        engine_->set_input(port(StageEnable), enabled ? 1.0 : 0.0);
        if (family == control::MotorFamily::Dc) {
            engine_->set_input(port(Duty),
                               enabled ? 0.5 + 0.5 * output.duty : 0.5);
            if (input_ports_[FieldVoltage] != kMissing) {
                engine_->set_input(port(FieldVoltage),
                                   enabled ? output.field_voltage_v : 0.0);
            }
            stage_enabled_ = enabled;
            return;
        }
        if (output.voltage_mode) {
            engine_->set_input(port(Modulation),
                               enabled ? output.modulation_index : 0.0);
            engine_->set_input(port(Angle), output.electrical_angle_rad);
            if (input_ports_[FieldVoltage] != kMissing) {
                engine_->set_input(port(FieldVoltage),
                                   enabled ? output.field_voltage_v : 0.0);
            }
            if (input_ports_[SynchronousSpeed] != kMissing) {
                engine_->set_input(port(SynchronousSpeed),
                                   output.synchronous_speed_rad_s);
            }
            if (input_ports_[StatorFrequency] != kMissing) {
                engine_->set_input(port(StatorFrequency),
                                   output.stator_frequency_rad_s);
            }
            if (input_ports_[RotorDVoltage] != kMissing) {
                engine_->set_input(port(RotorDVoltage),
                                   output.rotor_d_voltage_v);
                engine_->set_input(port(RotorQVoltage),
                                   output.rotor_q_voltage_v);
            }
        } else {
            for (std::uint8_t k = 0; k < output.phase_count &&
                                    k < output.phase_duty.size();
                 ++k) {
                const InputPort item =
                    static_cast<InputPort>(PhaseDutyBase + k);
                if (input_ports_[item] != kMissing) {
                    const double neutral =
                        config_.controller.family == control::MotorFamily::Srm
                            ? 0.0
                            : 0.5;
                    engine_->set_input(static_cast<std::size_t>(
                                           input_ports_[item]),
                                       enabled ? output.phase_duty[k] : neutral);
                }
            }
        }
        stage_enabled_ = enabled;
    }

    [[nodiscard]] double state_value(std::size_t index,
                                     double fallback = 0.0) const {
        if (index == kMissing) return fallback;
        return engine_->state().at(index);
    }

    [[nodiscard]] double output_value(std::size_t index,
                                      double fallback = 0.0) const {
        if (index == kMissing) return fallback;
        return engine_->outputs().at(index);
    }

    // Hand-over state machine between the probing estimator and the flux
    // observer. It runs before the feedback substitution so a switch or a
    // reversion re-seats the active estimate in the same control step.
    void update_srm_handover(double dt_s) {
        if (!srm_startup_ || !srm_observer_) return;
        if (srm_grace_remaining_s_ > 0.0) {
            srm_grace_remaining_s_ -= dt_s;
        }
        const double pitch =
            controlcore::motors::kTwoPi /
            static_cast<double>(config_.controller.rotor_teeth);
        const control::SrmFluxEstimate& estimate = srm_observer_->estimate();
        const bool flux_valid = estimate.position_valid;
        if (flux_valid) {
            srm_last_flux_position_rad_ = estimate.position_rad;
            srm_last_flux_speed_rad_s_ = estimate.speed_rad_s;
            srm_last_flux_valid_ = true;
        }
        const bool angle_coherent =
            flux_valid && srm_startup_output_.position_valid &&
            std::abs(std::remainder(
                estimate.position_rad - srm_startup_output_.position_rad,
                pitch)) <= config_.srm_startup_handover_angle_coherence_rad;
        const bool speed_coherent =
            flux_valid && srm_startup_speed_valid_ &&
            estimate.speed_rad_s * srm_startup_speed_rad_s_ > 0.0 &&
            std::abs(estimate.speed_rad_s - srm_startup_speed_rad_s_) <=
                config_.srm_startup_handover_speed_coherence_fraction *
                        std::abs(srm_startup_speed_rad_s_) +
                    config_.srm_startup_handover_speed_coherence_margin_rad_s;
        if (angle_coherent && speed_coherent) {
            srm_flux_gap_s_ = 0.0;
            srm_flux_coherent_time_s_ += dt_s;
        } else {
            srm_flux_gap_s_ += dt_s;
            if (srm_flux_gap_s_ > config_.srm_startup_flux_gap_tolerance_s) {
                srm_flux_coherent_time_s_ = 0.0;
            }
        }
        if (!srm_startup_done_ && sensorless_active() &&
            srm_startup_running_ && srm_startup_speed_valid_ &&
            std::abs(srm_startup_speed_rad_s_) >=
                config_.srm_startup_handover_speed_rad_s &&
            srm_flux_coherent_time_s_ >=
                config_.srm_startup_handover_dwell_s) {
            double position =
                std::fmod(srm_startup_output_.position_rad, pitch);
            if (position < 0.0) position += pitch;
            srm_observer_->synchronize(position, srm_startup_speed_rad_s_);
            srm_last_flux_position_rad_ = position;
            srm_last_flux_speed_rad_s_ = srm_startup_speed_rad_s_;
            srm_last_flux_valid_ = true;
            srm_startup_done_ = true;
            srm_handover_elapsed_s_ = 0.0;
            srm_flux_invalid_after_handover_s_ = 0.0;
            srm_flux_gap_s_ = 0.0;
            srm_grace_remaining_s_ = config_.srm_startup_grace_time_s;
        }
        if (srm_startup_done_) {
            srm_handover_elapsed_s_ += dt_s;
            if (flux_valid) {
                srm_flux_invalid_after_handover_s_ = 0.0;
            } else {
                srm_flux_invalid_after_handover_s_ += dt_s;
            }
            if (srm_handover_elapsed_s_ >=
                    config_.srm_startup_minimum_handover_time_s &&
                srm_flux_invalid_after_handover_s_ >
                    config_.srm_startup_reversion_time_s) {
                srm_startup_done_ = false;
                srm_handover_elapsed_s_ = 0.0;
                srm_flux_invalid_after_handover_s_ = 0.0;
                srm_flux_coherent_time_s_ = 0.0;
                srm_flux_gap_s_ = 0.0;
                srm_grace_remaining_s_ = config_.srm_startup_grace_time_s;
                srm_startup_running_ = true;
            }
        }
    }

    control::FamilyFeedback read_feedback(double dt_s) {
        control::FamilyFeedback feedback;
        // Losing the encoder removes both the speed and the position/angle
        // information. The plant keeps running, but no angle may be reported
        // as valid from a signal that is no longer available.
        const bool encoder_valid = !bench_encoder_loss_;
        feedback.speed_rpm = control::rad_s_to_rpm(
            state_value(speed_state_));
        feedback.speed_valid = encoder_valid;
        feedback.bus_voltage_v = bench_bus_override_
                                     ? bench_bus_voltage_
                                     : state_value(bus_state_, 24.0);
        feedback.bus_valid = true;
        feedback.motor_temperature_c = bench_motor_temperature_override_
                                           ? bench_motor_temperature_c_
                                           : state_value(
                                                 winding_temperature_state_,
                                                 298.15) -
                                                 273.15;
        feedback.motor_temperature_valid = true;
        feedback.power_temperature_c =
            state_value(frame_temperature_state_, 303.15) - 273.15 + 5.0;
        feedback.power_temperature_valid = true;

        const control::MotorFamily family = config_.controller.family;
        const int pole_pairs = config_.controller.pole_pairs;
        if (family == control::MotorFamily::Dc) {
            feedback.phase_count = 1;
            feedback.phase_current_a[0] =
                state_value(armature_current_state_);
            feedback.field_current_a = state_value(field_current_state_);
            feedback.field_valid = field_current_state_ != kMissing;
            const double angle = state_value(rotor_angle_state_);
            feedback.mechanical_angle_rad = angle;
            feedback.mechanical_angle_valid = encoder_valid;
            feedback.electrical_angle_rad = angle;
            feedback.electrical_angle_valid = encoder_valid;
            if (dc_observer_) {
                const control::DriveOutput& applied = controller_.output();
                double voltage = 0.0;
                if (stage_enabled_ && feedback.bus_valid) {
                    voltage = applied.duty * feedback.bus_voltage_v;
                }
                const double current = feedback.phase_current_a[0];
                const bool measurement_valid =
                    feedback.bus_valid && std::isfinite(voltage) &&
                    std::isfinite(current);
                (void)dc_observer_->update(voltage, current, dt_s,
                                           measurement_valid);
            }
            if (bench_encoder_loss_ && sensorless_authorized_ &&
                dc_observer_) {
                const control::DcObserverEstimate& estimate =
                    dc_observer_->estimate();
                if (estimate.speed_valid) {
                    feedback.speed_rpm =
                        control::rad_s_to_rpm(estimate.speed_rad_s);
                    feedback.speed_valid = true;
                } else {
                    sensorless_authorized_ = false;
                }
            }
            return feedback;
        }

        const double rotor_angle = state_value(rotor_angle_state_);
        const double stator_angle = state_value(stator_angle_state_);
        if (family == control::MotorFamily::Pmsm ||
            family == control::MotorFamily::Bldc) {
            feedback.mechanical_angle_rad = rotor_angle;
            feedback.mechanical_angle_valid = encoder_valid;
            feedback.electrical_angle_rad =
                static_cast<double>(pole_pairs) * rotor_angle;
            feedback.electrical_angle_valid = encoder_valid;
        } else if (family == control::MotorFamily::Induction) {
            // The induction model is expressed in the stator frame, so the
            // dq currents are recovered with the stator angle.
            feedback.mechanical_angle_rad = rotor_angle;
            feedback.mechanical_angle_valid = encoder_valid;
            feedback.electrical_angle_rad = stator_angle;
            feedback.electrical_angle_valid = encoder_valid;
        } else if (family == control::MotorFamily::Synchronous) {
            // The synchronous model is rotor-referenced (field on the rotor);
            // field-oriented control needs the rotor electrical angle.
            feedback.mechanical_angle_rad = rotor_angle;
            feedback.mechanical_angle_valid = encoder_valid;
            feedback.electrical_angle_rad =
                static_cast<double>(pole_pairs) * rotor_angle;
            feedback.electrical_angle_valid = encoder_valid;
        } else {
            feedback.mechanical_angle_rad = rotor_angle;
            feedback.mechanical_angle_valid = encoder_valid;
            feedback.electrical_angle_rad =
                static_cast<double>(config_.controller.rotor_teeth) *
                rotor_angle;
            feedback.electrical_angle_valid = encoder_valid;
        }

        if (family == control::MotorFamily::Pmsm) {
            feedback.d_current_a = state_value(d_current_state_);
            feedback.q_current_a = state_value(q_current_state_);
            feedback.dq_valid = d_current_state_ != kMissing &&
                                q_current_state_ != kMissing;
        } else if (family == control::MotorFamily::Induction ||
                   family == control::MotorFamily::Synchronous) {
            feedback.d_current_a = output_value(stator_d_current_output_);
            feedback.q_current_a = output_value(stator_q_current_output_);
            feedback.dq_valid =
                stator_d_current_output_ != kMissing;
        }

        if (family == control::MotorFamily::Bldc ||
            family == control::MotorFamily::Stepper ||
            family == control::MotorFamily::Srm) {
            feedback.phase_count = config_.controller.phase_count;
            for (std::uint8_t k = 0; k < feedback.phase_count; ++k) {
                feedback.phase_current_a[k] =
                    state_value(phase_current_states_[k]);
            }
        } else {
            // Recover phase currents from dq quantities so the generic
            // protection and family guard see real phase information.
            feedback.phase_count = 3;
            double a = 0.0;
            double b = 0.0;
            double c = 0.0;
            const double angle = feedback.electrical_angle_rad;
            motors::dq_to_abc(feedback.d_current_a, feedback.q_current_a,
                              angle, a, b, c);
            feedback.phase_current_a = {a, b, c};
        }
        if (field_current_state_ != kMissing) {
            feedback.field_current_a = state_value(field_current_state_);
            feedback.field_valid = true;
        } else if (field_current_output_ != kMissing) {
            feedback.field_current_a = output_value(field_current_output_);
            feedback.field_valid = true;
        } else {
            feedback.field_current_a = 0.0;
            feedback.field_valid = false;
        }

        if (bench_phase_loss_ >= 0 &&
            bench_phase_loss_ < feedback.phase_count) {
            feedback.phase_current_a[static_cast<std::size_t>(
                bench_phase_loss_)] = 0.0;
        }

        if (bldc_observer_) {
            const control::DriveOutput& applied = controller_.output();
            hal::PhaseVoltageSample sample;
            bool mapped = true;
            for (std::size_t k = 0; k < bldc_terminal_outputs_.size(); ++k) {
                if (bldc_terminal_outputs_[k] == kMissing) {
                    mapped = false;
                    sample.voltage[k] = 0.0;
                } else {
                    sample.voltage[k] =
                        output_value(bldc_terminal_outputs_[k]);
                }
            }
            sample.valid = mapped && stage_enabled_ && feedback.bus_valid;
            const double wrapped =
                motors::wrap_angle(applied.electrical_angle_rad);
            const int sector =
                static_cast<int>(wrapped / (motors::kPi / 3.0)) % 6;
            (void)bldc_observer_->update(sample, dt_s, sector);
        }

        // The observer runs continuously from the applied voltage and the
        // measured phase currents. It never reads the plant angle or speed.
        if (observer_) {
            const control::DriveOutput& applied = controller_.output();
            double alpha_voltage = 0.0;
            double beta_voltage = 0.0;
            // With the power stage disabled the plant sees zero volts, not
            // the last commanded vector still held by the controller.
            if (stage_enabled_ && applied.voltage_mode && feedback.bus_valid) {
                const double magnitude =
                    0.5 * feedback.bus_voltage_v * applied.modulation_index;
                alpha_voltage = magnitude * std::cos(applied.electrical_angle_rad);
                beta_voltage = magnitude * std::sin(applied.electrical_angle_rad);
            }
            double alpha_current = 0.0;
            double beta_current = 0.0;
            const bool current_ok = feedback.phase_count >= 3;
            if (current_ok) {
                control::abc_to_alpha_beta(
                    feedback.phase_current_a[0],
                    feedback.phase_current_a[1],
                    feedback.phase_current_a[2], alpha_current, beta_current);
            }
            const bool measurement_valid =
                feedback.bus_valid && current_ok &&
                std::isfinite(alpha_voltage) && std::isfinite(beta_voltage) &&
                std::isfinite(alpha_current) && std::isfinite(beta_current);
            (void)observer_->update(alpha_voltage, beta_voltage, alpha_current,
                                    beta_current, dt_s, measurement_valid);
        }

        if (srm_observer_) {
            const control::DriveOutput& applied = last_applied_output_;
            std::array<double, 8> currents{};
            std::array<double, 8> voltages{};
            std::array<bool, 8> active{};
            for (std::uint8_t k = 0; k < feedback.phase_count && k < 8; ++k) {
                currents[k] = feedback.phase_current_a[k];
                active[k] = applied.phase_duty[k] > 0.5 && stage_enabled_;
                voltages[k] =
                    active[k] ? feedback.bus_voltage_v : 0.0;
            }
            (void)srm_observer_->update(currents, voltages, active, dt_s,
                                        feedback.bus_valid &&
                                            !srm_pulse_active_);
        }

        if (wfsm_observer_) {
            const control::DriveOutput& applied = controller_.output();
            double alpha_voltage = 0.0;
            double beta_voltage = 0.0;
            // Prefer the averaged phase voltages actually applied by the
            // inverter. The commanded vector omits the modulator offset and
            // leaves a speed-dependent error in the reconstructed EMF, which
            // biased the PLL speed at low speed.
            const bool phase_voltage_available =
                phase_voltage_outputs_[0] != kMissing &&
                phase_voltage_outputs_[1] != kMissing &&
                phase_voltage_outputs_[2] != kMissing;
            if (stage_enabled_ && feedback.bus_valid && phase_voltage_available) {
                control::abc_to_alpha_beta(
                    output_value(phase_voltage_outputs_[0]),
                    output_value(phase_voltage_outputs_[1]),
                    output_value(phase_voltage_outputs_[2]), alpha_voltage,
                    beta_voltage);
            } else if (stage_enabled_ && applied.voltage_mode &&
                       feedback.bus_valid) {
                const double magnitude =
                    0.5 * feedback.bus_voltage_v * applied.modulation_index;
                alpha_voltage = magnitude * std::cos(applied.electrical_angle_rad);
                beta_voltage = magnitude * std::sin(applied.electrical_angle_rad);
            }
            double alpha_current = 0.0;
            double beta_current = 0.0;
            const bool current_ok = feedback.phase_count >= 3;
            if (current_ok) {
                control::abc_to_alpha_beta(
                    feedback.phase_current_a[0],
                    feedback.phase_current_a[1],
                    feedback.phase_current_a[2], alpha_current, beta_current);
            }
            const bool measurement_valid =
                feedback.bus_valid && current_ok &&
                std::isfinite(alpha_voltage) && std::isfinite(beta_voltage) &&
                std::isfinite(alpha_current) && std::isfinite(beta_current) &&
                std::isfinite(feedback.field_current_a);
            (void)wfsm_observer_->update(
                alpha_voltage, beta_voltage, alpha_current, beta_current,
                feedback.field_current_a, dt_s, measurement_valid);
            if (wfsm_injection_observer_) {
                const double field_voltage =
                    stage_enabled_ ? applied.field_voltage_v : 0.0;
                (void)wfsm_injection_observer_->update(
                    alpha_current, beta_current, feedback.field_current_a,
                    field_voltage, dt_s, measurement_valid);
            }
        }

        if (induction_observer_) {
            const control::DriveOutput& applied = controller_.output();
            double alpha_voltage = 0.0;
            double beta_voltage = 0.0;
            // Use the fundamental-period average of the phase voltages that
            // the inverter applies to the motor terminals. The instantaneous
            // PWM waveform is not resolvable at the control period, and the
            // commanded vector omits the modulator common-mode offset, so the
            // voltage model would integrate a non-physical voltage.
            const bool phase_voltage_available =
                phase_voltage_outputs_[0] != kMissing &&
                phase_voltage_outputs_[1] != kMissing &&
                phase_voltage_outputs_[2] != kMissing;
            if (stage_enabled_ && feedback.bus_valid && phase_voltage_available) {
                control::abc_to_alpha_beta(
                    output_value(phase_voltage_outputs_[0]),
                    output_value(phase_voltage_outputs_[1]),
                    output_value(phase_voltage_outputs_[2]), alpha_voltage,
                    beta_voltage);
            }
            double alpha_current = 0.0;
            double beta_current = 0.0;
            const bool current_ok = feedback.phase_count >= 3;
            if (current_ok) {
                control::abc_to_alpha_beta(
                    feedback.phase_current_a[0],
                    feedback.phase_current_a[1],
                    feedback.phase_current_a[2], alpha_current, beta_current);
            }
            const bool measurement_valid =
                feedback.bus_valid && current_ok &&
                std::isfinite(alpha_voltage) && std::isfinite(beta_voltage) &&
                std::isfinite(alpha_current) && std::isfinite(beta_current);
            (void)induction_observer_->update(
                alpha_voltage, beta_voltage, alpha_current, beta_current,
                applied.synchronous_speed_rad_s, dt_s, measurement_valid);
        }

        if (bench_encoder_loss_ && sensorless_authorized_) {
            if (observer_) {
                const control::ObserverEstimate& estimate =
                    observer_->estimate();
                if (estimate.position_valid && estimate.speed_valid) {
                    const double pole_pairs =
                        static_cast<double>(config_.controller.pole_pairs);
                    feedback.electrical_angle_rad = estimate.position_rad;
                    feedback.electrical_angle_valid = true;
                    feedback.mechanical_angle_rad =
                        estimate.position_rad / pole_pairs;
                    feedback.mechanical_angle_valid = true;
                    feedback.speed_rpm = control::rad_s_to_rpm(
                        estimate.speed_rad_s / pole_pairs);
                    feedback.speed_valid = true;
                    // Force the dq currents to be reconstructed from the
                    // phase currents with the estimated angle.
                    feedback.dq_valid = false;
                } else {
                    sensorless_authorized_ = false;
                }
            } else if (srm_observer_ || srm_injection_observer_) {
                // While the start sequencer is in charge, only its own
                // validated evidence may drive the commutation angle or the
                // reported speed. Once it hands over, the flux observer takes
                // precedence.
                const bool starting = srm_startup_running_ ||
                                      srm_startup_fault_ !=
                                          control::SrmStartupFault::None;
                const bool flux_valid =
                    !starting && srm_observer_ &&
                    srm_observer_->estimate().position_valid;
                const bool injection_valid =
                    srm_injection_observer_ &&
                    srm_injection_observer_->estimate().position_valid;
                // During the first measurement cycle the sequencer has not
                // produced its own angle yet; the injection estimate that
                // authorized the sensorless operation is still fresh and
                // valid and is used for that interval only.
                // After the hand-over a chopping gap can make the flux
                // observer momentarily unobservable. The last valid flux
                // state is held only within the bounded reversion window.
                const bool flux_hold =
                    !starting && !flux_valid && srm_startup_done_ &&
                    srm_last_flux_valid_ &&
                    srm_flux_invalid_after_handover_s_ <=
                        config_.srm_startup_reversion_time_s;
                const bool start_bridge =
                    starting && !srm_startup_output_.position_valid &&
                    srm_last_flux_valid_;
                const bool start_valid =
                    starting &&
                    (srm_startup_output_.position_valid || start_bridge ||
                     (srm_startup_output_.fault ==
                          control::SrmStartupFault::None &&
                      injection_valid));
                if (starting ? start_valid
                             : (flux_valid || flux_hold || injection_valid)) {
                    // The flux observer needs the excitation of normal
                    // commutation; the injection estimate covers standstill.
                    // The flux estimate wins as soon as it is valid, so the
                    // hand-over is one-directional.
                    double position =
                        flux_valid
                            ? srm_observer_->estimate().position_rad
                            : (flux_hold
                                   ? srm_last_flux_position_rad_
                                   : srm_injection_observer_->estimate()
                                         .position_rad);
                    double speed =
                        flux_valid
                            ? srm_observer_->estimate().speed_rad_s
                            : (flux_hold
                                   ? srm_last_flux_speed_rad_s_
                                   : srm_injection_observer_->estimate()
                                         .speed_rad_s);
                    if (starting) {
                        // Low-speed probing is the only reliable source:
                        // the angle is the latency-compensated estimate and
                        // the speed is zero until two accepted measurements
                        // support it. A stale or rejected estimate never
                        // enables motion.
                        position =
                            srm_startup_output_.position_valid
                                ? srm_startup_output_.position_rad
                                : (start_bridge
                                       ? srm_last_flux_position_rad_
                                       : srm_injection_observer_->estimate()
                                             .position_rad);
                        speed = srm_startup_output_.speed_valid
                                    ? srm_startup_output_.speed_rad_s
                                    : 0.0;
                        feedback.dq_valid = false;
                    }
                    feedback.mechanical_angle_rad = position;
                    feedback.mechanical_angle_valid = true;
                    feedback.electrical_angle_rad =
                        static_cast<double>(
                            config_.controller.rotor_teeth) *
                        position;
                    feedback.electrical_angle_valid = true;
                    feedback.speed_rpm = control::rad_s_to_rpm(speed);
                    feedback.speed_valid = true;
                } else {
                    sensorless_authorized_ = false;
                }
            } else if (wfsm_observer_) {
                const control::ObserverEstimate& estimate =
                    wfsm_observer_->estimate();
                if (estimate.position_valid && estimate.speed_valid) {
                    const double pole_pairs =
                        static_cast<double>(config_.controller.pole_pairs);
                    feedback.electrical_angle_rad = estimate.position_rad;
                    feedback.electrical_angle_valid = true;
                    feedback.mechanical_angle_rad =
                        estimate.position_rad / pole_pairs;
                    feedback.mechanical_angle_valid = true;
                    feedback.speed_rpm = control::rad_s_to_rpm(
                        estimate.speed_rad_s / pole_pairs);
                    feedback.speed_valid = true;
                    feedback.dq_valid = false;
                } else if (wfsm_injection_observer_ &&
                           wfsm_injection_observer_->estimate()
                               .position_valid) {
                    const double pole_pairs =
                        static_cast<double>(config_.controller.pole_pairs);
                    const auto& injection =
                        wfsm_injection_observer_->estimate();
                    feedback.electrical_angle_rad = injection.position_rad;
                    feedback.electrical_angle_valid = true;
                    feedback.mechanical_angle_rad =
                        injection.position_rad / pole_pairs;
                    feedback.mechanical_angle_valid = true;
                    feedback.speed_rpm = control::rad_s_to_rpm(
                        injection.speed_rad_s / pole_pairs);
                    feedback.speed_valid = true;
                    feedback.dq_valid = false;
                } else {
                    sensorless_authorized_ = false;
                }
            } else if (bldc_observer_) {
                const control::BldcSensorlessEstimate& estimate =
                    bldc_observer_->estimate();
                if (estimate.valid) {
                    const double pole_pairs =
                        static_cast<double>(config_.controller.pole_pairs);
                    feedback.electrical_angle_rad =
                        estimate.electrical_angle_rad;
                    feedback.electrical_angle_valid = true;
                    feedback.mechanical_angle_rad =
                        estimate.electrical_angle_rad / pole_pairs;
                    feedback.mechanical_angle_valid = true;
                    feedback.speed_rpm = control::rad_s_to_rpm(
                        estimate.mechanical_speed_rad_s);
                    feedback.speed_valid = true;
                } else {
                    sensorless_authorized_ = false;
                }
            } else if (induction_observer_) {
                const control::InductionMrsEstimate& estimate =
                    induction_observer_->estimate();
                if (estimate.speed_valid) {
                    feedback.speed_rpm =
                        control::rad_s_to_rpm(estimate.speed_rad_s);
                    feedback.speed_valid = true;
                } else {
                    sensorless_authorized_ = false;
                }
            }
        }
        return feedback;
    }

    void control_step(sim::SimulationEngine& engine) {
        const sim::TimeNs now_ns = engine.time_ns();
        // The first callback has no previous sample; use the declared control
        // period instead of a hard-coded 1 ms, which is wrong for 50 us
        // stepper/SRM benches. Afterwards use the actual elapsed time.
        double dt_s = static_cast<double>(config_.control_period_ns) * 1.0e-9;
        if (control_initialized_ && now_ns > last_control_ns_) {
            dt_s = static_cast<double>(now_ns - last_control_ns_) * 1.0e-9;
        }
        last_control_ns_ = now_ns;
        control_initialized_ = true;
        if (bench_rotor_locked_) {
            // Virtual-bench mechanical jam: the shaft is held, a physical
            // constraint that no motor torque can overcome. It is a plant
            // condition, never a controller input.
            if (speed_state_ != kMissing) {
                engine.state()[speed_state_] = 0.0;
            }
            if (rotor_angle_state_ != kMissing) {
                engine.state()[rotor_angle_state_] = locked_rotor_angle_;
            }
        }
        update_srm_handover(dt_s);
        const control::FamilyFeedback feedback = read_feedback(dt_s);
        last_feedback_ = feedback;

        protection::SupervisionInputs inputs;
        inputs.now_ns = now_ns;
        inputs.current_valid = true;
        inputs.current_a = feedback.current_magnitude_a();
        inputs.bus_valid = feedback.bus_valid;
        inputs.bus_voltage_v = feedback.bus_voltage_v;
        inputs.motor_temperature_valid = feedback.motor_temperature_valid;
        inputs.motor_temperature_c = feedback.motor_temperature_c;
        inputs.power_temperature_valid = feedback.power_temperature_valid;
        inputs.power_temperature_c = feedback.power_temperature_c;
        inputs.speed_valid = feedback.speed_valid;
        inputs.speed_rpm = feedback.speed_rpm;
        inputs.encoder_error = bench_encoder_loss_ && !sensorless_active();
        // Torque mode has no speed profile to compare against; acceleration
        // is the commanded outcome, not an unexpected deviation. The generic
        // overcurrent, overspeed and thermal protections remain active.
        if (controller_.config().mode != control::ControlMode::Torque &&
            inputs.speed_valid && speed_history_valid_ && dt_s > 0.0) {
            inputs.measured_acceleration_rpm_s =
                (feedback.speed_rpm - last_speed_rpm_) / dt_s;
            inputs.acceleration_valid = true;
        }
        last_speed_rpm_ = feedback.speed_rpm;
        speed_history_valid_ = inputs.speed_valid;
        inputs.reference_rpm = controller_.current_speed_reference_rpm();
        inputs.profile_accel_rpm_s = control::rad_s_to_rpm(
            config_.controller.position_profile.acceleration_rad_s2);
        inputs.power_enabled_feedback = stage_enabled_;
        inputs.enable_readback_ok = true;
        inputs.internal_fault = false;
        inputs.external_stop_request = external_stop_;
        // Low-speed start envelope. Speeds and travel come only from the
        // probing estimator; a rejected, expired or incoherent estimate is
        // already presented as invalid here, never as a stale value.
        inputs.startup.active = srm_startup_running_;
        inputs.startup.fault =
            srm_startup_fault_ == control::SrmStartupFault::EstimateLost
                ? protection::StartupFaultReason::EstimateLost
                : (srm_startup_fault_ ==
                           control::SrmStartupFault::Incoherent
                       ? protection::StartupFaultReason::Incoherent
                       : protection::StartupFaultReason::None);
        inputs.startup.elapsed_s = srm_startup_elapsed_s_;
        inputs.startup.maximum_time_s =
            config_.srm_startup_maximum_time_s;
        inputs.startup.displacement_valid =
            srm_startup_output_.displacement_valid;
        inputs.startup.displacement_rad =
            srm_startup_output_.displacement_rad;
        inputs.startup.maximum_displacement_rad =
            config_.srm_startup_maximum_displacement_rad;
        inputs.startup.speed_valid = srm_startup_output_.speed_valid;
        inputs.startup.speed_rad_s = srm_startup_output_.speed_rad_s;
        inputs.startup.commanded_speed_rad_s = control::rpm_to_rad_s(
            controller_.current_speed_reference_rpm());
        inputs.startup.maximum_speed_rad_s =
            config_.srm_startup_maximum_speed_rad_s;
        inputs.startup.acceleration_valid =
            srm_startup_output_.acceleration_valid;
        inputs.startup.acceleration_rad_s2 =
            srm_startup_output_.acceleration_rad_s2;
        inputs.startup.maximum_acceleration_rad_s2 =
            config_.srm_startup_maximum_acceleration_rad_s2;
        inputs.startup.acquisition_time_s =
            config_.srm_startup_acquisition_time_s;
        inputs.startup.stall_speed_rad_s =
            config_.srm_startup_stall_speed_rad_s;
        inputs.startup.reversal_speed_rad_s =
            config_.srm_startup_reversal_speed_rad_s;
        last_supervision_inputs_ = inputs;
        status_ = supervisor_.update(inputs);
        // Phase balance is meaningful for the continuously excited stator
        // machines whose phase currents are reconstructed from dq. The
        // synchronous machine's field/load transients and the six-step /
        // switched machines intentionally have zero-current phases.
        const bool continuous_phase_supply = continuous_phase_supply_family();
        control::FamilyFeedback guard_feedback = feedback;
        guard_feedback.following_error_valid =
            controller_.snapshot().following_error_valid;
        guard_feedback.following_error_rad =
            controller_.snapshot().following_error_rad;
        last_guard_feedback_ = guard_feedback;
        const protection::FamilyGuardOutput guard = guard_.update(
            now_ns, guard_feedback, stage_enabled_, field_expected(),
            continuous_phase_supply);

        state::SafetyView safety;
        safety.protections_clear =
            !status_.trip && !status_.latched && !guard.trip;
        safety.supervision_valid =
            status_.supervision_valid && feedback.speed_valid;
        safety.enable_permitted =
            status_.power_enable_permitted && !guard.trip;
        safety.stop_requested = status_.stop_requested;
        safety.stop_confirmed = status_.stop_confirmed;
        safety.stop_not_confirmed = status_.stop_not_confirmed;
        safety.speed_known = status_.speed_known;
        safety.bus_stable = status_.bus_stable;
        safety.configuration_valid = true;
        safety.chain_verified = true;
        safety.no_discrepancy = true;
        safety.chain_fault = false;

        state_.update(now_ns, safety);

        // Apply this step's protection state before commands: a verified
        // reset executed below must be able to leave Fault in the same step,
        // so the stale pre-reset status cannot force the fault back.
        if (status_.trip || status_.latched) {
            sensorless_authorized_ = false;
            record_protection(now_ns);
            state_.force_fault(now_ns,
                               state::TransitionCause::ProtectionFault);
        }
        if (guard.trip) {
            sensorless_authorized_ = false;
            record_family_fault(now_ns, guard);
            state_.force_fault(now_ns,
                               state::TransitionCause::ProtectionFault);
        }

        state::CommandOutcome outcome;
        (void)commands_.process_next(
            now_ns,
            [this, now_ns, &safety](const state::Command& command) {
                return execute(command, now_ns, safety);
            },
            outcome);

        const state::State current = state_.state();
        const bool run_permitted =
            (current == state::State::Enabled ||
             current == state::State::Running) &&
            !status_.disable_power && !status_.latched && !status_.trip &&
            status_.power_enable_permitted && status_.supervision_valid &&
            !guard.trip;
        controller_.set_enabled(run_permitted);
        control::DriveOutput output = controller_.update(feedback, dt_s);
        update_braking(output);
        // Encoderless low-speed start: alternate a torque burst with a full
        // injection measurement so the angle is refreshed before the rotor
        // can slip out of the motoring window. The controller output is
        // replaced while the startup is active; the angle comes only from the
        // estimator. The flux observer takes over as soon as it is valid.
        bool startup_active = false;
        bool startup_measure = false;
        double commanded = 0.0;
        srm_startup_running_ = false;
        std::array<double, 8> startup_duty{};
        if (srm_startup_) {
            commanded = control::rpm_to_rad_s(
                controller_.current_speed_reference_rpm());
            // The start sequencer owns the estimation while sensorless
            // operation is authorized. It must run even when the injection
            // observer is currently unobservable so its measurement timeout
            // can stop the machine safely instead of bursting again.
            const bool wanted =
                run_permitted && !srm_startup_done_ && sensorless_active() &&
                std::abs(commanded) > 1.0e-6;
            std::array<double, 8> startup_currents{};
            for (std::uint8_t k = 0;
                 k < feedback.phase_count && k < startup_currents.size();
                 ++k) {
                startup_currents[k] = feedback.phase_current_a[k];
            }
            const control::SrmInjectionEstimate injection =
                srm_injection_observer_
                    ? srm_injection_observer_->estimate()
                    : control::SrmInjectionEstimate{};
            const control::SrmStartupOutput startup = srm_startup_->update(
                startup_currents, injection.position_rad, wanted, commanded,
                srm_position_fresh_, output.current_reference_a, dt_s);
            srm_startup_output_ = startup;
            srm_startup_speed_rad_s_ =
                startup.speed_valid ? startup.speed_rad_s : 0.0;
            srm_startup_speed_valid_ = startup.speed_valid;
            if (startup.fault != control::SrmStartupFault::None) {
                srm_startup_fault_ = startup.fault;
                srm_startup_running_ = true;
                startup_active = true;
            }
            if (wanted) {
                if (!srm_startup_was_wanted_) {
                    srm_startup_elapsed_s_ = 0.0;
                }
                startup_active = true;
                srm_startup_running_ = true;
                startup_measure = startup.request_measurement;
                startup_duty = startup.duty;
                if (startup.fault == control::SrmStartupFault::None) {
                    srm_startup_elapsed_s_ += dt_s;
                }
            }
            srm_startup_was_wanted_ = wanted;
            if (!run_permitted) {
                // The supervisor already evaluated this step's fault input;
                // the stop state now owns the machine, so the request is
                // cleared for the next explicit start.
                srm_startup_fault_ = control::SrmStartupFault::None;
            }

        }
        if (srm_pulse_sequencer_) {
            const bool stationary =
                feedback.speed_valid
                    ? std::abs(feedback.speed_rpm) <=
                          control::rad_s_to_rpm(
                              config_.srm_pulse_maximum_speed_rad_s)
                    : current == state::State::Enabled;
            // The speed loop keeps a residual reference from measurement
            // noise; a small fraction of the rated current is still "no
            // torque demanded" and must not disable standstill estimation.
            const bool normal_pulse =
                run_permitted && stationary &&
                std::abs(output.current_reference_a) <=
                    0.05 * config_.controller.maximum_current_a;
            const bool pulse_permitted =
                startup_active ? startup_measure : normal_pulse;
            srm_pulse_active_ = pulse_permitted;
            std::array<double, 8> phase_currents{};
            for (std::uint8_t k = 0;
                 k < feedback.phase_count && k < phase_currents.size(); ++k) {
                phase_currents[k] = feedback.phase_current_a[k];
            }
            // Probing in the commanded direction keeps the small probe
            // torque from opposing the start in reverse.
            const bool probe_reverse =
                startup_active && commanded < 0.0;
            const control::SrmPulseCycle cycle =
                srm_pulse_sequencer_->update(phase_currents,
                                             feedback.bus_voltage_v, dt_s,
                                             pulse_permitted, probe_reverse);
            srm_position_fresh_ = false;
            if (cycle.cycle_complete && srm_injection_observer_) {
                // The speed uses the interval between completed cycles,
                // which includes any torque burst between measurements.
                double interval_s = cycle.cycle_time_s;
                if (srm_last_injection_ns_ > 0 && now_ns > srm_last_injection_ns_) {
                    interval_s = static_cast<double>(
                                     now_ns - srm_last_injection_ns_) *
                                 1.0e-9;
                }
                srm_last_injection_ns_ = now_ns;
                if (!(interval_s > 0.0)) interval_s = dt_s;
                const control::SrmInjectionEstimate estimate =
                    srm_injection_observer_->update(
                        cycle.inductance_h, cycle.measured, interval_s, true);
                // Only a new, valid, sufficiently confident estimate is
                // fresh evidence. A rejected grid search must not trigger a
                // torque burst.
                srm_position_fresh_ = estimate.position_valid;
            } else if (!pulse_permitted && srm_injection_observer_ &&
                       !(srm_startup_)) {
                // With the pulses withdrawn the last standstill position
                // becomes stale; it must not be presented as a live estimate
                // while the machine is being driven normally.
                std::array<double, 8> no_current{};
                std::array<bool, 8> no_measurement{};
                (void)srm_injection_observer_->update(
                    no_current, no_measurement, dt_s, false);
            }
            if (startup_active) {
                output.phase_duty = startup_measure ? cycle.duty : startup_duty;
                output.phase_count = config_.controller.phase_count;
                output.current_reference_a = 0.0;
            } else if (pulse_permitted) {
                output.phase_duty = cycle.duty;
                output.phase_count = config_.controller.phase_count;
                output.current_reference_a = 0.0;
            }
        }
        last_applied_output_ = output;
        write_drive_output(output, run_permitted);

        // The external stop request must remain asserted while the supervisor
        // performs and confirms the controlled stop. Clearing it on entry to
        // STOPPING prevented the supervisor from ever beginning the sequence,
        // leaving the bench stuck in STOPPING (B27 deficiency).
        if (current != state::State::Enabled &&
            current != state::State::Running &&
            current != state::State::Stopping) {
            external_stop_ = false;
        }
        record_state_changes(now_ns);
    }

    [[nodiscard]] bool field_expected() const noexcept {
        return config_.controller.variant ==
                   control::Variant::DcSeparatelyExcited ||
               config_.controller.variant ==
                   control::Variant::SynchronousSalient ||
               config_.controller.variant ==
                   control::Variant::SynchronousCylindrical;
    }

    [[nodiscard]] bool continuous_phase_supply_family() const noexcept {
        return config_.controller.family == control::MotorFamily::Pmsm ||
               config_.controller.family == control::MotorFamily::Induction ||
               config_.controller.family ==
                   control::MotorFamily::Synchronous;
    }

    state::ExecutionResult execute(const state::Command& command,
                                   sim::TimeNs now_ns,
                                   const state::SafetyView& safety) {
        state::ExecutionResult result;
        switch (command.type) {
            case state::CommandType::Enable:
                if (!state_.enable(now_ns, safety, command.authorized)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                controller_.set_enabled(true);
                controller_.set_mode(control::ControlMode::Speed);
                result.executed = true;
                result.verified = true;
                return result;
            case state::CommandType::Start:
                if (!state_.start(now_ns, safety, command.reference_valid)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                controller_.set_mode(control::ControlMode::Speed);
                controller_.set_speed_reference_rpm(command.reference_rpm);
                external_stop_ = false;
                result.executed = true;
                result.verified =
                    std::abs(controller_.speed_reference_rpm() -
                             command.reference_rpm) < 1.0e-9;
                return result;
            case state::CommandType::Stop:
                if (!state_.stop(now_ns)) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                external_stop_ = true;
                controller_.set_speed_reference_rpm(0.0);
                result.executed = true;
                result.verified = true;
                return result;
            case state::CommandType::Disable:
                if (!state_.disable(now_ns)) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                external_stop_ = true;
                controller_.set_speed_reference_rpm(0.0);
                result.executed = true;
                result.verified = true;
                return result;
            case state::CommandType::Reset: {
                if (!command.authorized) {
                    result.reason = state::RejectionReason::Unauthorized;
                    return result;
                }
                // Rearm is evaluated with the latest measured evidence and
                // the explicit command authorization; it is never granted by
                // the mere fact that a start phase is active.
                protection::SupervisionInputs inputs = last_supervision_inputs_;
                inputs.now_ns = now_ns;
                if (!supervisor_.reset(inputs)) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                if (!guard_.reset(last_guard_feedback_, stage_enabled_,
                                  field_expected(),
                                  continuous_phase_supply_family())) {
                    result.reason = state::RejectionReason::SafetyBlocked;
                    return result;
                }
                external_stop_ = false;
                controller_.set_enabled(false);
                if (!state_.reset(now_ns, command.authorized, true)) {
                    result.reason = state::RejectionReason::InvalidState;
                    return result;
                }
                // A new start phase begins only after this explicit rearm;
                // no latch, envelope or estimate survives it.
                srm_startup_done_ = false;
                srm_startup_running_ = false;
                srm_startup_elapsed_s_ = 0.0;
                srm_startup_fault_ = control::SrmStartupFault::None;
                srm_startup_speed_valid_ = false;
                srm_startup_speed_rad_s_ = 0.0;
                srm_startup_output_ = control::SrmStartupOutput{};
                srm_startup_was_wanted_ = false;
                srm_flux_coherent_time_s_ = 0.0;
                srm_flux_gap_s_ = 0.0;
                srm_handover_elapsed_s_ = 0.0;
                srm_flux_invalid_after_handover_s_ = 0.0;
                srm_last_flux_valid_ = false;
                result.executed = true;
                result.verified = true;
                diagnostics::Event event;
                event.timestamp_ns = now_ns;
                event.type = diagnostics::EventType::Recovery;
                event.severity = protection::Severity::Info;
                event.source = diagnostics::EventSource::Core;
                event.state = diagnostics::EventState::Recorded;
                event.code = "reset";
                event.cause = "operator";
                event.correlation = "bench-reset";
                (void)events_.append(std::move(event));
                return result;
            }
        }
        result.reason = state::RejectionReason::InvalidFormat;
        return result;
    }

    void record_protection(sim::TimeNs now_ns) {
        const std::string code = diagnostics::protection_name(status_.latched_id);
        if (code == last_protection_code_) return;
        last_protection_code_ = code;
        diagnostics::Event event;
        event.timestamp_ns = now_ns;
        event.type = diagnostics::EventType::Protection;
        event.severity = protection::Severity::Trip;
        event.source = diagnostics::EventSource::Protection;
        event.state = diagnostics::EventState::Active;
        event.code = code;
        event.cause = "protection";
        event.context = std::string("family=") +
                        control::family_name(config_.controller.family);
        event.correlation = "family-protection-" + code;
        (void)events_.append(std::move(event));
        (void)alarms_.activate(code, protection::Severity::Trip,
                               diagnostics::EventSource::Protection,
                               event.correlation, now_ns);
    }

    void record_family_fault(
        sim::TimeNs now_ns,
        const protection::FamilyGuardOutput& guard) {
        const std::string code = protection::family_fault_name(guard.fault);
        if (code == last_family_code_) return;
        last_family_code_ = code;
        diagnostics::Event event;
        event.timestamp_ns = now_ns;
        event.type = diagnostics::EventType::Fault;
        event.severity = protection::Severity::Trip;
        event.source = diagnostics::EventSource::Protection;
        event.state = diagnostics::EventState::Active;
        event.code = code;
        event.cause = "family_guard";
        event.context = std::string("family=") +
                        control::family_name(config_.controller.family) +
                        ";variant=" +
                        control::variant_name(config_.controller.variant);
        event.correlation = "family-guard-" + code;
        (void)events_.append(std::move(event));
        (void)alarms_.activate(code, protection::Severity::Trip,
                               diagnostics::EventSource::Protection,
                               event.correlation, now_ns);
    }

    void record_state_changes(sim::TimeNs now_ns) {
        const std::size_t count = state_.transitions_count();
        if (count == recorded_transitions_) return;
        const std::size_t first =
            count > state::StateMachine::kTransitionHistory
                ? count - state::StateMachine::kTransitionHistory
                : recorded_transitions_;
        const auto& transitions = state_.transitions();
        for (std::size_t i = first; i < count; ++i) {
            const state::Transition& transition =
                transitions[i % state::StateMachine::kTransitionHistory];
            diagnostics::Event event;
            event.timestamp_ns = now_ns;
            event.type = diagnostics::EventType::StateTransition;
            event.severity = protection::Severity::Info;
            event.source = diagnostics::EventSource::StateMachine;
            event.state = diagnostics::EventState::Recorded;
            event.code = diagnostics::state_name(transition.to);
            event.cause =
                diagnostics::transition_cause_name(transition.cause);
            event.context = std::string("from=") +
                            diagnostics::state_name(transition.from);
            event.correlation = "bench-state";
            (void)events_.append(std::move(event));
        }
        recorded_transitions_ = count;
    }

    FamilyBenchConfig config_;
    control::MotorController controller_;
    protection::ProtectionSupervisor supervisor_;
    protection::FamilyGuard guard_;
    motion::BrakingCoordinator braking_coordinator_;
    state::StateMachine state_;
    state::CommandArbiter commands_;
    std::shared_ptr<sim::PhysicalModel> drive_;
    sim::ModelSchema schema_;
    std::unique_ptr<sim::SimulationEngine> engine_;

    std::array<std::size_t, PortCount> input_ports_{};
    std::size_t bus_state_ = 0;
    std::size_t speed_state_ = 0;
    std::size_t rotor_angle_state_ = kMissing;
    std::size_t stator_angle_state_ = kMissing;
    std::size_t field_current_state_ = kMissing;
    std::size_t field_current_output_ = kMissing;
    std::size_t winding_temperature_state_ = kMissing;
    std::size_t frame_temperature_state_ = kMissing;
    std::array<std::size_t, 8> phase_current_states_{};
    std::array<std::size_t, 3> phase_voltage_outputs_{
        kMissing, kMissing, kMissing};
    std::array<std::size_t, 3> bldc_terminal_outputs_{
        kMissing, kMissing, kMissing};
    std::size_t d_current_state_ = kMissing;
    std::size_t q_current_state_ = kMissing;
    std::size_t stator_d_current_output_ = kMissing;
    std::size_t stator_q_current_output_ = kMissing;
    std::size_t armature_current_state_ = kMissing;
    std::size_t brake_power_output_ = kMissing;

    protection::ProtectionOutput status_{};
    control::FamilyFeedback last_feedback_{};
    control::FamilyFeedback last_guard_feedback_{};
    diagnostics::EventLog events_;
    diagnostics::AlarmManager alarms_{events_};

    std::uint32_t command_sequence_ = 0;
    sim::TimeNs last_control_ns_ = 0;
    bool control_initialized_ = false;
    double last_speed_rpm_ = 0.0;
    bool speed_history_valid_ = false;
    bool stage_enabled_ = false;
    bool external_stop_ = false;

    bool bench_bus_override_ = false;
    double bench_bus_voltage_ = 24.0;
    bool bench_motor_temperature_override_ = false;
    double bench_motor_temperature_c_ = 25.0;
    int bench_phase_loss_ = -1;
    bool bench_encoder_loss_ = false;
    bool bench_rotor_locked_ = false;
    double locked_rotor_angle_ = 0.0;
    std::unique_ptr<control::BackEmfObserver> observer_;
    std::unique_ptr<control::DcBackEmfObserver> dc_observer_;
    std::unique_ptr<control::InductionMrsObserver> induction_observer_;
    std::unique_ptr<control::WoundFieldSmoObserver> wfsm_observer_;
    std::unique_ptr<control::WoundFieldInjectionObserver>
        wfsm_injection_observer_;
    std::unique_ptr<control::SrmFluxObserver> srm_observer_;
    std::unique_ptr<control::SrmPulseSequencer> srm_pulse_sequencer_;
    std::unique_ptr<control::SrmInjectionObserver> srm_injection_observer_;
    // Diagnostic pulses apply arbitrary phase voltages; the flux observer
    // must not integrate them as if they were normal commutation.
    bool srm_pulse_active_ = false;
    std::unique_ptr<control::SrmLowSpeedStartup> srm_startup_;
    bool srm_startup_done_ = false;
    bool srm_startup_running_ = false;
    double srm_startup_elapsed_s_ = 0.0;
    bool srm_position_fresh_ = false;
    double srm_flux_coherent_time_s_ = 0.0;
    double srm_flux_gap_s_ = 0.0;
    double srm_handover_elapsed_s_ = 0.0;
    double srm_last_flux_position_rad_ = 0.0;
    double srm_last_flux_speed_rad_s_ = 0.0;
    bool srm_last_flux_valid_ = false;
    double srm_grace_remaining_s_ = 0.0;
    double srm_startup_speed_rad_s_ = 0.0;
    bool srm_startup_speed_valid_ = false;
    bool srm_startup_was_wanted_ = false;
    control::SrmStartupOutput srm_startup_output_{};
    control::SrmStartupFault srm_startup_fault_ =
        control::SrmStartupFault::None;
    protection::SupervisionInputs last_supervision_inputs_{};
    double srm_flux_invalid_after_handover_s_ = 0.0;
    sim::TimeNs srm_last_injection_ns_ = 0;
    std::unique_ptr<control::BldcSensorlessObserver> bldc_observer_;
    bool sensorless_authorized_ = false;
    // Output actually applied in the previous control step. The pulse
    // sequencer overrides the controller duties, and the SRM flux observer
    // must see the voltage that reached the phases, not the command it
    // replaced.
    control::DriveOutput last_applied_output_{};

    std::size_t recorded_transitions_ = 0;
    std::string last_protection_code_;
    std::string last_family_code_;
};

}  // namespace controlcore::integration
