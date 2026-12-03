#pragma once
#include <stdint.h>
#include "esp_err.h"

/* GPIO 模拟接口与枚举仅在主机测试的独立包含路径中可见。 */
typedef enum {
    GPIO_NUM_0 = 0, GPIO_NUM_13 = 13, GPIO_NUM_17 = 17, GPIO_NUM_18 = 18,
    GPIO_NUM_19 = 19, GPIO_NUM_20 = 20, GPIO_NUM_21 = 21,
    GPIO_NUM_43 = 43, GPIO_NUM_44 = 44,
} gpio_num_t;
typedef enum { GPIO_MODE_OUTPUT = 2 } gpio_mode_t;
typedef enum { GPIO_PULLUP_DISABLE = 0 } gpio_pullup_t;
typedef enum { GPIO_PULLDOWN_DISABLE = 0 } gpio_pulldown_t;
typedef enum { GPIO_INTR_DISABLE = 0 } gpio_int_type_t;
typedef struct {
    uint64_t pin_bit_mask;
    gpio_mode_t mode;
    gpio_pullup_t pull_up_en;
    gpio_pulldown_t pull_down_en;
    gpio_int_type_t intr_type;
} gpio_config_t;
esp_err_t gpio_set_level(gpio_num_t gpio, uint32_t level);
esp_err_t gpio_config(const gpio_config_t *config);
