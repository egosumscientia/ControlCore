#pragma once

#include "controlcore/drivers/common/transport.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

namespace controlcore::drivers::modbus {

// Modbus RTU over RS-485, as approved in ADR-004 and
// docs/02-arquitectura/interfaces-comunicaciones.md: 115200 8E1, CRC-16,
// functions 0x03/0x04/0x06/0x10, slave 1, 50 ms response timeout and three
// attempts. Modbus is not a safety function.

constexpr std::size_t kMaxAdu = 256;
constexpr std::uint16_t kMaxReadRegisters = 125;
constexpr std::uint16_t kMaxWriteRegisters = 123;
constexpr std::uint8_t kExceptionFlag = 0x80;

enum class Function : std::uint8_t {
    ReadHoldingRegisters = 0x03,
    ReadInputRegisters = 0x04,
    WriteSingleRegister = 0x06,
    WriteMultipleRegisters = 0x10
};

enum class ExceptionCode : std::uint8_t {
    None = 0,
    IllegalFunction = 1,
    IllegalDataAddress = 2,
    IllegalDataValue = 3,
    SlaveDeviceFailure = 4
};

// CRC-16/MODBUS (polynomial 0xA001, initial value 0xFFFF), transmitted low
// byte first.
[[nodiscard]] inline std::uint16_t crc16(const std::uint8_t* data,
                                         std::size_t size) noexcept {
    std::uint16_t crc = 0xFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1u) != 0u
                      ? static_cast<std::uint16_t>((crc >> 1u) ^ 0xA001u)
                      : static_cast<std::uint16_t>(crc >> 1u);
        }
    }
    return crc;
}

[[nodiscard]] inline std::uint16_t crc16(const std::vector<std::uint8_t>& data)
    noexcept {
    return crc16(data.data(), data.size());
}

// Approved ControlCore register map. Signed values use two's complement.
namespace controlcore_map {

enum class Input : std::uint16_t {
    State = 0,
    Fault = 1,
    SpeedRpm = 2,
    ReferenceRpm = 3,
    Current = 4,       // 0.01 A
    Voltage = 5,       // 0.01 V
    Temperature = 6,   // 0.1 degC
    Duty = 7,          // 0.01 %
    Sequence = 8
};

enum class Holding : std::uint16_t {
    Command = 0,
    ReferenceRpm = 1,
    Acceleration = 2,
    Deceleration = 3,
    Mode = 4
};

inline constexpr std::size_t kInputCount = 9;
inline constexpr std::size_t kHoldingCount = 5;

[[nodiscard]] constexpr std::uint16_t encode_signed(
    std::int16_t value) noexcept {
    return static_cast<std::uint16_t>(value);
}

[[nodiscard]] constexpr std::int16_t decode_signed(
    std::uint16_t value) noexcept {
    return static_cast<std::int16_t>(value);
}

}  // namespace controlcore_map

// Register access required by a Modbus slave. Holding registers are writable
// only when writable_holding() agrees; this allows a slave to reject an
// invalid range before applying any write.
class RegisterTable {
public:
    virtual ~RegisterTable() = default;
    virtual bool read_input(std::uint16_t address, std::uint16_t& value) = 0;
    virtual bool read_holding(std::uint16_t address, std::uint16_t& value) = 0;
    [[nodiscard]] virtual bool writable_holding(
        std::uint16_t address) const = 0;
    virtual bool write_holding(std::uint16_t address,
                               std::uint16_t value) = 0;
};

class MemoryRegisterTable final : public RegisterTable {
public:
    MemoryRegisterTable(std::size_t input_count, std::size_t holding_count)
        : input_(input_count, 0), holding_(holding_count, 0) {}

    bool read_input(std::uint16_t address,
                    std::uint16_t& value) override {
        if (address >= input_.size()) return false;
        value = input_[address];
        return true;
    }

    bool read_holding(std::uint16_t address,
                      std::uint16_t& value) override {
        if (address >= holding_.size()) return false;
        value = holding_[address];
        return true;
    }

    [[nodiscard]] bool writable_holding(
        std::uint16_t address) const override {
        return address < holding_.size();
    }

    bool write_holding(std::uint16_t address,
                       std::uint16_t value) override {
        if (address >= holding_.size()) return false;
        holding_[address] = value;
        return true;
    }

