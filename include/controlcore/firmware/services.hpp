#pragma once

#include "controlcore/config/storage.hpp"
#include "controlcore/drivers/common/transport.hpp"

#include <cstdint>
#include <string>

namespace controlcore::firmware {

using DriverError = drivers::DriverError;

// Independent hardware watchdog. The portable scan kicks it only after a
// complete, valid acquisition-control-actuation cycle. The concrete ESP32
// adapter combines the task watchdog with the external TPS3823 line; a host
// implementation exists only for tests.
class WatchdogTimer {
public:
    virtual ~WatchdogTimer() = default;
    virtual void kick() = 0;
    [[nodiscard]] virtual bool expired() const = 0;
    [[nodiscard]] virtual std::uint32_t timeout_ms() const = 0;
};

// Ethernet supervision link used by architecture C (PLC supervising an ESP32
// axis). The B24 adapter is W5500/ESP-IDF; the contract is transport-only so a
// future HIL link can substitute it.
class NetworkPort {
public:
    virtual ~NetworkPort() = default;
    [[nodiscard]] virtual bool link_up() const = 0;
    [[nodiscard]] virtual bool peer_alive() const = 0;
    virtual DriverError send(const std::uint8_t* data, std::size_t size) = 0;
    virtual DriverError receive(std::uint8_t* data, std::size_t capacity,
                                std::size_t& received) = 0;
};

// Local configuration backend. The two-slot, SHA-256, atomic-write policy is
// owned by config::DualSlotStore; firmware only supplies the device storage.
using NonVolatileStorage = config::NonVolatileStorage;

}  // namespace controlcore::firmware
