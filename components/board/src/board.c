#include "board/board.h"
#include "board/board_config.h"

esp_err_t board_init(void)
{
    gpio_set_level(PIN_USB_HOST_EN, 0);
    gpio_set_level(PIN_LED_SYS, 1);
    gpio_set_level(PIN_LED_LINK, 1);
    const gpio_config_t config = {
        .pin_bit_mask = (1ULL << PIN_USB_HOST_EN) |
                        (1ULL << PIN_LED_SYS) | (1ULL << PIN_LED_LINK),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&config);
}
void board_usb_power(bool enabled) { gpio_set_level(PIN_USB_HOST_EN, enabled ? 1 : 0); }
void board_leds(bool system_on, bool link_on)
{
    gpio_set_level(PIN_LED_SYS, system_on ? 0 : 1);
    gpio_set_level(PIN_LED_LINK, link_on ? 0 : 1);
}