    bool set_input(std::uint16_t address, std::uint16_t value) {
        if (address >= input_.size()) return false;
        input_[address] = value;
        return true;
    }

    bool set_holding(std::uint16_t address, std::uint16_t value) {
        return write_holding(address, value);
    }

private:
    std::vector<std::uint16_t> input_;
    std::vector<std::uint16_t> holding_;
};

struct ModbusMasterConfig {
    std::uint64_t response_timeout_ns = 50'000'000;
    int max_attempts = 3;

    void validate() const {
        if (response_timeout_ns == 0) {
            throw std::invalid_argument(
                "Modbus response timeout must be positive");
        }
        if (max_attempts < 1) {
            throw std::invalid_argument(
                "Modbus attempt count must be positive");
        }
    }
};

enum class TransactionState { Idle, Sending, Waiting, Complete, Failed };

enum class ModbusError {
    None,
    Timeout,
    Crc,
    InvalidResponse,
    ExceptionResponse,
    Channel
};

[[nodiscard]] inline std::uint16_t read_u16(const std::uint8_t* bytes)
    noexcept {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[0]) << 8u) | bytes[1]);
}

inline void append_u16(std::vector<std::uint8_t>& frame,
                       std::uint16_t value) {
    frame.push_back(static_cast<std::uint8_t>(value >> 8u));
    frame.push_back(static_cast<std::uint8_t>(value & 0xFFu));
}

inline void append_crc(std::vector<std::uint8_t>& frame) {
    const std::uint16_t crc = crc16(frame);
    frame.push_back(static_cast<std::uint8_t>(crc & 0xFFu));
    frame.push_back(static_cast<std::uint8_t>(crc >> 8u));
}

[[nodiscard]] inline bool valid_crc(
    const std::vector<std::uint8_t>& frame) noexcept {
    if (frame.size() < 4) return false;
    const std::uint16_t crc = crc16(frame.data(), frame.size() - 2);
    return frame[frame.size() - 2] == (crc & 0xFFu) &&
           frame[frame.size() - 1] == (crc >> 8u);
}

// Asynchronous Modbus RTU master. begin_*() builds the request; poll() streams
// it through the ByteChannel, waits for the response, validates the CRC and
// retries on timeout, CRC or transport errors. Exceptions are delivered as a
// valid response (state Complete) with error ExceptionResponse.
class ModbusRtuMaster {
public:
    explicit ModbusRtuMaster(ModbusMasterConfig config = {})
        : config_(std::move(config)) {
        config_.validate();
    }

    DriverError begin_read_input_registers(std::uint8_t unit,
                                           std::uint16_t address,
                                           std::uint16_t count) {
        return begin_read(unit, Function::ReadInputRegisters, address, count);
    }

    DriverError begin_read_holding_registers(std::uint8_t unit,
                                             std::uint16_t address,
                                             std::uint16_t count) {
        return begin_read(unit, Function::ReadHoldingRegisters, address,
                          count);
    }

    DriverError begin_write_single_register(std::uint8_t unit,
                                            std::uint16_t address,
                                            std::uint16_t value) {
        const DriverError state = ready();
        if (state != DriverError::None) return state;
        if (unit < 1 || unit > 247) return DriverError::InvalidArgument;
        request_unit_ = unit;
        request_function_ = static_cast<std::uint8_t>(
            Function::WriteSingleRegister);
        request_address_ = address;
        request_quantity_ = 1;
        request_value_ = value;
        frame_.clear();
        frame_.push_back(unit);
        frame_.push_back(request_function_);
        append_u16(frame_, address);
        append_u16(frame_, value);
        append_crc(frame_);
        begin_transaction();
        return DriverError::None;
    }

    DriverError begin_write_multiple_registers(
        std::uint8_t unit, std::uint16_t address,
        const std::uint16_t* values, std::uint16_t count) {
        const DriverError state = ready();
        if (state != DriverError::None) return state;
        if (unit < 1 || unit > 247) return DriverError::InvalidArgument;
        if (values == nullptr || count < 1 ||
            count > kMaxWriteRegisters) {
            return DriverError::InvalidArgument;
        }
        request_unit_ = unit;
        request_function_ = static_cast<std::uint8_t>(
            Function::WriteMultipleRegisters);
        request_address_ = address;
        request_quantity_ = count;
        request_value_ = 0;
        frame_.clear();
        frame_.push_back(unit);
        frame_.push_back(request_function_);
        append_u16(frame_, address);
        append_u16(frame_, count);
        frame_.push_back(static_cast<std::uint8_t>(count * 2u));
        for (std::uint16_t i = 0; i < count; ++i) {
            append_u16(frame_, values[i]);
        }
        if (frame_.size() + 2 > kMaxAdu) {
            return DriverError::OutOfRange;
        }
        append_crc(frame_);
        begin_transaction();
        return DriverError::None;
    }

