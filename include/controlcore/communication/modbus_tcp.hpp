#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::communication {

// Modbus TCP application data unit: MBAP header followed by the Modbus PDU.
struct ModbusTcpAdu {
    std::uint16_t transaction_id = 0;
    std::uint16_t protocol_id = 0;
    std::uint8_t unit_id = 1;
    std::vector<std::uint8_t> pdu;

    [[nodiscard]] std::vector<std::uint8_t> encode() const {
        if (pdu.size() > 253) {
            throw std::invalid_argument("Modbus PDU exceeds 253 bytes");
        }
        const std::uint16_t length =
            static_cast<std::uint16_t>(1 + pdu.size());
        std::vector<std::uint8_t> result(7 + pdu.size(), 0);
        result[0] = static_cast<std::uint8_t>(transaction_id >> 8);
        result[1] = static_cast<std::uint8_t>(transaction_id & 0xFF);
        result[2] = static_cast<std::uint8_t>(protocol_id >> 8);
        result[3] = static_cast<std::uint8_t>(protocol_id & 0xFF);
        result[4] = static_cast<std::uint8_t>(length >> 8);
        result[5] = static_cast<std::uint8_t>(length & 0xFF);
        result[6] = unit_id;
        std::copy(pdu.begin(), pdu.end(), result.begin() + 7);
        return result;
    }

    [[nodiscard]] static ModbusTcpAdu decode(
        const std::vector<std::uint8_t>& bytes) {
        if (bytes.size() < 8) {
            throw std::invalid_argument("Modbus TCP frame too short");
        }
        ModbusTcpAdu result;
        result.transaction_id =
            static_cast<std::uint16_t>((bytes[0] << 8) | bytes[1]);
        result.protocol_id =
            static_cast<std::uint16_t>((bytes[2] << 8) | bytes[3]);
        if (result.protocol_id != 0) {
            throw std::invalid_argument("Modbus TCP protocol id must be zero");
        }
        const std::uint16_t length =
            static_cast<std::uint16_t>((bytes[4] << 8) | bytes[5]);
        if (length < 2 || bytes.size() != static_cast<std::size_t>(6 + length)) {
            throw std::invalid_argument("Modbus TCP length mismatch");
        }
        result.unit_id = bytes[6];
        result.pdu.assign(bytes.begin() + 7, bytes.end());
        return result;
    }
};

enum class ModbusException : std::uint8_t {
    None = 0,
    IllegalFunction = 1,
    IllegalDataAddress = 2,
    IllegalDataValue = 3,
    ServerDeviceFailure = 4
};

[[nodiscard]] inline const char* modbus_exception_name(
    ModbusException value) noexcept {
    switch (value) {
        case ModbusException::None: return "none";
        case ModbusException::IllegalFunction: return "illegal_function";
        case ModbusException::IllegalDataAddress: return "illegal_data_address";
        case ModbusException::IllegalDataValue: return "illegal_data_value";
        case ModbusException::ServerDeviceFailure: return "server_failure";
    }
    return "unknown";
}

// Register bank shared by the Modbus TCP server and the application layer.
// Holding registers are writable; input registers are read-only.
class ModbusRegisterBank {
public:
    ModbusRegisterBank(std::size_t holding_size = 64,
                       std::size_t input_size = 64)
        : holding_(holding_size, 0), input_(input_size, 0) {}

    [[nodiscard]] std::size_t holding_size() const noexcept {
        return holding_.size();
    }
    [[nodiscard]] std::size_t input_size() const noexcept {
        return input_.size();
    }
    [[nodiscard]] std::uint16_t holding(std::uint16_t address) const {
        return holding_.at(address);
    }
    void set_holding(std::uint16_t address, std::uint16_t value) {
        holding_.at(address) = value;
    }
    [[nodiscard]] std::uint16_t input(std::uint16_t address) const {
        return input_.at(address);
    }
    void set_input(std::uint16_t address, std::uint16_t value) {
        input_.at(address) = value;
    }

private:
    std::vector<std::uint16_t> holding_;
    std::vector<std::uint16_t> input_;
};

// Modbus TCP server. It executes the protocol PDU; the transport is supplied
// by the caller (loopback in the virtual phase, TCP socket in the laboratory).
class ModbusTcpServer {
public:
    explicit ModbusTcpServer(ModbusRegisterBank& bank) : bank_(&bank) {}

