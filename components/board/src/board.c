#include "board/board.h"
#include "board/board_config.h"

esp_err_t board_init(void)
{
    /* 先预置低电平，再启用输出，避免上电误开 VBUS 或误亮 LED。 */
    esp_err_t err = gpio_set_level(PIN_USB_HOST_EN, USB_HOST_POWER_OFF_LEVEL);
    if (err != ESP_OK) { return err; }
    err = gpio_set_level(PIN_LED_LINK, LINK_LED_OFF_LEVEL);
    if (err != ESP_OK) { return err; }
    const gpio_config_t config = {
        .pin_bit_mask = (1ULL << PIN_USB_HOST_EN) | (1ULL << PIN_LED_LINK),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&config);
}
esp_err_t board_usb_power(bool enabled)
{
    return gpio_set_level(PIN_USB_HOST_EN,
                          enabled ? USB_HOST_POWER_ON_LEVEL : USB_HOST_POWER_OFF_LEVEL);
}
void board_update_status_led(board_led_state_t state, int64_t now_us)
{
    bool on = false;
    switch (state) {
    case BOARD_LED_WAIT_RECEIVER:
        on = (now_us / 500000) % 2 == 0; /* 完整周期 1 s，即 1 Hz。 */
        break;
    case BOARD_LED_WAIT_INPUT:
        on = (now_us / 100000) % 2 == 0; /* 完整周期 200 ms，即 5 Hz。 */
        break;
    case BOARD_LED_CONNECTED:
        on = true;
        break;
    case BOARD_LED_OFF:
    default:
        break;
    }
    gpio_set_level(PIN_LED_LINK, on ? LINK_LED_ON_LEVEL : LINK_LED_OFF_LEVEL);
}
