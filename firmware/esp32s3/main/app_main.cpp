#include "esp_hal.hpp"

#include "controlcore/firmware/control_task.hpp"
#include "controlcore/firmware/runtime.hpp"

#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <exception>
#include <memory>

namespace {

constexpr char kTag[] = "controlcore";

// Reference nameplate values for the B22 single-bridge DC axis. They configure
// the portable B14 controller and are NOT approved electrical limits. B23 must
// confirm them and B26 must validate them on hardware.
controlcore::control::ControllerConfig reference_dc_config() {
    using namespace controlcore::control;
    ControllerConfig config;
    config.family = MotorFamily::Dc;
    config.variant = Variant::DcPermanentMagnet;
    config.mode = ControlMode::Speed;
    config.pole_pairs = 1;
    config.phase_count = 2;
    config.maximum_current_a = 10.0;
    config.maximum_speed_rpm = 3000.0;
    config.nominal_bus_voltage_v = 24.0;
    config.torque_constant_nm_per_a = 0.055;
    config.armature_resistance_ohm = 1.2;
    config.back_emf_constant_v_per_rad_s = 0.055;
    config.speed = {0.015, 0.0785, 0.0033, -1.0, 1.0};
    return config;
}

struct Board {
    controlcore::firmware::esp::EspClock clock;
    controlcore::firmware::esp::EspActuation actuation;
    controlcore::firmware::esp::EspAds8688Adc adc;
    controlcore::firmware::esp::EspPcntEncoder encoder;
    controlcore::firmware::esp::EspUartChannel uart;
    controlcore::firmware::esp::EspI2cRegisterBus i2c;
    controlcore::firmware::esp::EspCommunication communication;
    controlcore::firmware::esp::EspNvsStorage storage;
    controlcore::firmware::esp::EspWatchdog watchdog;
    controlcore::firmware::esp::EspW5500Network network;
    controlcore::firmware::esp::EspGpioLine brake;

    explicit Board(const controlcore::firmware::HardwareProfile& profile)
        : actuation(profile.pwm, profile.gate_enable, profile.fault_input,
                    profile.direction),
          adc(SPI2_HOST, static_cast<gpio_num_t>(profile.spi.pin_a),
              static_cast<gpio_num_t>(profile.spi.pin_b),
              static_cast<gpio_num_t>(profile.spi.pin_c),
              static_cast<gpio_num_t>(profile.spi.pin_d),
              static_cast<int>(profile.spi.clock_hz)),
          encoder(profile.encoder),
          uart(UART_NUM_1, profile.uart.pin_a, profile.uart.pin_b,
               static_cast<int>(profile.uart.clock_hz)),
          i2c(I2C_NUM_0, profile.i2c.pin_a, profile.i2c.pin_b,
              profile.i2c.clock_hz),
          communication(uart, i2c),
          watchdog(profile.watchdog_timeout_ns / 1'000'000,
                   profile.watchdog_kick.gpio,
                   profile.watchdog_kick.active_high),
          network(SPI3_HOST, GPIO_NUM_38, GPIO_NUM_39, GPIO_NUM_40,
                  GPIO_NUM_41, GPIO_NUM_42,
                  static_cast<gpio_num_t>(profile.ethernet.phy_reset_gpio)),
          brake(profile.brake_release.gpio, true,
                profile.brake_release.active_high) {}
};

}  // namespace

extern "C" void app_main() {
    using namespace controlcore;

    firmware::HardwareProfile profile = firmware::esp32s3_reference_profile();
    profile.validate();

    Board board(profile);
    (void)board.network.initialize();

    hal::HardwareContext hardware;
    hardware.clock = &board.clock;
    hardware.analog = &board.adc;
    hardware.encoder = &board.encoder;
    hardware.actuation = &board.actuation;
    hardware.communication = &board.communication;

    const hal::TimeNs start_ns = board.clock.now_ns();
    firmware::StepClock clock(start_ns,
                              static_cast<hal::TimeNs>(profile.scan_period_ns));
    hardware.clock = &clock;

    firmware::FirmwareRuntime runtime(
        firmware::FirmwareRuntime::Config{profile, start_ns}, hardware,
        board.watchdog, board.storage, &board.brake, &board.network);

    firmware::FirmwareControl control(
        reference_dc_config(),
        // The runtime already converts ADC samples with the board profile
        // (gain/offset to engineering units); applying them again here would
        // halve current and multiply temperature by 20.
        firmware::MeasurementProfile{
            static_cast<double>(profile.encoder.counts_per_revolution), 1.0,
            1.0, 0.0},
        static_cast<double>(profile.scan_period_ns) / 1e9);

    runtime.add_control_task(
        "dc_speed", static_cast<hal::TimeNs>(profile.scan_period_ns), 0, 1,
        [&control, &runtime](const firmware::ScanFrame& frame,
                             hal::Actuation& actuation) {
            if (control.step(frame, actuation) != drivers::DriverError::None) {
                runtime.report_actuation_error();
            }
        });

    try {
        runtime.initialize();
    } catch (const std::exception& error) {
        ESP_LOGE(kTag, "firmware initialization failed: %s", error.what());
        esp_restart();
    }

    if (!runtime.configuration_valid()) {
        ESP_LOGE(kTag, "no valid configuration; axis remains disabled");
    }
    control.set_enabled(false);

    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
        try {
            clock.advance();
            runtime.scan();
        } catch (const std::exception& error) {
            // The safe state has been enforced by the runtime before the
            // exception propagated. Restarting lets the independent watchdog
            // and boot self-test decide the next state; no automatic resume.
            ESP_LOGE(kTag, "scan failed: %s", error.what());
            esp_restart();
        }
    }
}