    [[nodiscard]] std::vector<std::uint8_t> handle(
        const std::vector<std::uint8_t>& request) {
        ModbusTcpAdu adu;
        try {
            adu = ModbusTcpAdu::decode(request);
        } catch (const std::exception&) {
            return {};
        }
        if (adu.pdu.empty()) return {};
        const std::uint8_t function = adu.pdu[0];
        std::vector<std::uint8_t> response_pdu;
        switch (function) {
            case 0x03:
                response_pdu = read_registers(adu.pdu, true);
                break;
            case 0x04:
                response_pdu = read_registers(adu.pdu, false);
                break;
            case 0x06:
                response_pdu = write_single(adu.pdu);
                break;
            case 0x10:
                response_pdu = write_multiple(adu.pdu);
                break;
            default:
                response_pdu = exception_pdu(function,
                                             ModbusException::IllegalFunction);
                break;
        }
        ModbusTcpAdu response;
        response.transaction_id = adu.transaction_id;
        response.protocol_id = 0;
        response.unit_id = adu.unit_id;
        response.pdu = std::move(response_pdu);
        return response.encode();
    }

    [[nodiscard]] std::uint64_t request_count() const noexcept {
        return requests_;
    }

private:
    [[nodiscard]] static std::vector<std::uint8_t> exception_pdu(
        std::uint8_t function, ModbusException code) {
        return {static_cast<std::uint8_t>(function | 0x80),
                static_cast<std::uint8_t>(code)};
    }

    [[nodiscard]] static std::uint16_t word(const std::vector<std::uint8_t>& pdu,
                                            std::size_t index) {
        return static_cast<std::uint16_t>((pdu[index] << 8) | pdu[index + 1]);
    }

    [[nodiscard]] std::vector<std::uint8_t> read_registers(
        const std::vector<std::uint8_t>& pdu, bool holding) {
        ++requests_;
        if (pdu.size() != 5) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataValue);
        }
        const std::uint16_t start = word(pdu, 1);
        const std::uint16_t quantity = word(pdu, 3);
        if (quantity < 1 || quantity > 125) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataValue);
        }
        const std::size_t size =
            holding ? bank_->holding_size() : bank_->input_size();
        if (static_cast<std::size_t>(start) + quantity > size) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataAddress);
        }
        std::vector<std::uint8_t> response;
        response.push_back(pdu[0]);
        response.push_back(static_cast<std::uint8_t>(quantity * 2));
        for (std::uint16_t i = 0; i < quantity; ++i) {
            const std::uint16_t value =
                holding ? bank_->holding(static_cast<std::uint16_t>(start + i))
                        : bank_->input(static_cast<std::uint16_t>(start + i));
            response.push_back(static_cast<std::uint8_t>(value >> 8));
            response.push_back(static_cast<std::uint8_t>(value & 0xFF));
        }
        return response;
    }

    [[nodiscard]] std::vector<std::uint8_t> write_single(
        const std::vector<std::uint8_t>& pdu) {
        ++requests_;
        if (pdu.size() != 5) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataValue);
        }
        const std::uint16_t address = word(pdu, 1);
        if (address >= bank_->holding_size()) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataAddress);
        }
        bank_->set_holding(address, word(pdu, 3));
        return pdu;
    }

    [[nodiscard]] std::vector<std::uint8_t> write_multiple(
        const std::vector<std::uint8_t>& pdu) {
        ++requests_;
        if (pdu.size() < 6) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataValue);
        }
        const std::uint16_t start = word(pdu, 1);
        const std::uint16_t quantity = word(pdu, 3);
        const std::uint8_t byte_count = pdu[5];
        if (quantity < 1 || quantity > 123 ||
            byte_count != quantity * 2 || pdu.size() != 6 + byte_count) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataValue);
        }
        if (static_cast<std::size_t>(start) + quantity >
            bank_->holding_size()) {
            return exception_pdu(pdu[0], ModbusException::IllegalDataAddress);
        }
        for (std::uint16_t i = 0; i < quantity; ++i) {
            bank_->set_holding(static_cast<std::uint16_t>(start + i),
                               word(pdu, 6 + 2 * static_cast<std::size_t>(i)));
        }
        return {pdu[0], pdu[1], pdu[2], pdu[3], pdu[4]};
    }

    ModbusRegisterBank* bank_;
    std::uint64_t requests_ = 0;
};

using ModbusTcpTransport =
    std::function<std::vector<std::uint8_t>(const std::vector<std::uint8_t>&)>;

