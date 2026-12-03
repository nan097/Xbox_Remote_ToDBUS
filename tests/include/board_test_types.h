#pragma once
#include <stdint.h>
#include "driver/gpio.h"

typedef struct {
    int levels[64];
    uint64_t touched_mask;
    gpio_config_t config;
    unsigned level_calls, config_calls;
    unsigned fail_level_call;
    esp_err_t config_result;
    int enable_level_at_config, led_level_at_config;
} board_gpio_mock_t;
