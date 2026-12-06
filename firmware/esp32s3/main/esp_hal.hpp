#pragma once

#include "controlcore/firmware/hardware_profile.hpp"
#include "controlcore/firmware/services.hpp"
#include "controlcore/hal/hardware.hpp"

#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/mcpwm_prelude.h"
#include "driver/pulse_cnt.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_eth.h"
#include "esp_eth_mac_spi.h"
#include "esp_event.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "nvs.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

namespace controlcore::firmware::esp {

class EspClock final : public hal::Clock {
public:
    [[nodiscard]] hal::TimeNs now_ns() const override {
        return static_cast<hal::TimeNs>(esp_timer_get_time()) * 1000;
    }
};

class EspGpioLine final : public drivers::DigitalLine {
public:
    EspGpioLine(int gpio, bool output, bool pull_up = false);
    drivers::DriverError write(bool high) override;
    drivers::DriverError read(bool& high) override;

private:
    int gpio_;
    bool output_;
    drivers::DriverError latched_ = drivers::DriverError::None;
};

class EspMcpwmOutput final : public drivers::PwmOutput {
public:
    explicit EspMcpwmOutput(const PwmAssignment& assignment);
    ~EspMcpwmOutput() override;
    drivers::DriverError set_duty_permille(std::uint16_t duty) override;
    drivers::DriverError set_enabled(bool enabled) override;
    [[nodiscard]] drivers::DriverError status() const override {
        return latched_;
    }

private:
    mcpwm_timer_handle_t timer_ = nullptr;
    mcpwm_oper_handle_t operator_ = nullptr;
    mcpwm_cmpr_handle_t comparator_ = nullptr;
    mcpwm_gen_handle_t generator_ = nullptr;
    std::uint32_t period_ticks_ = 0;
    bool enabled_ = false;
    drivers::DriverError latched_ = drivers::DriverError::None;
};

// ADS8688, 16-bit, 8 channels, manual channel sequence over SPI. Signals that
// participate in protection never use the internal ADC.
class EspAds8688Adc final : public hal::AnalogInput {
public:
    EspAds8688Adc(spi_host_device_t host, gpio_num_t sclk, gpio_num_t mosi,
                  gpio_num_t miso, gpio_num_t cs, int clock_hz);
    ~EspAds8688Adc() override;
    drivers::DriverError start_conversion(int channel) override;
    drivers::DriverError read(int channel, hal::AnalogSample& sample) override;

private:
    spi_device_handle_t device_ = nullptr;
    int selected_channel_ = -1;
};

class EspPcntEncoder final : public hal::EncoderInput {
public:
    explicit EspPcntEncoder(const EncoderAssignment& assignment);
    ~EspPcntEncoder() override;
    drivers::DriverError read(hal::EncoderSample& sample) override;

private:
    pcnt_unit_handle_t unit_ = nullptr;
    pcnt_channel_handle_t channel_ = nullptr;
    int index_gpio_;
};

class EspUartChannel final : public drivers::ByteChannel {
public:
    EspUartChannel(uart_port_t port, int tx_gpio, int rx_gpio, int baud);
    ~EspUartChannel() override;
    drivers::DriverError write_byte(std::uint8_t value) override;
    drivers::DriverError read_byte(std::uint8_t& value) override;
    [[nodiscard]] bool tx_idle() const override;
    [[nodiscard]] drivers::DriverError error() const override {
        return latched_;
    }
    void clear_error() override { latched_ = drivers::DriverError::None; }

private:
    uart_port_t port_;
    drivers::DriverError latched_ = drivers::DriverError::None;
};

class EspSpiRegisterBus final : public drivers::RegisterBus {
public:
    EspSpiRegisterBus(spi_host_device_t host, gpio_num_t sclk,
                      gpio_num_t mosi, gpio_num_t miso, gpio_num_t cs,
                      int clock_hz);
    ~EspSpiRegisterBus() override;
    drivers::DriverError read(std::uint8_t address, std::uint8_t reg,
                              std::uint8_t& value) override;
    drivers::DriverError write(std::uint8_t address, std::uint8_t reg,
                               std::uint8_t value) override;

private:
    spi_device_handle_t device_for(std::uint8_t address);

