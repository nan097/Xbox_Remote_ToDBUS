#pragma once
#include <stdint.h>

enum { DBUS_FRAME_SIZE = 18, DBUS_MIN = 364, DBUS_CENTER = 1024, DBUS_MAX = 1684 };
typedef enum { DBUS_SWITCH_UP = 1, DBUS_SWITCH_DOWN = 2, DBUS_SWITCH_MIDDLE = 3 } dbus_switch_t;

/* 第 14～15 字节为自定义手柄按键位图，不使用传统 DBUS 键盘键位含义。
   与 XUSB 原始按钮位一一对应；1 表示按下，允许多个按键同时置位。 */
typedef enum {
    DBUS_BUTTON_DPAD_UP = 0x0001, DBUS_BUTTON_DPAD_DOWN = 0x0002,
    DBUS_BUTTON_DPAD_LEFT = 0x0004, DBUS_BUTTON_DPAD_RIGHT = 0x0008,
    DBUS_BUTTON_START = 0x0010, DBUS_BUTTON_BACK = 0x0020,
    DBUS_BUTTON_LS = 0x0040, DBUS_BUTTON_RS = 0x0080,
    DBUS_BUTTON_LB = 0x0100, DBUS_BUTTON_RB = 0x0200,
    DBUS_BUTTON_HOME = 0x0400, DBUS_BUTTON_BINDING = 0x0800,
    DBUS_BUTTON_A = 0x1000, DBUS_BUTTON_B = 0x2000,
    DBUS_BUTTON_X = 0x4000, DBUS_BUTTON_Y = 0x8000,
} dbus_button_t;
typedef struct {
    uint16_t channel[4];
    dbus_switch_t s1, s2;
    uint16_t lt, rt; /* 左右模拟扳机，范围 0～255，分别占两个小端字节。 */
    uint16_t buttons; /* 自定义手柄按键位图，使用 dbus_button_t 解析。 */
    uint16_t wheel;
} dbus_controls_t;
