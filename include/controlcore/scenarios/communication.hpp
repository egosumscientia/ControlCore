#pragma once

#include "controlcore/drivers/adapters/b10_adapters.hpp"
#include "controlcore/drivers/modbus/modbus_rtu.hpp"
#include "controlcore/peripherals/buses/uart.hpp"
#include "controlcore/scenarios/common.hpp"
#include "controlcore/scenarios/fault_plan.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::scenarios {

namespace drivers = controlcore::drivers;
namespace modbus = controlcore::drivers::modbus;
namespace b10 = controlcore::drivers::b10;

enum class FaultEndpoint { Requester, Responder };

struct CommunicationScenarioSpec {
    std::string id;
    std::string title;
    std::string description;
    std::vector<FaultEvent> faults;
    FaultEndpoint fault_endpoint = FaultEndpoint::Requester;
    int expected_attempts = 1;
    bool expect_complete = true;
    modbus::ModbusError expected_error = modbus::ModbusError::None;
    std::uint16_t expected_speed = 1500;
    std::vector<std::string> requirements;
    std::vector<std::string> hazards;
};

namespace detail {

[[nodiscard]] inline peripherals::UartConfig communication_uart_config() {
    peripherals::UartConfig config;
    config.baud_rate = 115'200;
    config.data_bits = 8;
    config.parity = peripherals::UartParity::Even;
    config.stop_bits = 1;
    config.tx_fifo = 64;
    config.rx_fifo = 64;
    config.half_duplex = true;
    config.turnaround_ns = 0;
    return config;
}

inline void add_criterion(EvidenceRecord& record, std::string name,
                          double actual, double expected,
                          double tolerance = 0.0) {
    CriterionResult result;
    result.name = std::move(name);
    result.actual = actual;
    result.expected = expected;
    result.tolerance = tolerance;
    result.comparison = Comparison::Near;
    result.satisfied = actual >= expected - tolerance &&
                       actual <= expected + tolerance;
    record.criteria.push_back(std::move(result));
}

inline void add_sample(EvidenceRecord& record, sim::TimeNs time_ns) {
    EvidenceSample sample;
    sample.time_ns = time_ns;
    record.samples.push_back(std::move(sample));
}

}  // namespace detail

[[nodiscard]] inline EvidenceRecord run_communication_scenario(
    const CommunicationScenarioSpec& spec) {
    peripherals::UartConfig master_config = detail::communication_uart_config();
    peripherals::UartConfig slave_config = detail::communication_uart_config();
    if (spec.fault_endpoint == FaultEndpoint::Requester) {
        master_config.faults = peripheral_schedule(spec.faults);
    } else {
        slave_config.faults = peripheral_schedule(spec.faults);
    }
    peripherals::UartLink link(master_config, slave_config);
    link.a().set_driver_enable(true);
    link.b().set_driver_enable(true);
    drivers::b10::UartByteChannel master_channel(link.a());
    drivers::b10::UartByteChannel slave_channel(link.b());

    modbus::MemoryRegisterTable table(modbus::controlcore_map::kInputCount,
                                      modbus::controlcore_map::kHoldingCount);
    table.set_input(
        static_cast<std::uint16_t>(modbus::controlcore_map::Input::SpeedRpm),
        modbus::controlcore_map::encode_signed(1500));
    modbus::ModbusRtuSlave slave(1, table);
    modbus::ModbusRtuMaster master;
    if (master.begin_read_input_registers(1, 0, 9) !=
        drivers::DriverError::None) {
        throw std::invalid_argument("Modbus scenario request rejected");
    }

    EvidenceRecord record;
    record.scenario_id = spec.id;
    record.category = ScenarioCategory::Communication;
    record.seed = 0;
    record.step_ns = 100'000;
    record.requirements = spec.requirements;
    record.hazards = spec.hazards;

    sim::TimeNs now_ns = 0;
    bool captured_zero = false;
    for (int step = 0; step < 20'000; ++step) {
        link.tick(now_ns);
        slave.poll(slave_channel, now_ns);
        master.poll(master_channel, now_ns);
        if (!captured_zero) {
            detail::add_sample(record, now_ns);
            captured_zero = true;
        }
        if (master.state() == modbus::TransactionState::Complete ||
            master.state() == modbus::TransactionState::Failed) {
            break;
        }
        now_ns += record.step_ns;
    }
    detail::add_sample(record, now_ns);

    const bool complete =
        master.state() == modbus::TransactionState::Complete;
    detail::add_criterion(record, "final_state",
                          static_cast<double>(master.state()),
                          spec.expect_complete
                              ? static_cast<double>(
                                    modbus::TransactionState::Complete)
                              : static_cast<double>(
                                    modbus::TransactionState::Failed));
    detail::add_criterion(record, "attempts",
                          static_cast<double>(master.attempts()),
                          static_cast<double>(spec.expected_attempts));
    if (spec.expect_complete) {
        const std::uint16_t speed =
            master.registers().size() > 2 ? master.registers()[2] : 0;
        detail::add_criterion(record, "speed_register",
                              static_cast<double>(speed),
                              static_cast<double>(spec.expected_speed));
        detail::add_criterion(record, "error_none",
                              static_cast<double>(master.error()),
                              static_cast<double>(modbus::ModbusError::None));
    } else {
        detail::add_criterion(record, "error_code",
                              static_cast<double>(master.error()),
                              static_cast<double>(spec.expected_error));
    }
    detail::add_criterion(record, "complete_flag", complete ? 1.0 : 0.0,
                          spec.expect_complete ? 1.0 : 0.0);
    finalize_evidence(record);
    return record;
}

