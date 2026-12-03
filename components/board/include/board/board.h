#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* V2.0 只有一颗软件可控状态灯，LED1 电源灯由硬件控制。 */
typedef enum {
    BOARD_LED_OFF,
    BOARD_LED_WAIT_RECEIVER,
    BOARD_LED_WAIT_INPUT,
    BOARD_LED_CONNECTED,
} board_led_state_t;

esp_err_t board_init(void);
esp_err_t board_usb_power(bool enabled);
/* 使用单调微秒时间生成 1 Hz/5 Hz 闪烁，不阻塞任务。 */
void board_update_status_led(board_led_state_t state, int64_t now_us);
