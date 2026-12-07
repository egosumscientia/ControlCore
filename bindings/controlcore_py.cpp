#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "controlcore/api/family_runtime.hpp"
#include "controlcore/api/multi_axis_runtime.hpp"
#include "controlcore/api/postgres_schema.hpp"
#include "controlcore/api/runtime.hpp"

namespace py = pybind11;
using controlcore::api::Runtime;

PYBIND11_MODULE(controlcore_core, module) {
    module.doc() =
        "ControlCore B20 laboratory runtime. The API owns transport, sessions "
        "and persistence; this module exposes B13-B19 contracts without "
        "duplicating control, protection, configuration or diagnostics.";

    module.def("schema_sql", &controlcore::api::postgres_schema_sql,
               "Approved PostgreSQL 18.7 schema from B17/B18.");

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
             py::arg("frame"));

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
