#pragma once

// Native deterministic SFC interpreter for the approved
// controlcore.sfc.compiled/1 profile.
//
// The interpreter is loaded once, outside the scan. Every scan uses only fixed
// arrays, integer indices and preallocated text: no allocation, blocking I/O,
// database access or arbitrary code execution. It only produces symbolic
// output bits and B16 command intents; it never touches hardware or B15.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace controlcore::sequence {

using TimeNs = std::int64_t;

inline constexpr std::size_t kMaxSteps = 1024;
inline constexpr std::size_t kMaxTransitions = 4096;
inline constexpr std::size_t kMaxActions = 4096;
inline constexpr std::size_t kMaxVariables = 256;
inline constexpr std::size_t kMaxOutputs = 256;
inline constexpr std::size_t kMaxExpressionNodes = 8192;
inline constexpr std::size_t kMaxExpressionDepth = 32;
inline constexpr std::size_t kMaxHistory = 512;
inline constexpr std::size_t kMaxTexts = 256;
inline constexpr std::size_t kMaxCommandsPerScan = 8;
inline constexpr std::size_t kMaxTransitionsPerScan = 64;

enum class SfcStatus : std::uint8_t { Unloaded, Ready, Running, Safe, Stopped };

enum class SfcValueKind : std::uint8_t { Number, Boolean, Text };

enum class SfcCommand : std::uint8_t {
    None = 0,
    Enable = 1,
    Start = 2,
    Stop = 3,
    Disable = 4,
    Reset = 5
};

enum class SfcQualifier : std::uint8_t { N, S, R, P, D, SD, DS, SL };

enum class SfcNodeOp : std::uint8_t {
    Const, Var, And, Or, Not, Eq, Ne, Lt, Le, Gt, Ge, Add, Sub, Mul, Div, Timer
};

enum class SfcSafeReason : std::uint8_t {
    None, Protection, Watchdog, TimeRegression, CommandSaturation,
    ExpressionError, Abort, LoadInvalid
};

struct SfcValue {
    SfcValueKind kind = SfcValueKind::Boolean;
    double number = 0.0;
    bool flag = false;
    std::uint16_t text = 0;
    bool valid = true;
};

struct SfcPlanNode {
    SfcNodeOp op = SfcNodeOp::Const;
    std::int32_t a = -1;
    std::int32_t b = -1;
    SfcValueKind kind = SfcValueKind::Number;
    double number = 0.0;
    bool flag = false;
    std::string text;
    std::int32_t var = -1;
    std::int32_t timer_step = -1;
    std::int64_t timer_ms = 0;
};

struct SfcPlanAction {
    SfcQualifier qualifier = SfcQualifier::N;
    std::uint16_t output = 0;
    std::int64_t duration_ms = -1;  // -1 means not declared
};

struct SfcPlanStep {
    bool initial = false;
    std::uint16_t action_start = 0;
    std::uint16_t action_count = 0;
};

struct SfcPlanTransition {
    std::uint16_t expression = 0;
    std::uint16_t source_start = 0;
    std::uint16_t source_count = 0;
    std::uint16_t target_start = 0;
    std::uint16_t target_count = 0;
};

struct SfcPlan {
    std::string run_id;
    std::string sequence_id;
    std::string artifact_sha256;
    std::string source_hash;
    std::int64_t scan_period_ms = 1;
    std::int64_t watchdog_ms = 1000;
    std::uint32_t max_transitions_per_scan = 1;
    std::uint16_t initial_step = 0;
    std::vector<SfcPlanAction> actions;
    std::vector<SfcPlanStep> steps;
    std::vector<SfcPlanTransition> transitions;
    std::vector<std::uint16_t> transition_steps;
    std::vector<SfcPlanNode> nodes;
    std::vector<std::string> variable_names;
    std::vector<SfcValueKind> variable_kinds;
    std::vector<std::uint16_t> input_variables;
    std::vector<std::string> output_refs;
    std::vector<SfcCommand> output_commands;
    std::vector<std::string> step_ids;
    std::vector<std::string> transition_ids;
};

struct SfcCommandIntent {
    SfcCommand command = SfcCommand::None;
};

struct SfcScanResult {
    bool active = false;
    bool safe_entered = false;
    bool stop_requested = false;
    bool command_saturated = false;
    bool expression_error = false;
    SfcSafeReason safe_reason = SfcSafeReason::None;
    std::uint8_t fired_count = 0;
    std::uint16_t fired_transition[kMaxTransitionsPerScan]{};
    std::uint8_t command_count = 0;
    SfcCommandIntent commands[kMaxCommandsPerScan]{};
};

struct SfcHistoryRecord {
    TimeNs time_ns = 0;
    std::string transition_id;
    std::string step_id;
    std::string cause;
};

struct SfcSnapshot {
    SfcStatus status = SfcStatus::Unloaded;
    std::string status_text;
    std::string run_id;
    std::string sequence_id;
    std::string artifact_sha256;
    std::string safe_reason;
    bool armed = false;
    bool running = false;
    bool saturated = false;
    bool expression_error = false;
    bool command_rejected = false;
    std::uint64_t scan_count = 0;
    std::uint32_t transitions_total = 0;
    std::uint32_t safe_count = 0;
    std::uint32_t history_count = 0;
    std::vector<std::uint16_t> active_steps;
    std::vector<std::string> active_step_ids;
    std::vector<std::string> last_transition_ids;
    std::vector<std::string> output_refs;
    std::vector<bool> outputs;
    std::size_t steps = 0;
    std::size_t transitions = 0;
    std::size_t variables = 0;
};

