#pragma once
#include "driver/gpio.h"
#include "driver/uart.h"

#define PIN_USB_HOST_EN GPIO_NUM_4
#define PIN_LED_SYS GPIO_NUM_5
#define PIN_LED_LINK GPIO_NUM_6
#define PIN_DBUS_TX GPIO_NUM_17
#define PIN_DBUS_RX GPIO_NUM_18 /* 预留接收引脚，当前不配置。 */
#define PIN_UART0_TX GPIO_NUM_43
#define PIN_UART0_RX GPIO_NUM_44
#define PIN_USB_DM GPIO_NUM_19 /* 由 USB PHY 接管，不作为普通 GPIO 使用。 */
#define PIN_USB_DP GPIO_NUM_20
#define DBUS_UART_PORT UART_NUM_1
#define DBUS_UART_BAUD 100000
#define XUSB_VID 0x045e
#define XUSB_PID 0x028e
#define XUSB_INTERFACE 0
#define XUSB_EP_IN 0x81
#define XUSB_EP_OUT 0x02
#define XUSB_MAX_PACKET_SIZE 64