    void poll(ByteChannel& channel, DriverTimeNs now_ns) {
        if (state_ == TransactionState::Sending) {
            while (tx_index_ < frame_.size()) {
                const DriverError error =
                    channel.write_byte(frame_[tx_index_]);
                if (error == DriverError::None) {
                    ++tx_index_;
                    continue;
                }
                if (error == DriverError::Busy ||
                    error == DriverError::NotReady) {
                    return;
                }
                retry(ModbusError::Channel, channel);
                return;
            }
            if (!channel.tx_idle()) return;
            state_ = TransactionState::Waiting;
            deadline_ns_ = now_ns + config_.response_timeout_ns;
            return;
        }
        if (state_ != TransactionState::Waiting) return;

        std::uint8_t byte = 0;
        while (true) {
            const DriverError error = channel.read_byte(byte);
            if (error == DriverError::None) {
                if (rx_.size() >= kMaxAdu) {
                    retry(ModbusError::InvalidResponse, channel);
                    return;
                }
                rx_.push_back(byte);
                continue;
            }
            if (error == DriverError::NotReady) break;
            retry(ModbusError::Channel, channel);
            return;
        }

        if (channel.error() != DriverError::None) {
            retry(ModbusError::Channel, channel);
            return;
        }
        if (try_parse(channel)) return;
        if (now_ns >= deadline_ns_) retry(ModbusError::Timeout, channel);
    }

    [[nodiscard]] TransactionState state() const noexcept { return state_; }
    [[nodiscard]] ModbusError error() const noexcept { return error_; }
    [[nodiscard]] ExceptionCode exception() const noexcept {
        return exception_;
    }
    [[nodiscard]] int attempts() const noexcept { return attempts_; }
    [[nodiscard]] const std::vector<std::uint16_t>& registers() const noexcept {
        return response_.registers;
    }

    void reset() noexcept {
        state_ = TransactionState::Idle;
        error_ = ModbusError::None;
        exception_ = ExceptionCode::None;
        attempts_ = 0;
        tx_index_ = 0;
        rx_.clear();
        response_.registers.clear();
    }

private:
    struct Response {
        std::vector<std::uint16_t> registers;
    };

    [[nodiscard]] DriverError ready() const noexcept {
        if (state_ == TransactionState::Sending ||
            state_ == TransactionState::Waiting) {
            return DriverError::Busy;
        }
        return DriverError::None;
    }

    DriverError begin_read(std::uint8_t unit, Function function,
                           std::uint16_t address, std::uint16_t count) {
        const DriverError state = ready();
        if (state != DriverError::None) return state;
        if (unit < 1 || unit > 247 || count < 1 ||
            count > kMaxReadRegisters) {
            return DriverError::InvalidArgument;
        }
        request_unit_ = unit;
        request_function_ = static_cast<std::uint8_t>(function);
        request_address_ = address;
        request_quantity_ = count;
        request_value_ = 0;
        frame_.clear();
        frame_.push_back(unit);
        frame_.push_back(request_function_);
        append_u16(frame_, address);
        append_u16(frame_, count);
        append_crc(frame_);
        begin_transaction();
        return DriverError::None;
    }

    void begin_transaction() noexcept {
        state_ = TransactionState::Sending;
        error_ = ModbusError::None;
        exception_ = ExceptionCode::None;
        attempts_ = 1;
        tx_index_ = 0;
        rx_.clear();
        response_.registers.clear();
    }

    void retry(ModbusError reason, ByteChannel& channel) {
        channel.clear_error();
        if (attempts_ >= config_.max_attempts) {
            state_ = TransactionState::Failed;
            error_ = reason;
            return;
        }
        ++attempts_;
        rx_.clear();
        tx_index_ = 0;
        state_ = TransactionState::Sending;
    }

