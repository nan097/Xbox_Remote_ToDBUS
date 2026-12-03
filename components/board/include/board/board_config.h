#pragma once
#include "driver/gpio.h"

/* 遥控器板 V2.0：使用 GPIO 编号，不使用模组焊盘编号。
   LED1 为硬件电源灯，不受 GPIO 控制；TPS2553 FAULT 未连接 MCU。 */
#define PIN_USB_HOST_EN GPIO_NUM_21
#define USB_HOST_POWER_ON_LEVEL 1
#define USB_HOST_POWER_OFF_LEVEL 0
#define PIN_LED_LINK GPIO_NUM_13
#define LINK_LED_ON_LEVEL 1
#define LINK_LED_OFF_LEVEL 0
#define PIN_DBUS_TX GPIO_NUM_17
#define PIN_DBUS_RX GPIO_NUM_18 /* 预留接收引脚，当前不配置。 */
/* CH340C 下载与调试；由 ESP-IDF UART0 控制台管理。 */
#define PIN_UART0_TX GPIO_NUM_43
#define PIN_UART0_RX GPIO_NUM_44
#define PIN_USB_DM GPIO_NUM_19 /* 由 USB PHY 接管，不作为普通 GPIO 使用。 */
#define PIN_USB_DP GPIO_NUM_20
#define PIN_BOOT GPIO_NUM_0 /* 由启动电路使用，保持默认输入状态。 */
