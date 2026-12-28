#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <string>

#include "controlcore/api/family_runtime.hpp"
#include "controlcore/api/multi_axis_runtime.hpp"
#include "controlcore/api/postgres_schema.hpp"
#include "controlcore/api/runtime.hpp"

#ifndef CONTROLCORE_SOURCE_DIGEST
#define CONTROLCORE_SOURCE_DIGEST "unversioned"
#endif

namespace py = pybind11;
namespace sequence = controlcore::sequence;
using controlcore::api::Runtime;

namespace {

template <typename T>
T value_or(const py::dict& item, const char* key, T fallback) {
    if (!item.contains(key) || item[key].is_none()) return fallback;
    return py::cast<T>(item[key]);
}

sequence::SfcPlan sfc_plan_from_dict(const py::dict& source) {
    sequence::SfcPlan plan;
    plan.run_id = py::cast<std::string>(source["run_id"]);
    plan.sequence_id = value_or<std::string>(source, "sequence_id", "");
    plan.artifact_sha256 = value_or<std::string>(source, "artifact_sha256", "");
    plan.source_hash = value_or<std::string>(source, "source_hash", "");
    plan.scan_period_ms = value_or<std::int64_t>(source, "scan_period_ms", 1);
    plan.watchdog_ms = value_or<std::int64_t>(source, "watchdog_ms", 1000);
    plan.max_transitions_per_scan = value_or<std::uint32_t>(
        source, "max_transitions_per_scan", 1);
    plan.initial_step = value_or<std::uint16_t>(source, "initial_step", 0);
    for (const py::handle entry : py::cast<py::list>(source["actions"])) {
        const py::dict item = py::cast<py::dict>(entry);
        sequence::SfcPlanAction action;
        action.qualifier = static_cast<sequence::SfcQualifier>(
            value_or<int>(item, "qualifier", 0));
        action.output = value_or<std::uint16_t>(item, "output", 0);
        action.duration_ms = value_or<std::int64_t>(item, "duration_ms", -1);
        plan.actions.push_back(action);
    }
    for (const py::handle entry : py::cast<py::list>(source["steps"])) {
        const py::dict item = py::cast<py::dict>(entry);
        sequence::SfcPlanStep step;
        step.initial = value_or<bool>(item, "initial", false);
        step.action_start = value_or<std::uint16_t>(item, "action_start", 0);
        step.action_count = value_or<std::uint16_t>(item, "action_count", 0);
        plan.steps.push_back(step);
    }
    for (const py::handle entry : py::cast<py::list>(source["transitions"])) {
        const py::dict item = py::cast<py::dict>(entry);
        sequence::SfcPlanTransition transition;
        transition.expression = value_or<std::uint16_t>(item, "expression", 0);
        transition.source_start = value_or<std::uint16_t>(item, "source_start", 0);
        transition.source_count = value_or<std::uint16_t>(item, "source_count", 0);
        transition.target_start = value_or<std::uint16_t>(item, "target_start", 0);
        transition.target_count = value_or<std::uint16_t>(item, "target_count", 0);
        plan.transitions.push_back(transition);
    }
    for (const py::handle entry : py::cast<py::list>(source["transition_steps"])) {
        plan.transition_steps.push_back(py::cast<std::uint16_t>(entry));
    }
    for (const py::handle entry : py::cast<py::list>(source["nodes"])) {
        const py::dict item = py::cast<py::dict>(entry);
        sequence::SfcPlanNode node;
        node.op = static_cast<sequence::SfcNodeOp>(value_or<int>(item, "op", 0));
        node.a = value_or<std::int32_t>(item, "a", -1);
        node.b = value_or<std::int32_t>(item, "b", -1);
        node.kind = static_cast<sequence::SfcValueKind>(
            value_or<int>(item, "kind", 0));
        node.number = value_or<double>(item, "number", 0.0);
        node.flag = value_or<bool>(item, "flag", false);
        node.text = value_or<std::string>(item, "text", "");
        node.var = value_or<std::int32_t>(item, "var", -1);
        node.timer_step = value_or<std::int32_t>(item, "timer_step", -1);
        node.timer_ms = value_or<std::int64_t>(item, "timer_ms", 0);
        plan.nodes.push_back(std::move(node));
    }
    for (const py::handle entry : py::cast<py::list>(source["variable_names"])) {
        plan.variable_names.push_back(py::cast<std::string>(entry));
    }
    for (const py::handle entry : py::cast<py::list>(source["variable_kinds"])) {
        plan.variable_kinds.push_back(
            static_cast<sequence::SfcValueKind>(py::cast<int>(entry)));
    }
    for (const py::handle entry : py::cast<py::list>(source["input_variables"])) {
        plan.input_variables.push_back(py::cast<std::uint16_t>(entry));
    }
    for (const py::handle entry : py::cast<py::list>(source["output_refs"])) {
        plan.output_refs.push_back(py::cast<std::string>(entry));
    }
    for (const py::handle entry : py::cast<py::list>(source["output_commands"])) {
        plan.output_commands.push_back(
            static_cast<sequence::SfcCommand>(py::cast<int>(entry)));
    }
    for (const py::handle entry : py::cast<py::list>(source["step_ids"])) {
        plan.step_ids.push_back(py::cast<std::string>(entry));
    }
    for (const py::handle entry : py::cast<py::list>(source["transition_ids"])) {
        plan.transition_ids.push_back(py::cast<std::string>(entry));
    }
    return plan;
}

py::dict sfc_snapshot_dict(const Runtime& runtime) {
    const sequence::SfcSnapshot snapshot = runtime.sfc_snapshot();
    py::dict result;
    result["status"] = static_cast<int>(snapshot.status);
    result["status_text"] = snapshot.status_text;
    result["run_id"] = snapshot.run_id;
    result["sequence_id"] = snapshot.sequence_id;
    result["artifact_sha256"] = snapshot.artifact_sha256;
    result["safe_reason"] = snapshot.safe_reason;
    result["armed"] = snapshot.armed;
    result["running"] = snapshot.running;
    result["saturated"] = snapshot.saturated;
    result["expression_error"] = snapshot.expression_error;
    result["command_rejected"] = snapshot.command_rejected;
    result["scan_count"] = snapshot.scan_count;
    result["transitions_total"] = snapshot.transitions_total;
    result["safe_count"] = snapshot.safe_count;
    result["history_count"] = snapshot.history_count;
    result["steps"] = snapshot.steps;
    result["transitions"] = snapshot.transitions;
    result["variables"] = snapshot.variables;
    py::list active;
    for (std::uint16_t step : snapshot.active_steps) active.append(step);
    result["active_steps"] = active;
    result["active_step_ids"] = snapshot.active_step_ids;
    result["last_transition_ids"] = snapshot.last_transition_ids;
    result["output_refs"] = snapshot.output_refs;
    result["outputs"] = snapshot.outputs;
    return result;
}

py::list sfc_history_list(const Runtime& runtime, std::size_t limit) {
    py::list result;
    for (const sequence::SfcHistoryRecord& record : runtime.sfc_history(limit)) {
        py::dict item;
        item["time_ns"] = record.time_ns;
        item["transition_id"] = record.transition_id;
        item["step_id"] = record.step_id;
        item["cause"] = record.cause;
        result.append(item);
    }
    return result;
}

}  // namespace

