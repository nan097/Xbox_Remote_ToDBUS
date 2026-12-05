#include "dbus_transport/dbus_uart.h"
#include "dbus_uart_config.h"
#include "freertos/FreeRTOS.h"
esp_err_t dbus_uart_init(void)
{
    const uart_config_t config = {
        .baud_rate = DBUS_UART_BAUD, .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_EVEN, .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_param_config(DBUS_UART_PORT, &config);
    if (err != ESP_OK) { return err; }
    err = uart_set_line_inverse(DBUS_UART_PORT, UART_SIGNAL_TXD_INV);
    if (err != ESP_OK) { return err; }
    /* TX 使用板级 GPIO17；RX 和硬件流控引脚不配置。 */
    err = uart_set_pin(DBUS_UART_PORT, DBUS_UART_TX_PIN, UART_PIN_NO_CHANGE,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) { return err; }
    return uart_driver_install(DBUS_UART_PORT, 256, 0, 0, NULL, 0);
}
esp_err_t dbus_uart_send(const uint8_t frame[DBUS_FRAME_SIZE])
{
    if (!frame) { return ESP_ERR_INVALID_ARG; }
    const int written = uart_write_bytes(DBUS_UART_PORT, frame, DBUS_FRAME_SIZE);
    if (written != DBUS_FRAME_SIZE) { return ESP_FAIL; }
    /* 18 字节 × 每字节 11 位 ÷ 100000 波特率，线路发送约需 1.98 ms。 */
    return uart_wait_tx_done(DBUS_UART_PORT, pdMS_TO_TICKS(20) + 1);
}