    [[nodiscard]] bool parse_registers(std::size_t data_index,
                                       std::size_t count) {
        if (data_index + count * 2 > rx_.size()) return false;
        response_.registers.clear();
        for (std::size_t i = 0; i < count; ++i) {
            response_.registers.push_back(
                read_u16(rx_.data() + data_index + i * 2));
        }
        return true;
    }

    bool try_parse(ByteChannel& channel) {
        if (rx_.size() < 2) return false;
        if (rx_[0] != request_unit_) {
            retry(ModbusError::InvalidResponse, channel);
            return true;
        }
        const std::uint8_t function = rx_[1];
        if ((function & kExceptionFlag) != 0u) {
            if (rx_.size() < 5) return false;
            if (rx_.size() > 5 || !valid_crc(rx_)) {
                retry(rx_.size() > 5 ? ModbusError::InvalidResponse
                                     : ModbusError::Crc,
                      channel);
                return true;
            }
            if ((function & static_cast<std::uint8_t>(~kExceptionFlag)) !=
                request_function_) {
                retry(ModbusError::InvalidResponse, channel);
                return true;
            }
            exception_ = static_cast<ExceptionCode>(rx_[2]);
            error_ = ModbusError::ExceptionResponse;
            state_ = TransactionState::Complete;
            return true;
        }
        if (function != request_function_) {
            retry(ModbusError::InvalidResponse, channel);
            return true;
        }

        std::size_t expected = 8;
        if (function == static_cast<std::uint8_t>(
                            Function::ReadHoldingRegisters) ||
            function == static_cast<std::uint8_t>(
                            Function::ReadInputRegisters)) {
            if (rx_.size() < 3) return false;
            if (rx_[2] != request_quantity_ * 2u) {
                retry(ModbusError::InvalidResponse, channel);
                return true;
            }
            expected = 5u + rx_[2];
        }
        if (rx_.size() < expected) return false;
        if (rx_.size() > expected) {
            retry(ModbusError::InvalidResponse, channel);
            return true;
        }
        if (!valid_crc(rx_)) {
            retry(ModbusError::Crc, channel);
            return true;
        }

        if (function == static_cast<std::uint8_t>(
                            Function::ReadHoldingRegisters) ||
            function == static_cast<std::uint8_t>(
                            Function::ReadInputRegisters)) {
            if (!parse_registers(3, request_quantity_)) {
                retry(ModbusError::InvalidResponse, channel);
                return true;
            }
        } else if (read_u16(rx_.data() + 2) != request_address_ ||
                   (function == static_cast<std::uint8_t>(
                                    Function::WriteSingleRegister) &&
                    read_u16(rx_.data() + 4) != request_value_) ||
                   (function == static_cast<std::uint8_t>(
                                    Function::WriteMultipleRegisters) &&
                    read_u16(rx_.data() + 4) != request_quantity_)) {
            retry(ModbusError::InvalidResponse, channel);
            return true;
        }
        error_ = ModbusError::None;
        state_ = TransactionState::Complete;
        return true;
    }

    ModbusMasterConfig config_;
    TransactionState state_ = TransactionState::Idle;
    ModbusError error_ = ModbusError::None;
    ExceptionCode exception_ = ExceptionCode::None;
    int attempts_ = 0;
    std::uint8_t request_unit_ = 1;
    std::uint8_t request_function_ = 0;
    std::uint16_t request_address_ = 0;
    std::uint16_t request_quantity_ = 0;
    std::uint16_t request_value_ = 0;
    std::vector<std::uint8_t> frame_;
    std::vector<std::uint8_t> rx_;
    Response response_;
    std::size_t tx_index_ = 0;
    DriverTimeNs deadline_ns_ = 0;
};

struct ModbusSlaveConfig {
    // Modbus over serial line uses a fixed 1.750 ms inter-frame silence above
    // 19200 baud. It is configurable for explicit, testable behavior.
    std::uint64_t inter_frame_gap_ns = 1'750'000;
    std::size_t max_adu = kMaxAdu;

    void validate() const {
        if (inter_frame_gap_ns == 0) {
            throw std::invalid_argument(
                "Modbus inter-frame gap must be positive");
        }
        if (max_adu < 8 || max_adu > kMaxAdu) {
            throw std::invalid_argument(
                "Modbus maximum ADU must be 8..256 bytes");
        }
    }
};

