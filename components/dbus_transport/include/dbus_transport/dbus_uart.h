#pragma once
#include "esp_err.h"
#include "protocol/dbus_types.h"
esp_err_t dbus_uart_init(void);
/* 每次发送一帧，不使用软件发送队列，并等待线路发送完成。 */
esp_err_t dbus_uart_send(const uint8_t frame[DBUS_FRAME_SIZE]);