class SfcRuntime {
public:
    SfcRuntime() { texts_[0].clear(); texts_count_ = 1; }

    bool load(const SfcPlan& plan, std::string* error = nullptr);
    void unload();

    bool start(TimeNs now_ns);
    void stop();
    void force_safe(SfcSafeReason reason);

    bool set_input(const std::string& name, const SfcValue& value);
    bool set_input_text(const std::string& name, const std::string& text);

    SfcScanResult scan(TimeNs now_ns, bool protections_clear,
                       bool safety_blocked) noexcept;

    void record_command_result(bool validated);
    [[nodiscard]] bool loaded() const noexcept { return armed_; }
    [[nodiscard]] bool running() const noexcept {
        return status_ == SfcStatus::Running;
    }
    [[nodiscard]] SfcStatus status() const noexcept { return status_; }
    [[nodiscard]] const std::string& run_id() const noexcept { return run_id_; }
    [[nodiscard]] const std::string& sequence_id() const noexcept {
        return sequence_id_;
    }
    [[nodiscard]] const std::string& artifact_sha256() const noexcept {
        return artifact_sha256_;
    }
    [[nodiscard]] const std::string& last_error() const noexcept {
        return last_error_;
    }
    [[nodiscard]] SfcSnapshot snapshot() const;
    [[nodiscard]] std::vector<SfcHistoryRecord> history(
        std::size_t limit = kMaxHistory) const;
    [[nodiscard]] const std::string& step_id(std::size_t index) const;
    [[nodiscard]] const std::string& transition_id(std::size_t index) const;

private:
    struct Node {
        SfcNodeOp op = SfcNodeOp::Const;
        std::int32_t a = -1;
        std::int32_t b = -1;
        SfcValueKind kind = SfcValueKind::Number;
        double number = 0.0;
        bool flag = false;
        std::uint16_t text = 0;
        std::int32_t var = -1;
        std::int32_t timer_step = -1;
        std::int64_t timer_ms = 0;
    };
    struct Action {
        SfcQualifier qualifier = SfcQualifier::N;
        std::uint16_t output = 0;
        std::int64_t duration_ms = -1;
    };
    struct Step {
        bool initial = false;
        std::uint16_t action_start = 0;
        std::uint16_t action_count = 0;
    };
    struct Transition {
        std::uint16_t expression = 0;
        std::uint16_t source_start = 0;
        std::uint16_t source_count = 0;
        std::uint16_t target_start = 0;
        std::uint16_t target_count = 0;
    };
    struct HistoryEntry {
        TimeNs time_ns = 0;
        std::uint16_t transition = 0;
        SfcSafeReason cause = SfcSafeReason::None;
    };

    static bool truthy(const SfcValue& value) noexcept;
    static bool equal(const SfcValue& left, const SfcValue& right) noexcept;
    SfcValue evaluate(std::uint16_t node, TimeNs now_ns) const noexcept;
    void clear_runtime_state() noexcept;
    void enter_safe(SfcSafeReason reason) noexcept;
    bool intern_text(const std::string& text, std::uint16_t& id);
    bool validate_plan(const SfcPlan& plan, std::string& error) const;
    void append_history(TimeNs now_ns, std::uint16_t transition,
                        SfcSafeReason cause) noexcept;

    // Plan, copied and compacted at load time.
    std::array<Action, kMaxActions> actions_{};
    std::array<Step, kMaxSteps> steps_{};
    std::array<Transition, kMaxTransitions> transitions_{};
    std::array<std::uint16_t, kMaxTransitions * 2> transition_steps_{};
    std::array<Node, kMaxExpressionNodes> nodes_{};
    std::array<SfcValue, kMaxVariables> variables_{};
    std::array<SfcValueKind, kMaxVariables> variable_kinds_{};
    std::array<bool, kMaxVariables> input_variable_{};
    std::array<SfcCommand, kMaxOutputs> output_command_{};
    std::array<std::string, kMaxTexts> texts_{};
    std::vector<std::string> variable_names_;
    std::vector<std::string> output_refs_;
    std::vector<std::string> step_ids_;
    std::vector<std::string> transition_ids_;

    std::array<bool, kMaxSteps> active_{};
    std::array<bool, kMaxSteps> pulsed_{};
    std::array<TimeNs, kMaxSteps> entered_{};
    std::array<std::int64_t, kMaxSteps> timers_{};
    std::array<bool, kMaxOutputs> latched_{};
    std::array<bool, kMaxOutputs> output_state_{};
    std::array<bool, kMaxOutputs> output_previous_{};
    std::array<HistoryEntry, kMaxHistory> history_{};

    std::size_t action_count_ = 0;
    std::size_t step_count_ = 0;
    std::size_t transition_count_ = 0;
    std::size_t transition_step_count_ = 0;
    std::size_t node_count_ = 0;
    std::size_t variable_count_ = 0;
    std::size_t input_count_ = 0;
    std::size_t output_count_ = 0;
    std::size_t texts_count_ = 1;
    std::uint16_t initial_step_ = 0;
    std::int64_t scan_period_ms_ = 1;
    std::int64_t watchdog_ms_ = 1000;
    std::uint32_t max_transitions_per_scan_ = 1;