// Asynchronous Modbus RTU slave. Known request functions are framed by their
// expected length; unknown functions are framed by the RTU silent interval.
// Invalid CRC and frames for other slaves are discarded without a response.
// Broadcast writes are applied but never answered.
class ModbusRtuSlave {
public:
    ModbusRtuSlave(std::uint8_t unit, RegisterTable& table,
                   ModbusSlaveConfig config = {})
        : unit_(unit), table_(table), config_(std::move(config)) {
        config_.validate();
    }

    void poll(ByteChannel& channel, DriverTimeNs now_ns) {
        pump_tx(channel);
        std::uint8_t byte = 0;
        while (true) {
            const DriverError error = channel.read_byte(byte);
            if (error == DriverError::None) {
                if (!rx_.empty() &&
                    now_ns - last_rx_ns_ >= config_.inter_frame_gap_ns) {
                    process_frame();
                }
                rx_.push_back(byte);
                last_rx_ns_ = now_ns;
                if (rx_.size() > config_.max_adu) {
                    rx_.clear();
                    ++ignored_frames_;
                    continue;
                }
                const std::size_t expected = expected_request_length();
                if (expected != 0 && rx_.size() == expected) {
                    process_frame();
                }
                continue;
            }
            if (error == DriverError::NotReady) break;
            rx_.clear();
            ++ignored_frames_;
            break;
        }
        if (!rx_.empty() &&
            now_ns - last_rx_ns_ >= config_.inter_frame_gap_ns) {
            process_frame();
        }
        pump_tx(channel);
    }

    void reset() noexcept {
        rx_.clear();
        tx_.clear();
        last_rx_ns_ = 0;
        frames_processed_ = 0;
        responses_queued_ = 0;
        crc_errors_ = 0;
        ignored_frames_ = 0;
    }

    [[nodiscard]] std::uint32_t frames_processed() const noexcept {
        return frames_processed_;
    }
    [[nodiscard]] std::uint32_t responses_queued() const noexcept {
        return responses_queued_;
    }
    [[nodiscard]] std::uint32_t crc_errors() const noexcept {
        return crc_errors_;
    }
    [[nodiscard]] std::uint32_t ignored_frames() const noexcept {
        return ignored_frames_;
    }

private:
    [[nodiscard]] std::size_t expected_request_length() const noexcept {
        if (rx_.size() < 2) return 0;
        const std::uint8_t function = rx_[1];
        if (function == static_cast<std::uint8_t>(
                            Function::ReadHoldingRegisters) ||
            function == static_cast<std::uint8_t>(
                            Function::ReadInputRegisters) ||
            function == static_cast<std::uint8_t>(
                            Function::WriteSingleRegister)) {
            return 8;
        }
        if (function == static_cast<std::uint8_t>(
                            Function::WriteMultipleRegisters)) {
            if (rx_.size() < 7) return 0;
            return 9u + rx_[6];
        }
        return 0;
    }

    void process_frame() {
        if (rx_.empty()) return;
        std::vector<std::uint8_t> frame;
        frame.swap(rx_);
        if (frame.size() < 4) {
            ++ignored_frames_;
            return;
        }
        if (!valid_crc(frame)) {
            ++crc_errors_;
            ++ignored_frames_;
            return;
        }
        const std::uint8_t unit = frame[0];
        if (unit != unit_ && unit != 0) {
            ++ignored_frames_;
            return;
        }
        ++frames_processed_;

        std::vector<std::uint8_t> response;
        response.push_back(unit);
        const bool answered = build_response(frame, response);
        if (answered && unit != 0) {
            append_crc(response);
            tx_.insert(tx_.end(), response.begin(), response.end());
            ++responses_queued_;
        }
    }

    void append_exception(std::vector<std::uint8_t>& response,
                          std::uint8_t function, ExceptionCode code) const {
        response.push_back(static_cast<std::uint8_t>(function | kExceptionFlag));
        response.push_back(static_cast<std::uint8_t>(code));
    }

