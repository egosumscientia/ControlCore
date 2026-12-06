#include "controlcore/communication/ethernet.hpp"
#include "controlcore/communication/modbus_tcp.hpp"
#include "controlcore/communication/opcua.hpp"
#include "controlcore/communication/profinet.hpp"
#include "controlcore/communication/tcp_socket.hpp"

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace controlcore::communication;

namespace {

int g_failures = 0;
int g_checks = 0;

struct TestCase {
    std::string name;
    std::function<void()> fn;
};
std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}
struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name)                                                          \
    void name();                                                            \
    static Registrar registrar_##name(#name, name);                         \
    void name()

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            std::cerr << "CHECK failed: " #condition " at line "          \
                      << __LINE__ << "\n";                                \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                             \
    do {                                                                    \
        ++g_checks;                                                         \
        const double a_ = (actual);                                         \
        const double e_ = (expected);                                       \
        if (std::abs(a_ - e_) > (tolerance)) {                              \
            std::cerr << "CHECK_NEAR failed: " #actual " = " << a_          \
                      << ", expected " << e_ << " +/- " << (tolerance)      \
                      << " at line " << __LINE__ << "\n";                   \
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

#define CHECK_THROWS(expression)                                            \
    do {                                                                    \
        ++g_checks;                                                         \
        bool thrown_ = false;                                               \
        try {                                                               \
            (void)(expression);                                             \
        } catch (const std::exception&) {                                   \
            thrown_ = true;                                                 \
        }                                                                   \
        if (!thrown_) {                                                     \
            std::cerr << "CHECK_THROWS failed at line " << __LINE__ << "\n";\
            ++g_failures;                                                   \
        }                                                                   \
    } while (false)

}  // namespace

TEST(ethernet_frame_roundtrip_and_fcs) {
    EthernetFrame frame;
    frame.destination = MacAddress::parse("01:1A:2B:3C:4D:5E");
    frame.source = MacAddress::parse("AA:BB:CC:DD:EE:FF");
    frame.ether_type = 0x0800;
    frame.payload = {1, 2, 3, 4, 5, 6, 7};
    const auto bytes = frame.encode();
    const EthernetFrame decoded = EthernetFrame::decode(bytes);
    CHECK(decoded.ether_type == 0x0800);
    CHECK(decoded.payload == frame.payload);
    CHECK(decoded.source.to_string() == "AA:BB:CC:DD:EE:FF");
    auto corrupted = bytes;
    corrupted[10] ^= 0xFF;
    CHECK_THROWS(EthernetFrame::decode(corrupted));
}

TEST(ipv4_and_udp_roundtrip) {
    Ipv4Header header;
    header.source = Ipv4Address::parse("192.168.0.10");
    header.destination = Ipv4Address::parse("192.168.0.20");
    header.protocol = 17;
    UdpDatagram udp;
    udp.source_port = 1502;
    udp.destination_port = 1502;
    udp.payload = {10, 20, 30, 40};
    header.payload = udp.encode(header.source, header.destination);
    const auto packet = header.encode();
    const Ipv4Header decoded = Ipv4Header::decode(packet);
    CHECK(decoded.destination.to_string() == "192.168.0.20");
    const UdpDatagram datagram = UdpDatagram::decode(decoded.payload);
    CHECK(datagram.source_port == 1502);
    CHECK(datagram.payload == udp.payload);
    auto corrupted = packet;
    corrupted[12] ^= 0x01;
    CHECK_THROWS(Ipv4Header::decode(corrupted));
}

TEST(modbus_tcp_client_server_registers_and_exceptions) {
    ModbusRegisterBank bank(16, 8);
    bank.set_input(0, 1234);
    bank.set_input(1, 4321);
    ModbusTcpServer server(bank);
    ModbusTcpClient client([&server](const std::vector<std::uint8_t>& request) {
        return server.handle(request);
    });
    std::vector<std::uint16_t> values;
    CHECK(client.read_input(0, 2, values));
    CHECK(values.size() == 2);
    CHECK(values[0] == 1234);
    CHECK(values[1] == 4321);
    CHECK(client.write_single(3, 77));
    CHECK(bank.holding(3) == 77);
    CHECK(client.write_multiple(4, {10, 20, 30}));
    CHECK(bank.holding(4) == 10);
    CHECK(bank.holding(6) == 30);
    CHECK(client.read_holding(4, 3, values));
    CHECK(values[1] == 20);
    CHECK(!client.read_input(7, 4, values));
    CHECK(client.last_exception() == ModbusException::IllegalDataAddress);
    CHECK(!client.write_single(100, 1));
    CHECK(client.last_exception() == ModbusException::IllegalDataAddress);

    // A fabricated unsupported function must return an exception PDU.
    ModbusTcpAdu request;
    request.transaction_id = 9;
    request.unit_id = 1;
    request.pdu = {0x2B};
    const auto response = ModbusTcpAdu::decode(server.handle(request.encode()));
    CHECK(response.transaction_id == 9);
    CHECK(response.pdu.size() == 2);
    CHECK(response.pdu[1] == 0x01);
    CHECK(server.request_count() == 6);
}

TEST(profinet_rt_frame_roundtrip_and_watchdog) {
    const MacAddress source = MacAddress::parse("00:11:22:33:44:55");
    const MacAddress destination = MacAddress::parse("01:0E:CF:00:00:01");
    ProfinetRtFrame frame;
    frame.frame_id = 0x8001;
    frame.cycle_counter = 42;
    frame.io_data = {1, 2, 3, 4};
    const EthernetFrame ethernet = frame.encode(source, destination);
    const EthernetFrame decoded_ethernet = EthernetFrame::decode(ethernet.encode());
    const ProfinetRtFrame decoded = ProfinetRtFrame::decode(decoded_ethernet);
    CHECK(decoded.frame_id == 0x8001);
    CHECK(decoded.cycle_counter == 42);
    CHECK(decoded.io_data == frame.io_data);
    CHECK(decoded.data_valid());

    ProfinetDeviceConfig config;
    config.input_size = 4;
    config.output_size = 4;
    config.watchdog_ns = 20'000'000;
    config.safe_output = {0, 0, 0, 0};
    ProfinetIoDevice device(config);
    device.input_image() = {9, 8, 7, 6};
    const auto produced = device.produce(1'000'000);
    CHECK(produced.io_data == device.input_image());
    ProfinetRtFrame command;
    command.frame_id = config.frame_id;
    command.cycle_counter = 1;
    command.io_data = {5, 4, 3, 2};
    CHECK(device.consume(command, 2'000'000));
    CHECK(device.output_image() == command.io_data);
    CHECK(device.data_valid());
    CHECK(!device.consume(command, 3'000'000));  // duplicate cycle
    device.tick(25'000'000);
    CHECK(device.output_image() == config.safe_output);
    CHECK(!device.data_valid());
    CHECK(device.lost_cycles() > 0);
}

TEST(profinet_dcp_identify_roundtrip) {
    ProfinetDcpMessage message;
    message.service_id = 0x05;
    message.service_type = 0x00;
    message.xid = 0x11223344;
    message.response_delay = 1;
    message.station_name = "plc-controlcore";
    message.ip = Ipv4Address::parse("192.168.1.10");
    message.netmask = Ipv4Address::parse("255.255.255.0");
    message.gateway = Ipv4Address::parse("192.168.1.1");
    const auto encoded = message.encode();
    const ProfinetDcpMessage decoded = ProfinetDcpMessage::decode(encoded);
    CHECK(decoded.frame_id == 0xFEFE);
    CHECK(decoded.station_name == "plc-controlcore");
    CHECK(decoded.ip.to_string() == "192.168.1.10");
    CHECK(decoded.netmask.to_string() == "255.255.255.0");
    CHECK(decoded.gateway.to_string() == "192.168.1.1");
}

TEST(opcua_session_read_write_browse) {
    using namespace controlcore::communication::opcua;
    AddressSpace space;
    const NodeId speed = NodeId::numeric_id(2, 1001);
    const NodeId setpoint = NodeId::numeric_id(2, 1002);
    space.add_variable(speed, "Speed", Variant::make_double(12.5), false);
    space.add_variable(setpoint, "Setpoint", Variant::make_double(0.0), true);
    Server server(space);
    Client client([&server](const std::vector<std::uint8_t>& request) {
        return server.handle(request);
    });
    CHECK(client.connect());
    CHECK(client.open_channel());
    CHECK(client.create_session());
    CHECK(client.activate_session());

    Variant value;
    CHECK(client.read(speed, value));
    CHECK(value.type == Variant::Type::Double);
    CHECK_NEAR(value.double_value, 12.5, 1e-12);
    CHECK(client.write(setpoint, Variant::make_double(33.0)));
    CHECK(client.read(setpoint, value));
    CHECK_NEAR(value.double_value, 33.0, 1e-12);
    CHECK(!client.write(speed, Variant::make_double(1.0)));
    CHECK(!client.read(NodeId::numeric_id(2, 9999), value));

    std::vector<NodeId> targets;
    CHECK(client.browse(speed, targets));
    CHECK(!targets.empty());
    CHECK(client.close_session());
    CHECK(server.request_count() >= 8);
}

TEST(modbus_tcp_runs_over_real_loopback_tcp) {
    ModbusRegisterBank bank(8, 4);
    bank.set_input(0, 111);
    bank.set_input(1, 222);
    ModbusTcpServer server(bank);
    TcpListener listener("127.0.0.1", 0);
    std::thread server_thread([&listener, &server] {
        auto connection = listener.accept_one();
        if (!connection.has_value()) return;
        while (true) {
            const auto request = connection->receive();
            if (!request.has_value()) break;
            if (!connection->send_all(server.handle(*request))) break;
        }
    });
    auto connection = tcp_connect("127.0.0.1", listener.port());
    CHECK(connection.has_value());
    ModbusTcpClient client([&connection](const std::vector<std::uint8_t>& request) {
        if (!connection->send_all(request)) return std::vector<std::uint8_t>{};
        const auto response = connection->receive();
        return response.value_or(std::vector<std::uint8_t>{});
    });
    std::vector<std::uint16_t> values;
    CHECK(client.read_input(0, 2, values));
    CHECK(values.size() == 2);
    CHECK(values[0] == 111);
    CHECK(values[1] == 222);
    CHECK(client.write_single(0, 77));
    CHECK(bank.holding(0) == 77);
    connection->close();
    server_thread.join();
}

TEST(opcua_runs_over_real_loopback_tcp) {
    using namespace controlcore::communication::opcua;
    AddressSpace space;
    const NodeId node = NodeId::numeric_id(2, 1);
    space.add_variable(node, "Speed", Variant::make_double(12.5), true);
    Server server(space);
    TcpListener listener("127.0.0.1", 0);
    std::thread server_thread([&listener, &server] {
        auto connection = listener.accept_one();
        if (!connection.has_value()) return;
        while (true) {
            const auto request = connection->receive();
            if (!request.has_value()) break;
            if (!connection->send_all(server.handle(*request))) break;
        }
    });
    auto connection = tcp_connect("127.0.0.1", listener.port());
    CHECK(connection.has_value());
    Client client([&connection](const std::vector<std::uint8_t>& request) {
        if (!connection->send_all(request)) return std::vector<std::uint8_t>{};
        const auto response = connection->receive();
        return response.value_or(std::vector<std::uint8_t>{});
    });
    CHECK(client.connect());
    CHECK(client.open_channel());
    CHECK(client.create_session());
    CHECK(client.activate_session());
    Variant value;
    CHECK(client.read(node, value));
    CHECK_NEAR(value.double_value, 12.5, 1e-12);
    CHECK(client.write(node, Variant::make_double(20.0)));
    CHECK(client.read(node, value));
    CHECK_NEAR(value.double_value, 20.0, 1e-12);
    CHECK(client.close_session());
    connection->close();
    server_thread.join();
}

TEST(profinet_controller_device_cyclic_interoperability) {
    ProfinetDeviceConfig device_config;
    device_config.frame_id = 0x8001;
    device_config.input_size = 4;
    device_config.output_size = 4;
    device_config.watchdog_ns = 20'000'000;
    device_config.safe_output = {0, 0, 0, 0};
    ProfinetIoDevice device(device_config);
    ProfinetControllerConfig controller_config;
    controller_config.frame_id = 0x8001;
    controller_config.output_size = 4;
    controller_config.input_size = 4;
    controller_config.watchdog_ns = 20'000'000;
    ProfinetIoController controller(controller_config);
    ProfinetVirtualNetwork network(controller, device);
    controller.output_image() = {1, 2, 3, 4};
    device.input_image() = {9, 8, 7, 6};
    CHECK(network.exchange(1'000'000));
    CHECK(device.output_image() == controller.output_image());
    CHECK(controller.input_image() == device.input_image());
    CHECK(controller.data_valid());
    CHECK(device.data_valid());
    const ProfinetDcpMessage dcp = network.commission(
        "plc-controlcore", Ipv4Address::parse("192.168.1.20"),
        Ipv4Address::parse("255.255.255.0"),
        Ipv4Address::parse("192.168.1.1"));
    CHECK(dcp.station_name == "plc-controlcore");
    CHECK(dcp.ip.to_string() == "192.168.1.20");
    controller.tick(40'000'000);
    CHECK(!controller.data_valid());
}

TEST(opcua_rejects_unsupported_service) {
    using namespace controlcore::communication::opcua;
    AddressSpace space;
    Server server(space);
    Message request;
    request.type = "XYZ";
    request.body = {1, 2, 3};
    CHECK(server.handle(request.encode()).empty());
}

int main() {
    for (const TestCase& test : registry()) {
        try {
            test.fn();
        } catch (const std::exception& error) {
            std::cerr << "EXCEPTION in " << test.name << ": " << error.what()
                      << "\n";
            ++g_failures;
        }
    }
    std::cout << registry().size() << " cases, " << g_checks
              << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
