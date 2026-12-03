#include <stdio.h>
#include <string.h>
#include "board/board.h"
#include "board/board_config.h"
#include "board_test_types.h"
#include "test_case.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __func__, __LINE__, #x); return false; } } while (0)
static board_gpio_mock_t s_gpio;

static void reset_gpio(void)
{
    s_gpio = (board_gpio_mock_t){0};
    for (unsigned i = 0; i < 64; ++i) { s_gpio.levels[i] = -1; }
}
esp_err_t gpio_set_level(gpio_num_t gpio, uint32_t level)
{
    ++s_gpio.level_calls;
    if (s_gpio.fail_level_call == s_gpio.level_calls) { return ESP_FAIL; }
    s_gpio.levels[(unsigned)gpio] = (int)level;
    s_gpio.touched_mask |= 1ULL << gpio;
    return ESP_OK;
}
esp_err_t gpio_config(const gpio_config_t *config)
{
    ++s_gpio.config_calls;
    s_gpio.config = *config;
    s_gpio.enable_level_at_config = s_gpio.levels[21];
    s_gpio.led_level_at_config = s_gpio.levels[13];
    return s_gpio.config_result;
}
static bool test_v2_pins_and_startup(void)
{
    reset_gpio();
    CHECK(PIN_USB_HOST_EN == 21 && PIN_LED_LINK == 13);
    CHECK(PIN_DBUS_TX == 17 && PIN_DBUS_RX == 18);
    CHECK(PIN_USB_DM == 19 && PIN_USB_DP == 20);
    CHECK(PIN_UART0_TX == 43 && PIN_UART0_RX == 44 && PIN_BOOT == 0);
    CHECK(board_init() == ESP_OK);
    CHECK(s_gpio.config_calls == 1 && s_gpio.level_calls == 2);
    CHECK(s_gpio.config.pin_bit_mask == ((1ULL << 21) | (1ULL << 13)));
    CHECK(s_gpio.touched_mask == s_gpio.config.pin_bit_mask);
    CHECK(s_gpio.config.mode == GPIO_MODE_OUTPUT);
    CHECK(s_gpio.config.pull_up_en == GPIO_PULLUP_DISABLE);
    CHECK(s_gpio.config.pull_down_en == GPIO_PULLDOWN_DISABLE);
    CHECK(s_gpio.enable_level_at_config == 0 && s_gpio.led_level_at_config == 0);
    CHECK(s_gpio.levels[4] == -1 && s_gpio.levels[5] == -1 && s_gpio.levels[6] == -1);
    CHECK(s_gpio.levels[18] == -1 && s_gpio.levels[35] == -1);
    return true;
}
static bool test_vbus_polarity(void)
{
    reset_gpio();
    CHECK(board_usb_power(true) == ESP_OK && s_gpio.levels[21] == 1);
    CHECK(board_usb_power(false) == ESP_OK && s_gpio.levels[21] == 0);
    CHECK(s_gpio.touched_mask == (1ULL << 21));
    return true;
}
static bool test_led_states(void)
{
    reset_gpio();
    board_update_status_led(BOARD_LED_OFF, 0); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led(BOARD_LED_WAIT_RECEIVER, 0); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_WAIT_RECEIVER, 499999); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_WAIT_RECEIVER, 500000); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led(BOARD_LED_WAIT_RECEIVER, 999999); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led(BOARD_LED_WAIT_RECEIVER, 1000000); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_WAIT_INPUT, 0); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_WAIT_INPUT, 99999); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_WAIT_INPUT, 100000); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led(BOARD_LED_WAIT_INPUT, 199999); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led(BOARD_LED_WAIT_INPUT, 200000); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_CONNECTED, 500001); CHECK(s_gpio.levels[13] == 1);
    board_update_status_led(BOARD_LED_OFF, 500001); CHECK(s_gpio.levels[13] == 0);
    board_update_status_led((board_led_state_t)99, 0); CHECK(s_gpio.levels[13] == 0);
    CHECK(s_gpio.touched_mask == (1ULL << 13));
    return true;
}
static bool test_gpio_failures(void)
{
    reset_gpio(); s_gpio.fail_level_call = 1;
    CHECK(board_init() == ESP_FAIL && s_gpio.config_calls == 0);
    reset_gpio(); s_gpio.fail_level_call = 2;
    CHECK(board_init() == ESP_FAIL && s_gpio.config_calls == 0);
    reset_gpio(); s_gpio.config_result = ESP_FAIL;
    CHECK(board_init() == ESP_FAIL);
    reset_gpio(); s_gpio.fail_level_call = 1;
    CHECK(board_usb_power(true) == ESP_FAIL);
    return true;
}
int main(void)
{
    const test_case_t cases[] = {
        {"V2 GPIO mapping and startup levels", test_v2_pins_and_startup},
        {"V2 USB power polarity", test_vbus_polarity},
        {"V2 active-high LED and blink timing", test_led_states},
        {"V2 GPIO error propagation", test_gpio_failures},
    };
    unsigned failed = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const bool ok = cases[i].run();
        printf("%s: %s\n", ok ? "PASS" : "FAIL", cases[i].name);
        if (!ok) { ++failed; }
    }
    return failed ? 1 : 0;
}