    spi_host_device_t host_;
    gpio_num_t cs_;
    int clock_hz_;
    spi_device_handle_t device_ = nullptr;
    drivers::DriverError latched_ = drivers::DriverError::None;
};

class EspI2cRegisterBus final : public drivers::RegisterBus {
public:
    EspI2cRegisterBus(i2c_port_t port, int sda_gpio, int scl_gpio,
                      std::uint32_t clock_hz);
    ~EspI2cRegisterBus() override;
    drivers::DriverError read(std::uint8_t address, std::uint8_t reg,
                              std::uint8_t& value) override;
    drivers::DriverError write(std::uint8_t address, std::uint8_t reg,
                               std::uint8_t value) override;

private:
    i2c_port_t port_;
    drivers::DriverError latched_ = drivers::DriverError::None;
};

class EspActuation final : public hal::Actuation {
public:
    EspActuation(const PwmAssignment& pwm, const DigitalAssignment& enable,
                 const DigitalAssignment& fault,
                 const DigitalAssignment& direction)
        : pwm_(pwm),
          enable_(enable.gpio, true, true),
          fault_(fault.gpio, false, false),
          direction_(direction.gpio, true, false) {}
    drivers::PwmOutput& pwm() override { return pwm_; }
    drivers::DigitalLine& enable_line() override { return enable_; }
    drivers::DigitalLine& fault_line() override { return fault_; }
    drivers::DigitalLine* direction_line() override { return &direction_; }

private:
    EspMcpwmOutput pwm_;
    EspGpioLine enable_;
    EspGpioLine fault_;
    EspGpioLine direction_;
};

class EspCommunication final : public hal::Communication {
public:
    EspCommunication(drivers::ByteChannel& uart, drivers::RegisterBus& bus)
        : uart_(uart), bus_(bus) {}
    drivers::ByteChannel& byte_channel() override { return uart_; }
    drivers::RegisterBus& register_bus() override { return bus_; }

private:
    drivers::ByteChannel& uart_;
    drivers::RegisterBus& bus_;
};

class EspNvsStorage final : public NonVolatileStorage {
public:
    explicit EspNvsStorage(const char* name_space = "cc_cfg");
    [[nodiscard]] bool read(config::Slot slot, std::string& data) const override;
    bool write(config::Slot slot, const std::string& data) override;
    bool erase(config::Slot slot) override;

private:
    static const char* key(config::Slot slot);
    mutable nvs_handle_t handle_ = 0;
    bool opened_ = false;
};

// Task watchdog plus the external TPS3823 kick line. The external device is
// independent of the MCU and remains the last resort on a hung task.
class EspWatchdog final : public WatchdogTimer {
public:
    EspWatchdog(std::uint32_t timeout_ms, int kick_gpio, bool active_high);
    ~EspWatchdog() override;
    void kick() override;
    [[nodiscard]] bool expired() const override;
    [[nodiscard]] std::uint32_t timeout_ms() const override {
        return timeout_ms_;
    }

private:
    std::uint32_t timeout_ms_;
    int kick_gpio_;
    bool active_high_;
    std::int64_t last_kick_us_ = 0;
    bool level_ = false;
    bool expired_ = false;
};

// W5500 Ethernet supervision port for architecture C. Frames are delivered
// through the ESP-IDF input path into a bounded queue; the port does not use
// lwIP because the supervision contract is raw frame based.
class EspW5500Network final : public NetworkPort {
public:
    EspW5500Network(spi_host_device_t host, gpio_num_t sclk, gpio_num_t mosi,
                    gpio_num_t miso, gpio_num_t cs, gpio_num_t int_gpio,
                    gpio_num_t reset_gpio);
    ~EspW5500Network() override;
    bool initialize();
    [[nodiscard]] bool link_up() const override;
    [[nodiscard]] bool peer_alive() const override;
    DriverError send(const std::uint8_t* data, std::size_t size) override;
    DriverError receive(std::uint8_t* data, std::size_t capacity,
                        std::size_t& received) override;
    void observe_peer();

private:
    static constexpr std::size_t kMaxFrame = 1518;
    struct RxFrame {
        std::uint32_t length = 0;
        std::uint8_t data[kMaxFrame] = {};
    };
    static esp_err_t on_frame(esp_eth_handle_t handle, std::uint8_t* buffer,
                              std::uint32_t length, void* context);
    static void on_event(void* context, esp_event_base_t base,
                         std::int32_t event_id, void* data);

    esp_eth_handle_t eth_ = nullptr;
    QueueHandle_t rx_queue_ = nullptr;
    std::atomic<bool> link_up_{false};
    std::int64_t last_peer_us_ = 0;
    std::uint32_t peer_timeout_us_ = 500'000;
};

}  // namespace controlcore::firmware::esp