PYBIND11_MODULE(controlcore_core, module) {
    module.doc() =
        "ControlCore B20 laboratory runtime. The API owns transport, sessions "
        "and persistence; this module exposes B13-B19 contracts without "
        "duplicating control, protection, configuration or diagnostics.";

    module.def("schema_sql", &controlcore::api::postgres_schema_sql,
               "Approved PostgreSQL 18.7 schema from B17/B18.");
    module.def("source_digest", []() {
        return std::string(CONTROLCORE_SOURCE_DIGEST);
    }, "SHA-256 of bindings and C++ headers compiled into this extension.");

    py::class_<Runtime>(module, "Runtime")
        .def(py::init<>())
        .def("advance_ms", &Runtime::advance_ms, py::arg("milliseconds"))
        .def("snapshot", &Runtime::snapshot)
        .def("parameters", &Runtime::parameters)
        .def("command", &Runtime::command, py::arg("type"),
             py::arg("reference_rpm") = 0.0)
        .def("change_configuration", &Runtime::change_configuration,
             py::arg("updates"), py::arg("identity"), py::arg("role"),
             py::arg("reason"), py::arg("authorization_id"),
             py::arg("operational") = false)
        .def("validate_configuration", &Runtime::validate_configuration,
             py::arg("updates"))
        .def("acknowledge_alarm", &Runtime::acknowledge_alarm,
             py::arg("id"), py::arg("identity"), py::arg("role"))
        .def("record_external_event", &Runtime::record_external_event,
             py::arg("code"), py::arg("cause"), py::arg("correlation"),
             py::arg("context") = "")
        .def("record_external_alarm", &Runtime::record_external_alarm,
             py::arg("code"), py::arg("cause"), py::arg("correlation"),
             py::arg("severity") = "trip")
        .def("resolve_external_alarm", &Runtime::resolve_external_alarm,
             py::arg("id"), py::arg("cause") = "condition cleared")
        .def("events", &Runtime::events)
        .def("alarms", &Runtime::alarms)
        .def("audit", &Runtime::audit)
        .def("persistence_data", &Runtime::persistence_data)
        .def("set_central_available", &Runtime::set_central_available,
             py::arg("available"))
        .def("set_communication_available",
             &Runtime::set_communication_available, py::arg("available"))
        .def("inject_fault", &Runtime::inject_fault, py::arg("fault"),
             py::arg("active"))
        .def("clear_bench_faults", &Runtime::clear_bench_faults)
        .def("families", &Runtime::families)
        .def("family_snapshot", &Runtime::family_snapshot)
        .def("family_select", &Runtime::family_select, py::arg("family"),
             py::arg("variant"), py::arg("identity"), py::arg("role"),
             py::arg("reason"), py::arg("authorization_id"))
        .def("family_command", &Runtime::family_command, py::arg("type"),
             py::arg("reference_rpm") = 0.0)
        .def("family_advance_ms", &Runtime::family_advance_ms,
             py::arg("milliseconds"))
        .def("family_set_speed", &Runtime::family_set_speed, py::arg("rpm"))
        .def("family_set_position", &Runtime::family_set_position,
             py::arg("position_rad"))
        .def("family_set_torque", &Runtime::family_set_torque,
             py::arg("torque_nm"))
        .def("family_inject_fault", &Runtime::family_inject_fault,
             py::arg("fault"), py::arg("active"))
        .def("family_clear_faults", &Runtime::family_clear_faults)
        .def("family_events", &Runtime::family_events)
        .def("family_alarms", &Runtime::family_alarms)
        .def("family_acknowledge_alarm", &Runtime::family_acknowledge_alarm,
             py::arg("id"), py::arg("identity"), py::arg("role"))
        .def("import_configuration", &Runtime::import_configuration,
             py::arg("frame"))
        .def("sfc_load", [](Runtime& runtime, const py::dict& plan) {
            return runtime.sfc_load(sfc_plan_from_dict(plan));
        }, py::arg("plan"))
        .def("sfc_unload", &Runtime::sfc_unload)
        .def("sfc_start", &Runtime::sfc_start)
        .def("sfc_stop", &Runtime::sfc_stop)
        .def("sfc_abort", &Runtime::sfc_abort)
        .def("sfc_loaded", &Runtime::sfc_loaded)
        .def("sfc_running", &Runtime::sfc_running)
        .def("sfc_set_input_number", &Runtime::sfc_set_input_number,
             py::arg("name"), py::arg("value"))
        .def("sfc_set_input_bool", &Runtime::sfc_set_input_bool,
             py::arg("name"), py::arg("value"))
        .def("sfc_set_input_text", &Runtime::sfc_set_input_text,
             py::arg("name"), py::arg("value"))
        .def("sfc_set_input_invalid", &Runtime::sfc_set_input_invalid,
             py::arg("name"))
        .def("sfc_snapshot", &sfc_snapshot_dict)
        .def("sfc_history", &sfc_history_list, py::arg("limit") = 512);

    py::class_<controlcore::api::MultiAxisRuntime>(module, "MultiAxisRuntime")
        .def(py::init<const std::string&, const std::string&, int, std::vector<double>, double, std::vector<double>>(),
             py::arg("family"), py::arg("variant"), py::arg("axis_count"),
             py::arg("ratios") = std::vector<double>{}, py::arg("following_error_limit_rad") = 0.25,
             py::arg("offsets") = std::vector<double>{})
        .def("enable_and_start", &controlcore::api::MultiAxisRuntime::enable_and_start,
             py::arg("master_rpm"), py::arg("settle_ms") = 20)
        .def("set_master_speed", &controlcore::api::MultiAxisRuntime::set_master_speed,
             py::arg("master_rpm"))
        .def("set_master_position", &controlcore::api::MultiAxisRuntime::set_master_position,
             py::arg("master_position_rad"))
        .def("move_master_to", &controlcore::api::MultiAxisRuntime::move_master_to,
             py::arg("master_position_rad"), py::arg("duration_ms"))
        .def("advance_ms", &controlcore::api::MultiAxisRuntime::advance_ms,
             py::arg("milliseconds"))
        .def("stop_all", &controlcore::api::MultiAxisRuntime::stop_all)
        .def("disable_all", &controlcore::api::MultiAxisRuntime::disable_all)
        .def("set_axis_load_torque", &controlcore::api::MultiAxisRuntime::set_axis_load_torque,
             py::arg("axis"), py::arg("torque_nm"))
        .def("inject_fault", &controlcore::api::MultiAxisRuntime::inject_fault,
             py::arg("axis"), py::arg("fault"), py::arg("active"))
        .def("snapshot", &controlcore::api::MultiAxisRuntime::snapshot)
        .def("axis_count", &controlcore::api::MultiAxisRuntime::axis_count);

    py::class_<controlcore::api::FamilyRuntime>(module, "FamilyRuntime")
        .def(py::init<>())
        .def("families", &controlcore::api::FamilyRuntime::families)
        .def("select", &controlcore::api::FamilyRuntime::select,
             py::arg("family"), py::arg("variant"))
        .def("advance_ms", &controlcore::api::FamilyRuntime::advance_ms,
             py::arg("milliseconds"))
        .def("command", &controlcore::api::FamilyRuntime::command,
             py::arg("type"), py::arg("reference_rpm") = 0.0)
        .def("set_speed_reference",
             &controlcore::api::FamilyRuntime::set_speed_reference,
             py::arg("rpm"))
        .def("set_position_reference",
             &controlcore::api::FamilyRuntime::set_position_reference,
             py::arg("position_rad"))
        .def("set_torque_reference",
             &controlcore::api::FamilyRuntime::set_torque_reference,
             py::arg("torque_nm"))
        .def("inject_fault", &controlcore::api::FamilyRuntime::inject_fault,
             py::arg("fault"), py::arg("active"))
        .def("clear_faults", &controlcore::api::FamilyRuntime::clear_faults)
        .def("snapshot", &controlcore::api::FamilyRuntime::snapshot);
}
