#include "app/bridge_app.h"
#include "board/board.h"
#include "dbus_transport/dbus_uart.h"
#include "control/gamepad_mapper.h"
#include "control/rc_failsafe.h"
#include "xusb/xusb_host.h"
#include "protocol/xbox_parser.h"
#include "protocol/dbus_protocol.h"
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "bridge";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static rc_failsafe_t s_rc;
static TaskHandle_t s_output_task;
static esp_timer_handle_t s_timer;
static bool s_started;
static uint32_t s_bad_reports;
static const gamepad_mapping_t s_mapping = {
    .deadzone = CONFIG_DUNEFOX_DEADZONE,
    .invert = {
#ifdef CONFIG_DUNEFOX_INVERT_CH0
        true,
#else
        false,
#endif
#ifdef CONFIG_DUNEFOX_INVERT_CH1
        true,
#else
        false,
#endif
#ifdef CONFIG_DUNEFOX_INVERT_CH2
        true,
#else
        false,
#endif
#ifdef CONFIG_DUNEFOX_INVERT_CH3
        true,
#else
        false,
#endif
    },
    .switch_idle = CONFIG_DUNEFOX_SWITCH_IDLE,
    .switch_pressed = CONFIG_DUNEFOX_SWITCH_PRESSED,
    .wheel_value = CONFIG_DUNEFOX_WHEEL_VALUE,
};
static void on_link(bool connected, void *context)
{
    (void)context;
    portENTER_CRITICAL(&s_lock);
    rc_failsafe_link(&s_rc, connected);
    portEXIT_CRITICAL(&s_lock);
    ESP_LOGI(TAG, "XUSB receiver %s", connected ? "ready (not armed)" : "offline");
}
static void on_report(const uint8_t *data, size_t size, void *context)
{
    (void)context;
    xbox_state_t input;
    const int64_t now = esp_timer_get_time();
#ifdef CONFIG_DUNEFOX_TRACE_USB
    static int64_t next_trace;
    if (now >= next_trace) {
        ESP_LOGI(TAG, "USB packet: %u bytes", (unsigned)size);
        ESP_LOG_BUFFER_HEX_LEVEL(TAG, data, size, ESP_LOG_INFO);
        next_trace = now + 500000;
    }
#endif
    const bool valid = xbox_parse_report(data, size, &input);
    portENTER_CRITICAL(&s_lock);
    if (valid) { rc_failsafe_update(&s_rc, &input, now); }
    else { ++s_bad_reports; }
    portEXIT_CRITICAL(&s_lock);
}
static void timer_tick(void *arg) { xTaskNotifyGive((TaskHandle_t)arg); }
static void output_task(void *arg)
{
    (void)arg;
    rc_status_t prior_status = (rc_status_t)-1;
    int64_t next_statistics = 0;
    while (true) {
        /* 合并延迟的定时通知，不排队补发已经过时的控制帧。 */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        const int64_t now = esp_timer_get_time();
        rc_failsafe_t state;
        uint32_t bad_reports;
        portENTER_CRITICAL(&s_lock);
        rc_failsafe_poll(&s_rc, now);
        state = s_rc;
        bad_reports = s_bad_reports;
        portEXIT_CRITICAL(&s_lock);
        if (state.status != prior_status) {
            ESP_LOGI(TAG, "State: %s; DBUS %s", rc_status_name(state.status),
                     state.armed ? "enabled" : "stopped");
            prior_status = state.status;
        }
        const bool fresh = state.receiver_connected && state.have_report &&
            now - state.last_report_us < state.config.report_timeout_us;
        board_leds((now / 500000) % 2 == 0,
                   state.armed || (fresh && (now / 250000) % 2 == 0));
        if (now >= next_statistics) {
            ESP_LOGI(TAG, "Reports: valid=%lu, ignored=%lu", (unsigned long)state.valid_reports,
                     (unsigned long)bad_reports);
            next_statistics = now + 5000000;
        }
        if (!state.armed) { continue; }
        dbus_controls_t controls;
        uint8_t frame[DBUS_FRAME_SIZE];
        gamepad_map(&state.input, &s_mapping, &controls);
        esp_err_t err = dbus_encode(&controls, frame) ? ESP_OK : ESP_ERR_INVALID_ARG;
        /* 若拔出事件或 BACK 与发送并发，最多允许已开始的一帧完成，
           不会积压并继续发送一串旧帧；重新解锁后也不能使用旧会话快照。 */
        portENTER_CRITICAL(&s_lock);
        const bool still_armed = s_rc.armed && s_rc.arm_generation == state.arm_generation;
        portEXIT_CRITICAL(&s_lock);
        if (!still_armed) { continue; }
        if (err == ESP_OK) { err = dbus_uart_send(frame); }
        if (err != ESP_OK) {
            portENTER_CRITICAL(&s_lock);
            rc_failsafe_disarm(&s_rc, RC_OUTPUT_ERROR);
            portEXIT_CRITICAL(&s_lock);
            ESP_LOGE(TAG, "DBUS send failed: %s", esp_err_to_name(err));
        }
    }
}
esp_err_t bridge_app_start(void)
{
    if (s_started) { return ESP_ERR_INVALID_STATE; }
    s_started = true;
    esp_err_t err = board_init();
    if (err != ESP_OK) { return err; }
    err = dbus_uart_init();
    if (err != ESP_OK) { return err; }
    const rc_failsafe_config_t failsafe = {
        .report_timeout_us = (int64_t)CONFIG_DUNEFOX_REPORT_TIMEOUT_MS * 1000,
        .activity_timeout_us = (int64_t)CONFIG_DUNEFOX_ACTIVITY_TIMEOUT_MS * 1000,
        .neutral_deadzone = CONFIG_DUNEFOX_DEADZONE,
    };
    rc_failsafe_init(&s_rc, &failsafe);
    if (xTaskCreate(output_task, "dbus_output", 4096, NULL, 6, &s_output_task) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    const esp_timer_create_args_t timer_args = {
        .callback = timer_tick, .arg = s_output_task, .name = "dbus_period",
        .skip_unhandled_events = true,
    };
    err = esp_timer_create(&timer_args, &s_timer);
    if (err != ESP_OK) { return err; }
    err = esp_timer_start_periodic(s_timer, (uint64_t)CONFIG_DUNEFOX_DBUS_PERIOD_MS * 1000);
    if (err != ESP_OK) { return err; }
    board_usb_power(true);
    vTaskDelay(pdMS_TO_TICKS(100));
    const xusb_host_callbacks_t callbacks = {.on_report = on_report, .on_link = on_link};
    err = xusb_host_start(&callbacks);
    if (err != ESP_OK) { board_usb_power(false); return err; }
    ESP_LOGI(TAG, "DBUS: GPIO17, 100000 8E1 inverted, %d ms; START=arm, BACK=stop",
             CONFIG_DUNEFOX_DBUS_PERIOD_MS);
    return ESP_OK;
}