    std::string run_id_;
    std::string sequence_id_;
    std::string artifact_sha256_;
    std::string source_hash_;
    std::string last_error_;
    std::string safe_reason_text_;
    std::string last_command_result_;

    SfcStatus status_ = SfcStatus::Unloaded;
    bool armed_ = false;
    bool command_saturated_ = false;
    bool expression_error_ = false;
    bool command_rejected_ = false;
    TimeNs last_scan_ns_ = -1;
    std::uint64_t scan_count_ = 0;
    std::uint32_t transitions_total_ = 0;
    std::uint32_t safe_count_ = 0;
    std::size_t history_head_ = 0;
    std::size_t history_count_ = 0;
    std::uint8_t last_fired_count_ = 0;
    std::uint16_t last_fired_[kMaxTransitionsPerScan]{};
};

}  // namespace controlcore::sequence

namespace controlcore::sequence {
namespace detail {

[[nodiscard]] inline const char* status_name(SfcStatus status) noexcept {
    switch (status) {
        case SfcStatus::Unloaded: return "sin_cargar";
        case SfcStatus::Ready: return "listo";
        case SfcStatus::Running: return "ejecutando";
        case SfcStatus::Safe: return "seguro";
        case SfcStatus::Stopped: return "detenido";
    }
    return "desconocido";
}

[[nodiscard]] inline const char* reason_name(SfcSafeReason reason) noexcept {
    switch (reason) {
        case SfcSafeReason::None: return "";
        case SfcSafeReason::Protection: return "protection";
        case SfcSafeReason::Watchdog: return "watchdog";
        case SfcSafeReason::TimeRegression: return "time_regression";
        case SfcSafeReason::CommandSaturation: return "command_saturation";
        case SfcSafeReason::ExpressionError: return "expression";
        case SfcSafeReason::Abort: return "abort";
        case SfcSafeReason::LoadInvalid: return "load_invalid";
    }
    return "desconocido";
}

[[nodiscard]] inline bool is_binary(SfcNodeOp op) noexcept {
    return op == SfcNodeOp::And || op == SfcNodeOp::Or ||
           op == SfcNodeOp::Eq || op == SfcNodeOp::Ne || op == SfcNodeOp::Lt ||
           op == SfcNodeOp::Le || op == SfcNodeOp::Gt || op == SfcNodeOp::Ge ||
           op == SfcNodeOp::Add || op == SfcNodeOp::Sub || op == SfcNodeOp::Mul ||
           op == SfcNodeOp::Div;
}

}  // namespace detail

inline bool SfcRuntime::truthy(const SfcValue& value) noexcept {
    if (!value.valid) return false;
    switch (value.kind) {
        case SfcValueKind::Number: return value.number != 0.0;
        case SfcValueKind::Boolean: return value.flag;
        case SfcValueKind::Text: return value.text != 0;
    }
    return false;
}

inline bool SfcRuntime::equal(const SfcValue& left, const SfcValue& right) noexcept {
    if (!left.valid || !right.valid) return false;
    const bool left_text = left.kind == SfcValueKind::Text;
    const bool right_text = right.kind == SfcValueKind::Text;
    if (left_text || right_text) {
        return left_text && right_text && left.text == right.text;
    }
    const double l = left.kind == SfcValueKind::Boolean
                         ? (left.flag ? 1.0 : 0.0) : left.number;
    const double r = right.kind == SfcValueKind::Boolean
                         ? (right.flag ? 1.0 : 0.0) : right.number;
    return l == r;
}

inline bool SfcRuntime::intern_text(const std::string& text, std::uint16_t& id) {
    if (text.empty()) {
        id = 0;
        return true;
    }
    for (std::size_t index = 1; index < texts_count_; ++index) {
        if (texts_[index] == text) {
            id = static_cast<std::uint16_t>(index);
            return true;
        }
    }
    if (texts_count_ >= kMaxTexts) return false;
    texts_[texts_count_] = text;
    id = static_cast<std::uint16_t>(texts_count_);
    ++texts_count_;
    return true;
}

inline bool SfcRuntime::validate_plan(const SfcPlan& plan, std::string& error) const {
    if (plan.run_id.empty() || plan.artifact_sha256.empty()) {
        error = "run_id o artifact_sha256 ausente";
        return false;
    }
    if (plan.steps.empty() || plan.steps.size() > kMaxSteps) {
        error = "etapas fuera de capacidad";
        return false;
    }
    if (plan.transitions.size() > kMaxTransitions ||
        plan.actions.size() > kMaxActions ||
        plan.nodes.size() > kMaxExpressionNodes ||
        plan.variable_names.size() > kMaxVariables ||
        plan.output_refs.size() > kMaxOutputs ||
        plan.transition_steps.size() > kMaxTransitions * 2) {
        error = "plan excede capacidad";
        return false;
    }
    if (plan.scan_period_ms <= 0 || plan.watchdog_ms < plan.scan_period_ms ||
        plan.max_transitions_per_scan == 0 ||
        plan.max_transitions_per_scan > kMaxTransitionsPerScan) {
        error = "temporización o máximo de transiciones inválido";
        return false;
    }
    if (plan.initial_step >= plan.steps.size()) {
        error = "etapa inicial fuera de rango";
        return false;
    }
    std::size_t initials = 0;
    for (std::size_t index = 0; index < plan.steps.size(); ++index) {
        const SfcPlanStep& step = plan.steps[index];
        if (step.initial) ++initials;
        if (static_cast<std::size_t>(step.action_start) + step.action_count >
            plan.actions.size()) {
            error = "acciones de etapa fuera de rango";
            return false;
        }
        for (std::size_t action = step.action_start;
             action < static_cast<std::size_t>(step.action_start) + step.action_count;
             ++action) {
            if (plan.actions[action].output >= plan.output_refs.size()) {
                error = "salida de acción fuera de rango";
                return false;
            }
        }
    }
    if (initials != 1 || !plan.steps[plan.initial_step].initial) {
        error = "se requiere exactamente una etapa inicial";
        return false;
    }
    if (plan.variable_kinds.size() != plan.variable_names.size() ||
        plan.output_commands.size() != plan.output_refs.size()) {
        error = "variables o salidas inconsistentes";
        return false;
    }
    for (std::uint16_t variable : plan.input_variables) {
        if (variable >= plan.variable_names.size()) {
            error = "variable de entrada fuera de rango";
            return false;
        }
    }
    for (const SfcCommand command : plan.output_commands) {
        if (static_cast<int>(command) < 0 || static_cast<int>(command) > 5) {
            error = "comando de salida inválido";
            return false;
        }
    }
    for (std::size_t index = 0; index < plan.transitions.size(); ++index) {
        const SfcPlanTransition& transition = plan.transitions[index];
        if (transition.expression >= plan.nodes.size()) {
            error = "expresión de transición fuera de rango";
            return false;
        }
        if (static_cast<std::size_t>(transition.source_start) + transition.source_count >
                plan.transition_steps.size() ||
            static_cast<std::size_t>(transition.target_start) + transition.target_count >
                plan.transition_steps.size() ||
            transition.source_count == 0 || transition.target_count == 0) {
            error = "origen/destino de transición inválido";
            return false;
        }
        for (std::size_t offset = 0; offset < transition.source_count; ++offset) {
            if (plan.transition_steps[transition.source_start + offset] >= plan.steps.size()) {
                error = "etapa origen fuera de rango";
                return false;
            }
        }
        for (std::size_t offset = 0; offset < transition.target_count; ++offset) {
            if (plan.transition_steps[transition.target_start + offset] >= plan.steps.size()) {
                error = "etapa destino fuera de rango";
                return false;
            }
        }
    }
    std::array<std::uint8_t, kMaxExpressionNodes> state{};
    std::array<std::uint16_t, kMaxExpressionNodes> depth{};
    const auto visit = [&](const auto& self, std::uint16_t node,
                           std::uint16_t level) -> bool {
        if (node >= plan.nodes.size()) return false;
        if (level > kMaxExpressionDepth) return false;
        if (state[node] == 1) return false;
        if (state[node] == 2) return depth[node] <= kMaxExpressionDepth;
        state[node] = 1;
        const SfcPlanNode& item = plan.nodes[node];
        bool ok = true;
        if (item.op == SfcNodeOp::Var) {
            ok = item.var >= 0 &&
                 static_cast<std::size_t>(item.var) < plan.variable_names.size();
        } else if (item.op == SfcNodeOp::And || item.op == SfcNodeOp::Or) {
            ok = item.a >= 0 && item.b >= 0 &&
                 self(self, static_cast<std::uint16_t>(item.a),
                      static_cast<std::uint16_t>(level + 1)) &&
                 self(self, static_cast<std::uint16_t>(item.b),
                      static_cast<std::uint16_t>(level + 1));
        } else if (item.op == SfcNodeOp::Not) {
            ok = item.a >= 0 && self(self, static_cast<std::uint16_t>(item.a),
                                    static_cast<std::uint16_t>(level + 1));
        } else if (detail::is_binary(item.op)) {
            ok = item.a >= 0 && item.b >= 0 &&
                 self(self, static_cast<std::uint16_t>(item.a),
                      static_cast<std::uint16_t>(level + 1)) &&
                 self(self, static_cast<std::uint16_t>(item.b),
                      static_cast<std::uint16_t>(level + 1));
        } else if (item.op == SfcNodeOp::Timer) {
            ok = item.timer_step >= 0 &&
                 static_cast<std::size_t>(item.timer_step) < plan.steps.size() &&
                 item.timer_ms >= 0;
        }
        state[node] = ok ? 2 : 0;
        depth[node] = level;
        return ok;
    };
    for (std::size_t index = 0; index < plan.nodes.size(); ++index) {
        if (state[index] == 0 && !visit(visit, static_cast<std::uint16_t>(index), 0)) {
            error = "expresión inválida, cíclica o demasiado profunda";
            return false;
        }
    }
    return true;
}

inline bool SfcRuntime::load(const SfcPlan& plan, std::string* error) {
    if (armed_) {
        if (error != nullptr) *error = "runtime ya cargado";
        return false;
    }
    std::string failure;
    if (!validate_plan(plan, failure)) {
        last_error_ = failure;
        if (error != nullptr) *error = failure;
        return false;
    }
    action_count_ = plan.actions.size();
    for (std::size_t index = 0; index < action_count_; ++index) {
        actions_[index] = Action{plan.actions[index].qualifier,
                                 plan.actions[index].output,
                                 plan.actions[index].duration_ms};
    }
    step_count_ = plan.steps.size();
    for (std::size_t index = 0; index < step_count_; ++index) {
        steps_[index] = Step{plan.steps[index].initial,
                             plan.steps[index].action_start,
                             plan.steps[index].action_count};
    }
    transition_count_ = plan.transitions.size();
    for (std::size_t index = 0; index < transition_count_; ++index) {
        transitions_[index] = Transition{plan.transitions[index].expression,
                                         plan.transitions[index].source_start,
                                         plan.transitions[index].source_count,
                                         plan.transitions[index].target_start,
                                         plan.transitions[index].target_count};
    }
    transition_step_count_ = plan.transition_steps.size();
    for (std::size_t index = 0; index < transition_step_count_; ++index) {
        transition_steps_[index] = plan.transition_steps[index];
    }
    node_count_ = plan.nodes.size();
    texts_count_ = 1;
    for (std::size_t index = 0; index < node_count_; ++index) {
        const SfcPlanNode& source = plan.nodes[index];
        Node& target = nodes_[index];
        target.op = source.op;
        target.a = source.a;
        target.b = source.b;
        target.kind = source.kind;
        target.number = source.number;
        target.flag = source.flag;
        target.var = source.var;
        target.timer_step = source.timer_step;
        target.timer_ms = source.timer_ms;
        target.text = 0;
        if (source.op == SfcNodeOp::Const && source.kind == SfcValueKind::Text) {
            if (!intern_text(source.text, target.text)) {
                last_error_ = "textos exceden capacidad";
                if (error != nullptr) *error = last_error_;
                return false;
            }
        }
    }
    variable_count_ = plan.variable_names.size();
    variable_names_ = plan.variable_names;
    for (std::size_t index = 0; index < variable_count_; ++index) {
        variable_kinds_[index] = plan.variable_kinds[index];
        input_variable_[index] = false;
        variables_[index] = SfcValue{variable_kinds_[index], 0.0, false, 0, true};
    }
    input_count_ = 0;
    for (std::uint16_t index : plan.input_variables) {
        input_variable_[index] = true;
        ++input_count_;
    }
    output_count_ = plan.output_refs.size();
    output_refs_ = plan.output_refs;
    for (std::size_t index = 0; index < output_count_; ++index) {
        output_command_[index] = plan.output_commands[index];
    }
    step_ids_ = plan.step_ids;
    if (step_ids_.size() != step_count_) {
        step_ids_.clear();
        for (std::size_t index = 0; index < step_count_; ++index) {
            step_ids_.push_back("s" + std::to_string(index));
        }
    }
    transition_ids_ = plan.transition_ids;
    if (transition_ids_.size() != transition_count_) {
        transition_ids_.clear();
        for (std::size_t index = 0; index < transition_count_; ++index) {
            transition_ids_.push_back("t" + std::to_string(index));
        }
    }
    run_id_ = plan.run_id;
    sequence_id_ = plan.sequence_id;
    artifact_sha256_ = plan.artifact_sha256;
    source_hash_ = plan.source_hash;
    initial_step_ = plan.initial_step;
    scan_period_ms_ = plan.scan_period_ms;
    watchdog_ms_ = plan.watchdog_ms;
    max_transitions_per_scan_ = plan.max_transitions_per_scan;
    clear_runtime_state();
    status_ = SfcStatus::Ready;
    armed_ = true;
    last_error_.clear();
    return true;
}

inline void SfcRuntime::unload() {
    armed_ = false;
    status_ = SfcStatus::Unloaded;
    clear_runtime_state();
    run_id_.clear();
    sequence_id_.clear();
    artifact_sha256_.clear();
    source_hash_.clear();
}

inline void SfcRuntime::clear_runtime_state() noexcept {
    active_.fill(false);
    pulsed_.fill(false);
    entered_.fill(0);
    timers_.fill(0);
    latched_.fill(false);
    output_state_.fill(false);
    output_previous_.fill(false);
    last_scan_ns_ = -1;
    scan_count_ = 0;
    transitions_total_ = 0;
    safe_count_ = 0;
    history_head_ = 0;
    history_count_ = 0;
    last_fired_count_ = 0;
    command_saturated_ = false;
    expression_error_ = false;
    command_rejected_ = false;
    safe_reason_text_.clear();
    last_command_result_.clear();
}

inline bool SfcRuntime::start(TimeNs now_ns) {
    if (!armed_ || status_ == SfcStatus::Running) return false;
    clear_runtime_state();
    active_[initial_step_] = true;
    entered_[initial_step_] = now_ns;
    last_scan_ns_ = now_ns - scan_period_ms_ * 1'000'000;
    status_ = SfcStatus::Running;
    return true;
}

inline void SfcRuntime::stop() {
    active_.fill(false);
    pulsed_.fill(false);
    latched_.fill(false);
    output_state_.fill(false);
    output_previous_.fill(false);
    if (armed_) status_ = SfcStatus::Stopped;
}

inline void SfcRuntime::enter_safe(SfcSafeReason reason) noexcept {
    active_.fill(false);
    pulsed_.fill(false);
    latched_.fill(false);
    output_state_.fill(false);
    output_previous_.fill(false);
    status_ = SfcStatus::Safe;
    safe_reason_text_ = detail::reason_name(reason);
    ++safe_count_;
    append_history(last_scan_ns_ < 0 ? 0 : last_scan_ns_, 0xFFFF, reason);
}

inline void SfcRuntime::force_safe(SfcSafeReason reason) {
    if (!armed_) return;
    enter_safe(reason);
}

inline bool SfcRuntime::set_input(const std::string& name, const SfcValue& value) {
    if (!armed_) return false;
    for (std::size_t index = 0; index < variable_count_; ++index) {
        if (!input_variable_[index] || variable_names_[index] != name) continue;
        SfcValue stored{};
        stored.valid = value.valid;
        switch (variable_kinds_[index]) {
            case SfcValueKind::Boolean:
                stored.kind = SfcValueKind::Boolean;
                stored.flag = truthy(value);
                break;
            case SfcValueKind::Number:
                stored.kind = SfcValueKind::Number;
                if (value.kind == SfcValueKind::Text) {
                    stored.valid = false;
                } else {
                    stored.number = value.kind == SfcValueKind::Boolean
                                        ? (value.flag ? 1.0 : 0.0)
                                        : value.number;
                }
                break;
            case SfcValueKind::Text:
                stored.kind = SfcValueKind::Text;
                if (value.kind != SfcValueKind::Text) stored.valid = false;
                else stored.text = value.text;
                break;
        }
        variables_[index] = stored;
        return true;
    }
    return false;
}

inline bool SfcRuntime::set_input_text(const std::string& name,
                                       const std::string& text) {
    std::uint16_t id = 0;
    if (!intern_text(text, id)) return false;
    SfcValue value;
    value.kind = SfcValueKind::Text;
    value.text = id;
    value.valid = true;
    return set_input(name, value);
}

inline SfcValue SfcRuntime::evaluate(std::uint16_t node, TimeNs now_ns) const noexcept {
    if (node >= node_count_) return SfcValue{SfcValueKind::Number, 0.0, false, 0, false};
    const Node& item = nodes_[node];
    auto numeric = [](const SfcValue& value) {
        if (!value.valid || value.kind == SfcValueKind::Text) return 0.0;
        return value.kind == SfcValueKind::Boolean
                   ? (value.flag ? 1.0 : 0.0)
                   : value.number;
    };
    auto result = [](double value) {
        SfcValue out;
        out.kind = SfcValueKind::Number;
        out.number = value;
        out.valid = true;
        return out;
    };
    switch (item.op) {
        case SfcNodeOp::Const:
            return SfcValue{item.kind, item.number, item.flag, item.text, true};
        case SfcNodeOp::Var:
            return variables_[static_cast<std::size_t>(item.var)];
        case SfcNodeOp::And:
            if (!truthy(evaluate(static_cast<std::uint16_t>(item.a), now_ns))) {
                return result(0.0);
            }
            return result(truthy(evaluate(static_cast<std::uint16_t>(item.b), now_ns)) ? 1.0 : 0.0);
        case SfcNodeOp::Or:
            if (truthy(evaluate(static_cast<std::uint16_t>(item.a), now_ns))) {
                return result(1.0);
            }
            return result(truthy(evaluate(static_cast<std::uint16_t>(item.b), now_ns)) ? 1.0 : 0.0);
        case SfcNodeOp::Not:
            return result(truthy(evaluate(static_cast<std::uint16_t>(item.a), now_ns)) ? 0.0 : 1.0);
        case SfcNodeOp::Eq: {
            const SfcValue left = evaluate(static_cast<std::uint16_t>(item.a), now_ns);
            const SfcValue right = evaluate(static_cast<std::uint16_t>(item.b), now_ns);
            return result(equal(left, right) ? 1.0 : 0.0);
        }
        case SfcNodeOp::Ne: {
            const SfcValue left = evaluate(static_cast<std::uint16_t>(item.a), now_ns);
            const SfcValue right = evaluate(static_cast<std::uint16_t>(item.b), now_ns);
            if (!left.valid || !right.valid) return result(0.0);
            return result(equal(left, right) ? 0.0 : 1.0);
        }
        case SfcNodeOp::Lt:
        case SfcNodeOp::Le:
        case SfcNodeOp::Gt:
        case SfcNodeOp::Ge: {
            const SfcValue left = evaluate(static_cast<std::uint16_t>(item.a), now_ns);
            const SfcValue right = evaluate(static_cast<std::uint16_t>(item.b), now_ns);
            if (!left.valid || !right.valid || left.kind == SfcValueKind::Text ||
                right.kind == SfcValueKind::Text) {
                return SfcValue{SfcValueKind::Number, 0.0, false, 0, false};
            }
            const double l = numeric(left);
            const double r = numeric(right);
            bool ok = false;
            if (item.op == SfcNodeOp::Lt) ok = l < r;
            if (item.op == SfcNodeOp::Le) ok = l <= r;
            if (item.op == SfcNodeOp::Gt) ok = l > r;
            if (item.op == SfcNodeOp::Ge) ok = l >= r;
            return result(ok ? 1.0 : 0.0);
        }
        case SfcNodeOp::Add:
        case SfcNodeOp::Sub:
        case SfcNodeOp::Mul:
        case SfcNodeOp::Div: {
            const SfcValue left = evaluate(static_cast<std::uint16_t>(item.a), now_ns);
            const SfcValue right = evaluate(static_cast<std::uint16_t>(item.b), now_ns);
            if (!left.valid || !right.valid || left.kind == SfcValueKind::Text ||
                right.kind == SfcValueKind::Text) {
                return SfcValue{SfcValueKind::Number, 0.0, false, 0, false};
            }
            const double l = numeric(left);
            const double r = numeric(right);
            if (item.op == SfcNodeOp::Add) return result(l + r);
            if (item.op == SfcNodeOp::Sub) return result(l - r);
            if (item.op == SfcNodeOp::Mul) return result(l * r);
            if (r == 0.0) return SfcValue{SfcValueKind::Number, 0.0, false, 0, false};
            return result(l / r);
        }
        case SfcNodeOp::Timer:
            return result(timers_[static_cast<std::size_t>(item.timer_step)] >=
                                  item.timer_ms * 1'000'000
                              ? 1.0 : 0.0);
    }
    return SfcValue{SfcValueKind::Number, 0.0, false, 0, false};
}

inline void SfcRuntime::append_history(TimeNs now_ns, std::uint16_t transition,
                                       SfcSafeReason cause) noexcept {
    HistoryEntry& entry = history_[history_head_];
    entry.time_ns = now_ns;
    entry.transition = transition;
    entry.cause = cause;
    history_head_ = (history_head_ + 1) % kMaxHistory;
    if (history_count_ < kMaxHistory) ++history_count_;
}

inline SfcScanResult SfcRuntime::scan(TimeNs now_ns, bool protections_clear,
                                      bool safety_blocked) noexcept {
    SfcScanResult result;
    if (status_ != SfcStatus::Running) return result;
    result.active = true;
    if (safety_blocked || !protections_clear) {
        enter_safe(SfcSafeReason::Protection);
        result.safe_entered = true;
        result.stop_requested = true;
        result.safe_reason = SfcSafeReason::Protection;
        return result;
    }
    if (last_scan_ns_ >= 0) {
        if (now_ns < last_scan_ns_) {
            enter_safe(SfcSafeReason::TimeRegression);
            result.safe_entered = true;
            result.stop_requested = true;
            result.safe_reason = SfcSafeReason::TimeRegression;
            return result;
        }
        if (now_ns - last_scan_ns_ > watchdog_ms_ * 1'000'000) {
            enter_safe(SfcSafeReason::Watchdog);
            result.safe_entered = true;
            result.stop_requested = true;
            result.safe_reason = SfcSafeReason::Watchdog;
            return result;
        }
    }
    if (command_saturated_) {
        enter_safe(SfcSafeReason::CommandSaturation);
        result.safe_entered = true;
        result.stop_requested = true;
        result.safe_reason = SfcSafeReason::CommandSaturation;
        return result;
    }
    if (expression_error_) {
        enter_safe(SfcSafeReason::ExpressionError);
        result.safe_entered = true;
        result.stop_requested = true;
        result.safe_reason = SfcSafeReason::ExpressionError;
        return result;
    }
    for (std::size_t index = 0; index < step_count_; ++index) {
        timers_[index] = active_[index] ? now_ns - entered_[index] : 0;
    }
    std::uint8_t fired = 0;
    bool invalid_expression = false;
    for (std::size_t index = 0; index < transition_count_ &&
                                fired < max_transitions_per_scan_; ++index) {
        const Transition& transition = transitions_[index];
        bool sources_active = true;
        for (std::size_t offset = 0; offset < transition.source_count; ++offset) {
            if (!active_[transition_steps_[transition.source_start + offset]]) {
                sources_active = false;
                break;
            }
        }
        if (!sources_active) continue;
        const SfcValue condition = evaluate(transition.expression, now_ns);
        if (!condition.valid) {
            invalid_expression = true;
            break;
        }
        if (!truthy(condition)) continue;
        std::vector<bool> target_was_active(transition.target_count, false);
        for (std::size_t offset = 0; offset < transition.target_count; ++offset) {
            target_was_active[offset] = active_[transition_steps_[transition.target_start + offset]];
        }
        for (std::size_t offset = 0; offset < transition.source_count; ++offset) {
            active_[transition_steps_[transition.source_start + offset]] = false;
        }
        for (std::size_t offset = 0; offset < transition.target_count; ++offset) {
            const std::uint16_t target = transition_steps_[transition.target_start + offset];
            active_[target] = true;
            // A self-loop or converging transition to an already-active step
            // is idempotent: it must not restart the step timer.
            if (!target_was_active[offset]) {
                entered_[target] = now_ns;
                pulsed_[target] = true;
            }
        }
        result.fired_transition[fired] = static_cast<std::uint16_t>(index);
        ++fired;
        ++transitions_total_;
        append_history(now_ns, static_cast<std::uint16_t>(index), SfcSafeReason::None);
    }
    if (invalid_expression) {
        expression_error_ = true;
        enter_safe(SfcSafeReason::ExpressionError);
        result.safe_entered = true;
        result.stop_requested = true;
        result.safe_reason = SfcSafeReason::ExpressionError;
        result.expression_error = true;
        return result;
    }
    std::array<bool, kMaxOutputs> next{};
    for (std::size_t step_index = 0; step_index < step_count_; ++step_index) {
        if (!active_[step_index]) continue;
        const Step& step = steps_[step_index];
        const std::int64_t elapsed = now_ns - entered_[step_index];
        for (std::size_t action_index = step.action_start;
             action_index < static_cast<std::size_t>(step.action_start) + step.action_count;
             ++action_index) {
            const Action& action = actions_[action_index];
            const bool duration_reached = action.duration_ms < 0 ||
                elapsed >= action.duration_ms * 1'000'000;
            const bool within_duration = action.duration_ms < 0 ||
                elapsed <= action.duration_ms * 1'000'000;
            switch (action.qualifier) {
                case SfcQualifier::S:
                    latched_[action.output] = true;
                    break;
                case SfcQualifier::R:
                    latched_[action.output] = false;
                    break;
                case SfcQualifier::P:
                    if (pulsed_[step_index]) next[action.output] = true;
                    break;
                case SfcQualifier::D:
                    if (duration_reached) next[action.output] = true;
                    break;
                case SfcQualifier::SD:
                case SfcQualifier::DS:
                    if (duration_reached) latched_[action.output] = true;
                    break;
                case SfcQualifier::SL:
                    if (within_duration) next[action.output] = true;
                    break;
                case SfcQualifier::N:
                    if (within_duration) next[action.output] = true;
                    break;
            }
        }
    }
    for (std::size_t output = 0; output < output_count_; ++output) {
        if (latched_[output]) next[output] = true;
    }
    for (std::size_t step_index = 0; step_index < step_count_; ++step_index) {
        if (active_[step_index]) pulsed_[step_index] = false;
    }
    result.fired_count = fired;
    last_fired_count_ = fired;
    for (std::size_t index = 0; index < fired; ++index) {
        last_fired_[index] = result.fired_transition[index];
    }
    for (std::size_t output = 0; output < output_count_; ++output) {
        if (next[output] && !output_state_[output] &&
            output_command_[output] != SfcCommand::None) {
            if (result.command_count >= kMaxCommandsPerScan) {
                command_saturated_ = true;
                result.command_saturated = true;
                enter_safe(SfcSafeReason::CommandSaturation);
                result.safe_entered = true;
                result.stop_requested = true;
                result.safe_reason = SfcSafeReason::CommandSaturation;
                return result;
            }
            result.commands[result.command_count].command = output_command_[output];
            ++result.command_count;
        }
    }
    for (std::size_t output = 0; output < output_count_; ++output) {
        output_previous_[output] = output_state_[output];
        output_state_[output] = next[output];
    }
    last_scan_ns_ = now_ns;
    ++scan_count_;
    return result;
}

inline void SfcRuntime::record_command_result(bool validated) {
    if (!validated) {
        command_saturated_ = true;
        last_command_result_ = "saturado";
        return;
    }
    last_command_result_ = "encolado";
}

inline SfcSnapshot SfcRuntime::snapshot() const {
    SfcSnapshot result;
    result.status = status_;
    result.status_text = detail::status_name(status_);
    result.run_id = run_id_;
    result.sequence_id = sequence_id_;
    result.artifact_sha256 = artifact_sha256_;
    result.safe_reason = safe_reason_text_;
    result.armed = armed_;
    result.running = status_ == SfcStatus::Running;
    result.saturated = command_saturated_;
    result.expression_error = expression_error_;
    result.command_rejected = command_rejected_;
    result.scan_count = scan_count_;
    result.transitions_total = transitions_total_;
    result.safe_count = safe_count_;
    result.history_count = static_cast<std::uint32_t>(history_count_);
    result.steps = step_count_;
    result.transitions = transition_count_;
    result.variables = variable_count_;
    for (std::size_t index = 0; index < step_count_; ++index) {
        if (active_[index]) {
            result.active_steps.push_back(static_cast<std::uint16_t>(index));
            result.active_step_ids.push_back(step_ids_[index]);
        }
    }
    for (std::size_t index = 0; index < last_fired_count_; ++index) {
        result.last_transition_ids.push_back(transition_ids_[last_fired_[index]]);
    }
    result.output_refs = output_refs_;
    for (std::size_t index = 0; index < output_count_; ++index) {
        result.outputs.push_back(output_state_[index]);
    }
    return result;
}

inline std::vector<SfcHistoryRecord> SfcRuntime::history(std::size_t limit) const {
    std::vector<SfcHistoryRecord> result;
    if (history_count_ == 0 || limit == 0) return result;
    const std::size_t count = limit < history_count_ ? limit : history_count_;
    const std::size_t start = (history_head_ + kMaxHistory - history_count_) % kMaxHistory;
    const std::size_t first = history_count_ > count ? history_count_ - count : 0;
    for (std::size_t index = first; index < history_count_; ++index) {
        const HistoryEntry& entry = history_[(start + index) % kMaxHistory];
        SfcHistoryRecord record;
        record.time_ns = entry.time_ns;
        record.cause = entry.cause == SfcSafeReason::None
                           ? "transition" : detail::reason_name(entry.cause);
        if (entry.transition < transition_ids_.size()) {
            record.transition_id = transition_ids_[entry.transition];
        }
        record.step_id.clear();
        result.push_back(std::move(record));
    }
    return result;
}

inline const std::string& SfcRuntime::step_id(std::size_t index) const {
    static const std::string empty;
    return index < step_ids_.size() ? step_ids_[index] : empty;
}

inline const std::string& SfcRuntime::transition_id(std::size_t index) const {
    static const std::string empty;
    return index < transition_ids_.size() ? transition_ids_[index] : empty;
}

}  // namespace controlcore::sequence