    bool build_response(const std::vector<std::uint8_t>& frame,
                        std::vector<std::uint8_t>& response) {
        const std::uint8_t function = frame[1];
        if (function == static_cast<std::uint8_t>(
                            Function::ReadHoldingRegisters) ||
            function == static_cast<std::uint8_t>(
                            Function::ReadInputRegisters)) {
            if (frame.size() != 8) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataValue);
                return true;
            }
            const std::uint16_t address = read_u16(frame.data() + 2);
            const std::uint16_t count = read_u16(frame.data() + 4);
            if (count < 1 || count > kMaxReadRegisters) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataValue);
                return true;
            }
            if (static_cast<std::uint32_t>(address) + count > 0x1'0000u) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataAddress);
                return true;
            }
            std::vector<std::uint16_t> values;
            values.reserve(count);
            for (std::uint16_t i = 0; i < count; ++i) {
                std::uint16_t value = 0;
                const bool ok =
                    function == static_cast<std::uint8_t>(
                                    Function::ReadHoldingRegisters)
                        ? table_.read_holding(
                              static_cast<std::uint16_t>(address + i), value)
                        : table_.read_input(
                              static_cast<std::uint16_t>(address + i), value);
                if (!ok) {
                    append_exception(response, function,
                                     ExceptionCode::IllegalDataAddress);
                    return true;
                }
                values.push_back(value);
            }
            response.push_back(function);
            response.push_back(static_cast<std::uint8_t>(count * 2u));
            for (std::uint16_t value : values) append_u16(response, value);
            return true;
        }

        if (function == static_cast<std::uint8_t>(
                            Function::WriteSingleRegister)) {
            if (frame.size() != 8) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataValue);
                return true;
            }
            const std::uint16_t address = read_u16(frame.data() + 2);
            const std::uint16_t value = read_u16(frame.data() + 4);
            if (!table_.writable_holding(address)) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataAddress);
                return true;
            }
            if (!table_.write_holding(address, value)) {
                append_exception(response, function,
                                 ExceptionCode::SlaveDeviceFailure);
                return true;
            }
            response.insert(response.end(), frame.begin() + 1,
                            frame.begin() + 6);
            return true;
        }

        if (function == static_cast<std::uint8_t>(
                            Function::WriteMultipleRegisters)) {
            if (frame.size() < 9) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataValue);
                return true;
            }
            const std::uint16_t address = read_u16(frame.data() + 2);
            const std::uint16_t count = read_u16(frame.data() + 4);
            const std::uint8_t byte_count = frame[6];
            if (count < 1 || count > kMaxWriteRegisters ||
                byte_count != count * 2u ||
                frame.size() != 9u + byte_count) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataValue);
                return true;
            }
            if (static_cast<std::uint32_t>(address) + count > 0x1'0000u) {
                append_exception(response, function,
                                 ExceptionCode::IllegalDataAddress);
                return true;
            }
            for (std::uint16_t i = 0; i < count; ++i) {
                if (!table_.writable_holding(
                        static_cast<std::uint16_t>(address + i))) {
                    append_exception(response, function,
                                     ExceptionCode::IllegalDataAddress);
                    return true;
                }
            }
            for (std::uint16_t i = 0; i < count; ++i) {
                const std::uint16_t value = read_u16(frame.data() + 7 + i * 2);
                if (!table_.write_holding(
                        static_cast<std::uint16_t>(address + i), value)) {
                    append_exception(response, function,
                                     ExceptionCode::SlaveDeviceFailure);
                    return true;
                }
            }
            response.push_back(function);
            append_u16(response, address);
            append_u16(response, count);
            return true;
        }

        append_exception(response, function, ExceptionCode::IllegalFunction);
        return true;
    }

    void pump_tx(ByteChannel& channel) {
        while (!tx_.empty()) {
            const DriverError error = channel.write_byte(tx_.front());
            if (error == DriverError::None) {
                tx_.pop_front();
                continue;
            }
            if (error == DriverError::Busy ||
                error == DriverError::NotReady) {
                return;
            }
            tx_.clear();
            return;
        }
    }

    std::uint8_t unit_;
    RegisterTable& table_;
    ModbusSlaveConfig config_;
    std::vector<std::uint8_t> rx_;
    std::deque<std::uint8_t> tx_;
    DriverTimeNs last_rx_ns_ = 0;
    std::uint32_t frames_processed_ = 0;
    std::uint32_t responses_queued_ = 0;
    std::uint32_t crc_errors_ = 0;
    std::uint32_t ignored_frames_ = 0;
};

}  // namespace controlcore::drivers::modbus
