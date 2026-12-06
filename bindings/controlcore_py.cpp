#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "controlcore/api/family_runtime.hpp"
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
        .def("clear_bench_faults", &Runtime::clear_bench_faults);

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