[[nodiscard]] inline CommunicationScenarioSpec comm_modbus_nominal() {
    CommunicationScenarioSpec spec;
    spec.id = "comm_modbus_nominal";
    spec.title = "Lectura Modbus nominal";
    spec.description =
        "Lectura de 9 entradas por Modbus RTU sobre UART B10 sin fallas.";
    spec.expected_attempts = 1;
    spec.expect_complete = true;
    spec.requirements = {"RF-014"};
    spec.hazards = {"HZ-014"};
    return spec;
}

[[nodiscard]] inline CommunicationScenarioSpec comm_uart_disconnect_transient() {
    CommunicationScenarioSpec spec;
    spec.id = "comm_uart_disconnect_transient";
    spec.title = "Desconexión UART transitoria";
    spec.description =
        "Caída del enlace durante la primera respuesta; el maestro debe "
        "reintentar y completar.";
    spec.faults = {peripherals::FaultWindow{
        peripherals::PeripheralFaultType::UartDisconnected, 0.0002, 0.0003,
        0.0}};
    spec.expected_attempts = 2;
    spec.expect_complete = true;
    spec.requirements = {"RF-014"};
    spec.hazards = {"HZ-014"};
    return spec;
}

[[nodiscard]] inline CommunicationScenarioSpec comm_uart_disconnect_persistent() {
    CommunicationScenarioSpec spec;
    spec.id = "comm_uart_disconnect_persistent";
    spec.title = "Desconexión UART persistente";
    spec.description =
        "Enlace caído desde el inicio; se agotan tres intentos y la "
        "transacción falla.";
    spec.faults = {peripherals::FaultWindow{
        peripherals::PeripheralFaultType::UartDisconnected, 0.0, 0.0, 0.0}};
    spec.expected_attempts = 3;
    spec.expect_complete = false;
    spec.expected_error = modbus::ModbusError::Timeout;
    spec.requirements = {"RF-014"};
    spec.hazards = {"HZ-014"};
    return spec;
}

[[nodiscard]] inline CommunicationScenarioSpec comm_uart_parity_transient() {
    CommunicationScenarioSpec spec;
    spec.id = "comm_uart_parity_transient";
    spec.title = "Error de paridad transitorio";
    spec.description =
        "Corrupción de paridad en la primera respuesta; CRC inválido y "
        "reintento exitoso.";
    spec.faults = {peripherals::FaultWindow{
        peripherals::PeripheralFaultType::UartParity, 0.0002, 0.0003, 0.0}};
    spec.expected_attempts = 2;
    spec.expect_complete = true;
    spec.requirements = {"RF-014"};
    spec.hazards = {"HZ-014"};
    return spec;
}

[[nodiscard]] inline CommunicationScenarioSpec comm_uart_framing_transient() {
    CommunicationScenarioSpec spec;
    spec.id = "comm_uart_framing_transient";
    spec.title = "Error de trama transitorio";
    spec.description =
        "Error de framing en la primera respuesta; el maestro debe "
        "recuperarse con un reintento.";
    spec.faults = {peripherals::FaultWindow{
        peripherals::PeripheralFaultType::UartFraming, 0.0002, 0.0003, 0.0}};
    spec.expected_attempts = 2;
    spec.expect_complete = true;
    spec.requirements = {"RF-014"};
    spec.hazards = {"HZ-014"};
    return spec;
}

}  // namespace controlcore::scenarios
