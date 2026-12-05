#pragma once
#include "driver/uart.h"
#include "board/board_config.h"

/* DBUS 输出串口配置，引脚由板级模块统一定义。 */
#define DBUS_UART_PORT UART_NUM_1
#define DBUS_UART_BAUD 100000

#define DBUS_UART_TX_PIN PIN_DBUS_TX
