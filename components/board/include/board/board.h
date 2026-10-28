#pragma once
#include <stdbool.h>
#include "esp_err.h"
esp_err_t board_init(void);
void board_usb_power(bool enabled);
void board_leds(bool system_on, bool link_on);
