#include "esp_hal.hpp"

#include "esp_eth_mac.h"
#include "esp_eth_phy.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include <algorithm>
#include <cstring>

namespace controlcore::firmware::esp {
namespace {

constexpr char kTag[] = "cc_hal";
constexpr std::size_t kMaxConfigFrame = 4096;

drivers::DriverError from_esp(esp_err_t error) {
    if (error == ESP_OK) return drivers::DriverError::None;
    if (error == ESP_ERR_TIMEOUT) return drivers::DriverError::Timeout;
    if (error == ESP_ERR_INVALID_ARG) return drivers::DriverError::InvalidArgument;
    if (error == ESP_ERR_INVALID_STATE) return drivers::DriverError::NotReady;
    if (error == ESP_ERR_NOT_FOUND) return drivers::DriverError::NotReady;
    return drivers::DriverError::IoError;
}

}  // namespace

EspGpioLine::EspGpioLine(int gpio, bool output, bool pull_up)
    : gpio_(gpio), output_(output) {
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << static_cast<unsigned>(gpio_);
    config.mode = output ? GPIO_MODE_INPUT_OUTPUT : GPIO_MODE_INPUT;
    config.pull_up_en = pull_up ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    latched_ = from_esp(gpio_config(&config));
}

drivers::DriverError EspGpioLine::write(bool high) {
    if (!output_) return drivers::DriverError::Unsupported;
    if (latched_ != drivers::DriverError::None) return latched_;
    const esp_err_t error =
        gpio_set_level(static_cast<gpio_num_t>(gpio_), high ? 1 : 0);
    if (error != ESP_OK) latched_ = from_esp(error);
    return latched_;
}

drivers::DriverError EspGpioLine::read(bool& high) {
    if (latched_ != drivers::DriverError::None) return latched_;
    high = gpio_get_level(static_cast<gpio_num_t>(gpio_)) != 0;
    return drivers::DriverError::None;
}

EspMcpwmOutput::EspMcpwmOutput(const PwmAssignment& assignment) {
    constexpr std::uint32_t kResolutionHz = 10'000'000;
    period_ticks_ = kResolutionHz / std::max<std::uint32_t>(1, assignment.frequency_hz);

    mcpwm_timer_config_t timer_config{};
    timer_config.group_id = 0;
    timer_config.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
    timer_config.resolution_hz = kResolutionHz;
    timer_config.period_ticks = period_ticks_;
    timer_config.count_mode = MCPWM_TIMER_COUNT_MODE_UP;
    if (mcpwm_new_timer(&timer_config, &timer_) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return;
    }
    mcpwm_operator_config_t operator_config{};
    operator_config.group_id = 0;
    if (mcpwm_new_operator(&operator_config, &operator_) != ESP_OK ||
        mcpwm_operator_connect_timer(operator_, timer_) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return;
    }
    mcpwm_comparator_config_t comparator_config{};
    if (mcpwm_new_comparator(operator_, &comparator_config, &comparator_) !=
        ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return;
    }
    mcpwm_generator_config_t generator_config{};
    generator_config.gen_gpio_num = assignment.gpio;
    if (mcpwm_new_generator(operator_, &generator_config, &generator_) !=
        ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return;
    }
    (void)mcpwm_generator_set_action_on_timer_event(
        generator_, MCPWM_GEN_TIMER_EVENT_ACTION(
                        MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY,
                        MCPWM_GEN_ACTION_HIGH));
    (void)mcpwm_generator_set_action_on_compare_event(
        generator_, MCPWM_GEN_COMPARE_EVENT_ACTION(
                        MCPWM_TIMER_DIRECTION_UP, comparator_,
                        MCPWM_GEN_ACTION_LOW));
    if (mcpwm_timer_enable(timer_) != ESP_OK ||
        mcpwm_timer_start_stop(timer_, MCPWM_TIMER_START_NO_STOP) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return;
    }
    (void)set_duty_permille(0);
    (void)set_enabled(false);
}

EspMcpwmOutput::~EspMcpwmOutput() {
    if (generator_ != nullptr) (void)mcpwm_del_generator(generator_);
    if (comparator_ != nullptr) (void)mcpwm_del_comparator(comparator_);
    if (operator_ != nullptr) (void)mcpwm_del_operator(operator_);
    if (timer_ != nullptr) {
        (void)mcpwm_timer_start_stop(timer_, MCPWM_TIMER_STOP_EMPTY);
        (void)mcpwm_timer_disable(timer_);
        (void)mcpwm_del_timer(timer_);
    }
}

drivers::DriverError EspMcpwmOutput::set_duty_permille(std::uint16_t duty) {
    if (latched_ != drivers::DriverError::None) return latched_;
    if (comparator_ == nullptr) return drivers::DriverError::NotReady;
    const std::uint16_t bounded = std::min<std::uint16_t>(duty, 1000);
    const std::uint32_t compare =
        static_cast<std::uint32_t>(period_ticks_) * bounded / 1000u;
    const esp_err_t error = mcpwm_comparator_set_compare_value(comparator_, compare);
    if (error != ESP_OK) latched_ = from_esp(error);
    return latched_;
}

drivers::DriverError EspMcpwmOutput::set_enabled(bool enabled) {
    if (latched_ != drivers::DriverError::None) return latched_;
    if (generator_ == nullptr) return drivers::DriverError::NotReady;
    const esp_err_t error =
        enabled ? mcpwm_generator_set_force_level(generator_, -1, true)
                : mcpwm_generator_set_force_level(generator_, 0, true);
    if (error != ESP_OK) latched_ = from_esp(error);
    enabled_ = enabled;
    return latched_;
}

EspAds8688Adc::EspAds8688Adc(spi_host_device_t host, gpio_num_t sclk,
                             gpio_num_t mosi, gpio_num_t miso, gpio_num_t cs,
                             int clock_hz) {
    spi_bus_config_t bus{};
    bus.mosi_io_num = mosi;
    bus.miso_io_num = miso;
    bus.sclk_io_num = sclk;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 16;
    if (spi_bus_initialize(host, &bus, SPI_DMA_DISABLED) != ESP_OK) return;

    spi_device_interface_config_t device{};
    device.clock_speed_hz = clock_hz;
    device.mode = 0;
    device.spics_io_num = cs;
    device.queue_size = 1;
    (void)spi_bus_add_device(host, &device, &device_);
}

EspAds8688Adc::~EspAds8688Adc() {
    if (device_ != nullptr) (void)spi_bus_remove_device(device_);
}

drivers::DriverError EspAds8688Adc::start_conversion(int channel) {
    if (device_ == nullptr) return drivers::DriverError::NotReady;
    if (channel < 0 || channel > 7) return drivers::DriverError::InvalidArgument;
    // ADS8688 manual channel command: 0xC000 | (channel << 10). The first
    // frame selects the channel; read() transfers the conversion result.
    const std::uint16_t command =
        static_cast<std::uint16_t>(0xC000u | (channel << 10));
    std::uint8_t tx[4] = {static_cast<std::uint8_t>(command >> 8),
                          static_cast<std::uint8_t>(command & 0xFF), 0, 0};
    std::uint8_t rx[4] = {};
    spi_transaction_t transaction{};
    transaction.length = 32;
    transaction.tx_buffer = tx;
    transaction.rx_buffer = rx;
    const esp_err_t error = spi_device_polling_transmit(device_, &transaction);
    if (error != ESP_OK) return from_esp(error);
    selected_channel_ = channel;
    return drivers::DriverError::None;
}

drivers::DriverError EspAds8688Adc::read(int channel, hal::AnalogSample& sample) {
    sample = hal::AnalogSample{};
    if (device_ == nullptr) return drivers::DriverError::NotReady;
    if (channel != selected_channel_) return drivers::DriverError::NotReady;
    std::uint8_t tx[4] = {0, 0, 0, 0};
    std::uint8_t rx[4] = {};
    spi_transaction_t transaction{};
    transaction.length = 32;
    transaction.tx_buffer = tx;
    transaction.rx_buffer = rx;
    const esp_err_t error = spi_device_polling_transmit(device_, &transaction);
    if (error != ESP_OK) return from_esp(error);
    const std::uint16_t raw =
        static_cast<std::uint16_t>((rx[2] << 8) | rx[3]);
    sample.raw = raw;
    sample.voltage = static_cast<double>(raw) * 5.0 / 65535.0;
    sample.valid = true;
    sample.out_of_range = raw == 0xFFFFu || raw == 0u;
    sample.saturated = sample.out_of_range;
    return sample.out_of_range ? drivers::DriverError::OutOfRange
                               : drivers::DriverError::None;
}

EspPcntEncoder::EspPcntEncoder(const EncoderAssignment& assignment)
    : index_gpio_(assignment.pin_index) {
    pcnt_unit_config_t unit_config{};
    unit_config.high_limit = 32767;
    unit_config.low_limit = -32768;
    if (pcnt_new_unit(&unit_config, &unit_) != ESP_OK) return;

    pcnt_chan_config_t channel_config{};
    channel_config.edge_gpio_num = assignment.pin_a;
    channel_config.level_gpio_num = assignment.pin_b;
    if (pcnt_new_channel(unit_, &channel_config, &channel_) != ESP_OK) return;
    (void)pcnt_channel_set_edge_action(
        channel_, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    (void)pcnt_channel_set_level_action(
        channel_, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
        PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    (void)pcnt_unit_enable(unit_);
    (void)pcnt_unit_clear_count(unit_);
    (void)pcnt_unit_start(unit_);

    if (index_gpio_ >= 0) {
        gpio_config_t index_config{};
        index_config.pin_bit_mask =
            1ULL << static_cast<unsigned>(index_gpio_);
        index_config.mode = GPIO_MODE_INPUT;
        index_config.pull_up_en = GPIO_PULLUP_DISABLE;
        index_config.intr_type = GPIO_INTR_DISABLE;
        (void)gpio_config(&index_config);
    }
}

EspPcntEncoder::~EspPcntEncoder() {
    if (unit_ != nullptr) {
        (void)pcnt_unit_stop(unit_);
        (void)pcnt_unit_disable(unit_);
    }
    if (channel_ != nullptr) (void)pcnt_del_channel(channel_);
    if (unit_ != nullptr) (void)pcnt_del_unit(unit_);
}

drivers::DriverError EspPcntEncoder::read(hal::EncoderSample& sample) {
    sample = hal::EncoderSample{};
    if (unit_ == nullptr) return drivers::DriverError::NotReady;
    int count = 0;
    if (pcnt_unit_get_count(unit_, &count) != ESP_OK) {
        return drivers::DriverError::IoError;
    }
    (void)pcnt_unit_clear_count(unit_);
    sample.count = count;
    sample.delta = count;
    sample.direction = count > 0 ? 1 : (count < 0 ? -1 : 0);
    sample.index = index_gpio_ >= 0 &&
                   gpio_get_level(static_cast<gpio_num_t>(index_gpio_)) != 0;
    sample.valid = true;
    return drivers::DriverError::None;
}

EspUartChannel::EspUartChannel(uart_port_t port, int tx_gpio, int rx_gpio,
                               int baud)
    : port_(port) {
    uart_config_t config{};
    config.baud_rate = baud;
    config.data_bits = UART_DATA_8_BITS;
    config.parity = UART_PARITY_EVEN;
    config.stop_bits = UART_STOP_BITS_1;
    config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    config.source_clk = UART_SCLK_DEFAULT;
    if (uart_param_config(port_, &config) != ESP_OK ||
        uart_set_pin(port_, tx_gpio, rx_gpio, UART_PIN_NO_CHANGE,
                     UART_PIN_NO_CHANGE) != ESP_OK ||
        uart_driver_install(port_, 512, 512, 0, nullptr, 0) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
    }
}

EspUartChannel::~EspUartChannel() { (void)uart_driver_delete(port_); }

drivers::DriverError EspUartChannel::write_byte(std::uint8_t value) {
    if (latched_ != drivers::DriverError::None) return latched_;
    const int written = uart_write_bytes(port_, &value, 1);
    if (written != 1) {
        latched_ = drivers::DriverError::IoError;
        return latched_;
    }
    return drivers::DriverError::None;
}

drivers::DriverError EspUartChannel::read_byte(std::uint8_t& value) {
    if (latched_ != drivers::DriverError::None) return latched_;
    const int read = uart_read_bytes(port_, &value, 1, 0);
    if (read == 0) return drivers::DriverError::NotReady;
    if (read < 0) {
        latched_ = drivers::DriverError::IoError;
        return latched_;
    }
    return drivers::DriverError::None;
}

bool EspUartChannel::tx_idle() const {
    return uart_wait_tx_done(port_, 0) == ESP_OK;
}

EspSpiRegisterBus::EspSpiRegisterBus(spi_host_device_t host, gpio_num_t sclk,
                                     gpio_num_t mosi, gpio_num_t miso,
                                     gpio_num_t cs, int clock_hz)
    : host_(host), cs_(cs), clock_hz_(clock_hz) {
    spi_bus_config_t bus{};
    bus.mosi_io_num = mosi;
    bus.miso_io_num = miso;
    bus.sclk_io_num = sclk;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 8;
    if (spi_bus_initialize(host, &bus, SPI_DMA_DISABLED) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
    }
}

EspSpiRegisterBus::~EspSpiRegisterBus() {
    if (device_ != nullptr) (void)spi_bus_remove_device(device_);
}

spi_device_handle_t EspSpiRegisterBus::device_for(std::uint8_t address) {
    // A single chip-select is wired by the reference profile. Additional
    // devices must be added by the board integrator with their own CS pin;
    // unknown addresses are rejected instead of being silently aliased.
    if (address != 0 || latched_ != drivers::DriverError::None) return nullptr;
    if (device_ != nullptr) return device_;
    spi_device_interface_config_t config{};
    config.clock_speed_hz = clock_hz_;
    config.mode = 0;
    config.spics_io_num = cs_;
    config.queue_size = 1;
    if (spi_bus_add_device(host_, &config, &device_) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
        return nullptr;
    }
    return device_;
}

drivers::DriverError EspSpiRegisterBus::read(std::uint8_t address,
                                              std::uint8_t reg,
                                              std::uint8_t& value) {
    spi_device_handle_t device = device_for(address);
    if (device == nullptr) return drivers::DriverError::Unsupported;
    std::uint8_t tx[2] = {static_cast<std::uint8_t>(reg | 0x80), 0};
    std::uint8_t rx[2] = {};
    spi_transaction_t transaction{};
    transaction.length = 16;
    transaction.tx_buffer = tx;
    transaction.rx_buffer = rx;
    const esp_err_t error = spi_device_polling_transmit(device, &transaction);
    if (error != ESP_OK) return from_esp(error);
    value = rx[1];
    return drivers::DriverError::None;
}

drivers::DriverError EspSpiRegisterBus::write(std::uint8_t address,
                                               std::uint8_t reg,
                                               std::uint8_t value) {
    spi_device_handle_t device = device_for(address);
    if (device == nullptr) return drivers::DriverError::Unsupported;
    std::uint8_t tx[2] = {static_cast<std::uint8_t>(reg & 0x7F), value};
    spi_transaction_t transaction{};
    transaction.length = 16;
    transaction.tx_buffer = tx;
    const esp_err_t error = spi_device_polling_transmit(device, &transaction);
    return from_esp(error);
}

EspI2cRegisterBus::EspI2cRegisterBus(i2c_port_t port, int sda_gpio,
                                     int scl_gpio, std::uint32_t clock_hz)
    : port_(port) {
    i2c_config_t config{};
    config.mode = I2C_MODE_MASTER;
    config.sda_io_num = sda_gpio;
    config.scl_io_num = scl_gpio;
    config.sda_pullup_en = GPIO_PULLUP_ENABLE;
    config.scl_pullup_en = GPIO_PULLUP_ENABLE;
    config.master.clk_speed = clock_hz;
    if (i2c_param_config(port_, &config) != ESP_OK ||
        i2c_driver_install(port_, I2C_MODE_MASTER, 0, 0, 0) != ESP_OK) {
        latched_ = drivers::DriverError::IoError;
    }
}

EspI2cRegisterBus::~EspI2cRegisterBus() { (void)i2c_driver_delete(port_); }

drivers::DriverError EspI2cRegisterBus::read(std::uint8_t address,
                                             std::uint8_t reg,
                                             std::uint8_t& value) {
    if (latched_ != drivers::DriverError::None) return latched_;
    i2c_cmd_handle_t command = i2c_cmd_link_create();
    i2c_master_start(command);
    i2c_master_write_byte(command, static_cast<std::uint8_t>((address << 1) | I2C_MASTER_WRITE),
                          true);
    i2c_master_write_byte(command, reg, true);
    i2c_master_start(command);
    i2c_master_write_byte(command, static_cast<std::uint8_t>((address << 1) | I2C_MASTER_READ),
                          true);
    i2c_master_read_byte(command, &value, I2C_MASTER_NACK);
    i2c_master_stop(command);
    const esp_err_t error = i2c_master_cmd_begin(port_, command, pdMS_TO_TICKS(10));
    i2c_cmd_link_delete(command);
    if (error != ESP_OK) {
        latched_ = from_esp(error);
        return latched_;
    }
    return drivers::DriverError::None;
}

drivers::DriverError EspI2cRegisterBus::write(std::uint8_t address,
                                              std::uint8_t reg,
                                              std::uint8_t value) {
    if (latched_ != drivers::DriverError::None) return latched_;
    i2c_cmd_handle_t command = i2c_cmd_link_create();
    i2c_master_start(command);
    i2c_master_write_byte(command, static_cast<std::uint8_t>((address << 1) | I2C_MASTER_WRITE),
                          true);
    i2c_master_write_byte(command, reg, true);
    i2c_master_write_byte(command, value, true);
    i2c_master_stop(command);
    const esp_err_t error = i2c_master_cmd_begin(port_, command, pdMS_TO_TICKS(10));
    i2c_cmd_link_delete(command);
    if (error != ESP_OK) {
        latched_ = from_esp(error);
        return latched_;
    }
    return drivers::DriverError::None;
}

EspNvsStorage::EspNvsStorage(const char* name_space) {
    const esp_err_t init = nvs_flash_init();
    if (init != ESP_OK && init != ESP_ERR_NVS_NO_FREE_PAGES &&
        init != ESP_ERR_NVS_NEW_VERSION_FOUND) {
        return;
    }
    if (init == ESP_ERR_NVS_NO_FREE_PAGES ||
        init == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        if (nvs_flash_erase() != ESP_OK) return;
        if (nvs_flash_init() != ESP_OK) return;
    }
    opened_ = nvs_open(name_space, NVS_READWRITE, &handle_) == ESP_OK;
}

const char* EspNvsStorage::key(config::Slot slot) {
    return slot == config::Slot::A ? "slot_a" : "slot_b";
}

bool EspNvsStorage::read(config::Slot slot, std::string& data) const {
    if (!opened_) return false;
    std::size_t size = 0;
    if (nvs_get_blob(handle_, key(slot), nullptr, &size) != ESP_OK ||
        size == 0 || size > kMaxConfigFrame) {
        return false;
    }
    std::string buffer(size, '\0');
    if (nvs_get_blob(handle_, key(slot), buffer.data(), &size) != ESP_OK) {
        return false;
    }
    buffer.resize(size);
    data = std::move(buffer);
    return true;
}

bool EspNvsStorage::write(config::Slot slot, const std::string& data) {
    if (!opened_ || data.empty() || data.size() > kMaxConfigFrame) return false;
    if (nvs_set_blob(handle_, key(slot), data.data(), data.size()) != ESP_OK) {
        return false;
    }
    return nvs_commit(handle_) == ESP_OK;
}

bool EspNvsStorage::erase(config::Slot slot) {
    if (!opened_) return false;
    const esp_err_t error = nvs_erase_key(handle_, key(slot));
    if (error != ESP_OK && error != ESP_ERR_NVS_NOT_FOUND) return false;
    return nvs_commit(handle_) == ESP_OK;
}

EspWatchdog::EspWatchdog(std::uint32_t timeout_ms, int kick_gpio,
                         bool active_high)
    : timeout_ms_(timeout_ms), kick_gpio_(kick_gpio), active_high_(active_high) {
    // The task watchdog is a secondary MCU safeguard; the fast supervision
    // window is enforced by the external TPS3823 line and timeout_ms().
    esp_task_wdt_config_t config{};
    config.timeout_ms = 5000;
    config.idle_core_mask = 0;
    config.trigger_panic = true;
    esp_err_t error = esp_task_wdt_init(&config);
    if (error == ESP_ERR_INVALID_STATE) {
        error = esp_task_wdt_reconfigure(&config);
    }
    if (error == ESP_OK) (void)esp_task_wdt_add(nullptr);

    gpio_config_t output{};
    output.pin_bit_mask = 1ULL << static_cast<unsigned>(kick_gpio_);
    output.mode = GPIO_MODE_OUTPUT;
    output.intr_type = GPIO_INTR_DISABLE;
    (void)gpio_config(&output);
    last_kick_us_ = esp_timer_get_time();
}

EspWatchdog::~EspWatchdog() {
    (void)esp_task_wdt_delete(nullptr);
}

void EspWatchdog::kick() {
    last_kick_us_ = esp_timer_get_time();
    (void)esp_task_wdt_reset();
    level_ = !level_;
    (void)gpio_set_level(static_cast<gpio_num_t>(kick_gpio_),
                         (level_ == active_high_) ? 1 : 0);
}

bool EspWatchdog::expired() const {
    if (expired_) return true;
    return esp_timer_get_time() - last_kick_us_ >
           static_cast<std::int64_t>(timeout_ms_) * 1000;
}

EspW5500Network::EspW5500Network(spi_host_device_t host, gpio_num_t sclk,
                                 gpio_num_t mosi, gpio_num_t miso,
                                 gpio_num_t cs, gpio_num_t int_gpio,
                                 gpio_num_t reset_gpio) {
    spi_bus_config_t bus{};
    bus.mosi_io_num = mosi;
    bus.miso_io_num = miso;
    bus.sclk_io_num = sclk;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 1600;
    if (spi_bus_initialize(host, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return;

    spi_device_interface_config_t device{};
    device.clock_speed_hz = 20'000'000;
    device.mode = 0;
    device.spics_io_num = cs;
    device.queue_size = 20;

    eth_w5500_config_t w5500 = ETH_W5500_DEFAULT_CONFIG(host, &device);
    w5500.int_gpio_num = int_gpio;
    w5500.poll_period_ms = 100;

    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    esp_eth_mac_t* mac = esp_eth_mac_new_w5500(&w5500, &mac_config);
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    phy_config.phy_addr = 1;
    phy_config.reset_gpio_num = reset_gpio;
    esp_eth_phy_t* phy = esp_eth_phy_new_w5500(&phy_config);
    if (mac == nullptr || phy == nullptr) {
        if (mac != nullptr) mac->del(mac);
        if (phy != nullptr) phy->del(phy);
        return;
    }
    esp_eth_config_t eth_config = ETH_DEFAULT_CONFIG(mac, phy);
    if (esp_eth_driver_install(&eth_config, &eth_) != ESP_OK) return;

    rx_queue_ = xQueueCreate(5, sizeof(RxFrame));
    if (rx_queue_ == nullptr) return;
    const esp_err_t loop = esp_event_loop_create_default();
    if (loop != ESP_OK && loop != ESP_ERR_INVALID_STATE) return;
    if (esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID,
                                   &EspW5500Network::on_event,
                                   this) != ESP_OK) {
        return;
    }
    if (esp_eth_update_input_path(eth_, &EspW5500Network::on_frame, this) !=
        ESP_OK) {
        return;
    }
    (void)esp_eth_start(eth_);
}

bool EspW5500Network::initialize() {
    return eth_ != nullptr && rx_queue_ != nullptr;
}

EspW5500Network::~EspW5500Network() {
    if (eth_ != nullptr) {
        (void)esp_eth_stop(eth_);
        (void)esp_event_handler_unregister(ETH_EVENT, ESP_EVENT_ANY_ID,
                                           &EspW5500Network::on_event);
        (void)esp_eth_driver_uninstall(eth_);
    }
    if (rx_queue_ != nullptr) vQueueDelete(rx_queue_);
}

esp_err_t EspW5500Network::on_frame(esp_eth_handle_t, std::uint8_t* buffer,
                                    std::uint32_t length, void* context) {
    auto* self = static_cast<EspW5500Network*>(context);
    if (self == nullptr || self->rx_queue_ == nullptr || buffer == nullptr ||
        length == 0 || length > kMaxFrame) {
        return ESP_ERR_INVALID_SIZE;
    }
    RxFrame frame;
    frame.length = length;
    std::memcpy(frame.data, buffer, length);
    if (xQueueSend(self->rx_queue_, &frame, 0) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}

void EspW5500Network::on_event(void* context, esp_event_base_t base,
                               std::int32_t event_id, void*) {
    if (context == nullptr || base != ETH_EVENT) return;
    auto* self = static_cast<EspW5500Network*>(context);
    if (event_id == ETHERNET_EVENT_CONNECTED) {
        self->link_up_ = true;
    } else if (event_id == ETHERNET_EVENT_DISCONNECTED) {
        self->link_up_ = false;
    }
}

bool EspW5500Network::link_up() const { return link_up_.load(); }

bool EspW5500Network::peer_alive() const {
    return last_peer_us_ != 0 &&
           esp_timer_get_time() - last_peer_us_ <
               static_cast<std::int64_t>(peer_timeout_us_);
}

void EspW5500Network::observe_peer() { last_peer_us_ = esp_timer_get_time(); }

DriverError EspW5500Network::send(const std::uint8_t* data, std::size_t size) {
    if (eth_ == nullptr) return DriverError::NotReady;
    if (size == 0 || data == nullptr) return DriverError::InvalidArgument;
    return from_esp(esp_eth_transmit(eth_, const_cast<std::uint8_t*>(data),
                                     size));
}

DriverError EspW5500Network::receive(std::uint8_t* data, std::size_t capacity,
                                     std::size_t& received) {
    received = 0;
    if (rx_queue_ == nullptr) return DriverError::NotReady;
    if (data == nullptr || capacity == 0) return DriverError::InvalidArgument;
    RxFrame frame;
    if (xQueueReceive(rx_queue_, &frame, 0) != pdTRUE) {
        return DriverError::NotReady;
    }
    if (frame.length > capacity) return DriverError::OutOfRange;
    std::memcpy(data, frame.data, frame.length);
    received = frame.length;
    observe_peer();
    return DriverError::None;
}

}  // namespace controlcore::firmware::esp
