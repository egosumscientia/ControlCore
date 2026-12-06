#pragma once

#include <cstdint>

namespace controlcore::drivers {

// Driver-facing error vocabulary. It mirrors the IF-* status names approved in
// docs/02-arquitectura/interfaces-comunicaciones.md. Drivers never return a
// fabricated value when the operation failed.
enum class DriverError {
    None,
    InvalidArgument,
    OutOfRange,
    NotReady,
    Busy,
    Timeout,
    IoError,
    CrcError,
    IntegrityError,
    ProtectionActive,
    Unsupported,
    Internal
};

using DriverTimeNs = std::uint64_t;

// Byte-oriented asynchronous channel. Implementations may be a B10 UART/RS-485
// endpoint, a scripted test channel or a future physical HAL. write_byte()
// returns Busy when the transport cannot accept more bytes yet; the protocol
// layer streams the frame across polls. read_byte() returns NotReady when no
// byte is available.
class ByteChannel {
public:
    virtual ~ByteChannel() = default;
    virtual DriverError write_byte(std::uint8_t value) = 0;
    virtual DriverError read_byte(std::uint8_t& value) = 0;
    // True when every queued byte has left the transmitter. Modbus measures
    // its response timeout from this point, not from FIFO acceptance.
    [[nodiscard]] virtual bool tx_idle() const = 0;
    // Latched transport error (framing, parity, overrun, loss of link).
    [[nodiscard]] virtual DriverError error() const = 0;
    virtual void clear_error() = 0;
};

// Indexed register access used by peripheral drivers (ADC, decoder, GPIO-backed
// devices). Indices are register numbers, not physical addresses.
class RegisterChannel {
public:
    virtual ~RegisterChannel() = default;
    virtual DriverError read(std::uint16_t index, std::uint32_t& value) = 0;
    virtual DriverError write(std::uint16_t index, std::uint32_t value) = 0;
};

// Single-ended PWM output in per-mille units (0..1000). The bridge/dead-time
// model remains a B8 concern.
class PwmOutput {
public:
    virtual ~PwmOutput() = default;
    virtual DriverError set_duty_permille(std::uint16_t duty) = 0;
    virtual DriverError set_enabled(bool enabled) = 0;
    [[nodiscard]] virtual DriverError status() const = 0;
};

// One digital line: gate enable, nFAULT, relay or brake coil drive.
class DigitalLine {
public:
    virtual ~DigitalLine() = default;
    virtual DriverError write(bool high) = 0;
    virtual DriverError read(bool& high) = 0;
};

// Byte-register device on SPI or I2C. `address` is a chip select for SPI and a
// 7-bit address for I2C.
class RegisterBus {
public:
    virtual ~RegisterBus() = default;
    virtual DriverError read(std::uint8_t address, std::uint8_t reg,
                             std::uint8_t& value) = 0;
    virtual DriverError write(std::uint8_t address, std::uint8_t reg,
                              std::uint8_t value) = 0;
};

}  // namespace controlcore::drivers
