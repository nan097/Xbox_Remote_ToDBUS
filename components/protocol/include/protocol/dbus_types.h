#pragma once
#include <stdint.h>

enum { DBUS_FRAME_SIZE = 18, DBUS_MIN = 364, DBUS_CENTER = 1024, DBUS_MAX = 1684 };
typedef enum { DBUS_SWITCH_UP = 1, DBUS_SWITCH_DOWN = 2, DBUS_SWITCH_MIDDLE = 3 } dbus_switch_t;
typedef struct {
    uint16_t channel[4];
    dbus_switch_t s1, s2;
    int16_t mouse_x, mouse_y, mouse_z;
    uint8_t mouse_left, mouse_right;
    uint16_t keyboard, wheel;
} dbus_controls_t;