// Modbus TCP client. It validates transaction identity, unit identity, function
// echo and exception responses; it never invents register values.
class ModbusTcpClient {
public:
    ModbusTcpClient(ModbusTcpTransport transport, std::uint8_t unit_id = 1)
        : transport_(std::move(transport)), unit_id_(unit_id) {
        if (!transport_) {
            throw std::invalid_argument("Modbus TCP transport is null");
        }
    }

    [[nodiscard]] bool read_holding(std::uint16_t address,
                                    std::uint16_t quantity,
                                    std::vector<std::uint16_t>& values) {
        return read(0x03, address, quantity, values);
    }

    [[nodiscard]] bool read_input(std::uint16_t address,
                                  std::uint16_t quantity,
                                  std::vector<std::uint16_t>& values) {
        return read(0x04, address, quantity, values);
    }

    [[nodiscard]] bool write_single(std::uint16_t address,
                                    std::uint16_t value) {
        std::vector<std::uint8_t> pdu = {
            0x06, static_cast<std::uint8_t>(address >> 8),
            static_cast<std::uint8_t>(address & 0xFF),
            static_cast<std::uint8_t>(value >> 8),
            static_cast<std::uint8_t>(value & 0xFF)};
        const auto response = transact(pdu);
        if (!response.has_value() || response->size() != 5) return false;
        return (*response)[0] == 0x06;
    }

    [[nodiscard]] bool write_multiple(
        std::uint16_t address, const std::vector<std::uint16_t>& values) {
        if (values.empty() || values.size() > 123) return false;
        std::vector<std::uint8_t> pdu;
        pdu.push_back(0x10);
        pdu.push_back(static_cast<std::uint8_t>(address >> 8));
        pdu.push_back(static_cast<std::uint8_t>(address & 0xFF));
        const std::uint16_t quantity =
            static_cast<std::uint16_t>(values.size());
        pdu.push_back(static_cast<std::uint8_t>(quantity >> 8));
        pdu.push_back(static_cast<std::uint8_t>(quantity & 0xFF));
        pdu.push_back(static_cast<std::uint8_t>(quantity * 2));
        for (std::uint16_t value : values) {
            pdu.push_back(static_cast<std::uint8_t>(value >> 8));
            pdu.push_back(static_cast<std::uint8_t>(value & 0xFF));
        }
        const auto response = transact(pdu);
        return response.has_value() && response->size() == 5 &&
               (*response)[0] == 0x10;
    }

    [[nodiscard]] ModbusException last_exception() const noexcept {
        return exception_;
    }

private:
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> transact(
        const std::vector<std::uint8_t>& pdu) {
        ModbusTcpAdu request;
        request.transaction_id = next_transaction_++;
        request.unit_id = unit_id_;
        request.pdu = pdu;
        const std::vector<std::uint8_t> bytes =
            transport_(request.encode());
        if (bytes.empty()) return std::nullopt;
        ModbusTcpAdu response;
        try {
            response = ModbusTcpAdu::decode(bytes);
        } catch (const std::exception&) {
            return std::nullopt;
        }
        if (response.transaction_id != request.transaction_id ||
            response.unit_id != request.unit_id || response.pdu.empty()) {
            return std::nullopt;
        }
        if (response.pdu[0] == (pdu[0] | 0x80)) {
            exception_ = static_cast<ModbusException>(response.pdu[1]);
            return std::nullopt;
        }
        if (response.pdu[0] != pdu[0]) return std::nullopt;
        exception_ = ModbusException::None;
        return response.pdu;
    }

    [[nodiscard]] bool read(std::uint8_t function, std::uint16_t address,
                            std::uint16_t quantity,
                            std::vector<std::uint16_t>& values) {
        if (quantity < 1 || quantity > 125) return false;
        std::vector<std::uint8_t> pdu = {
            function, static_cast<std::uint8_t>(address >> 8),
            static_cast<std::uint8_t>(address & 0xFF),
            static_cast<std::uint8_t>(quantity >> 8),
            static_cast<std::uint8_t>(quantity & 0xFF)};
        const auto response = transact(pdu);
        if (!response.has_value() || response->size() != 2 + quantity * 2) {
            return false;
        }
        values.clear();
        for (std::uint16_t i = 0; i < quantity; ++i) {
            values.push_back(static_cast<std::uint16_t>(
                ((*response)[2 + 2 * i] << 8) |
                (*response)[3 + 2 * i]));
        }
        return true;
    }

    ModbusTcpTransport transport_;
    std::uint8_t unit_id_;
    std::uint16_t next_transaction_ = 1;
    ModbusException exception_ = ModbusException::None;
};

}  // namespace controlcore::communication
