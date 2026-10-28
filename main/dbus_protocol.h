#pragma once
#include <stdbool.h>
#include <stddef.h>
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
/* DR16 拨杆位置：第 5 字节的位 7～6 为 S1，位 5～4 为 S2。 */
bool dbus_encode(const dbus_controls_t *controls, uint8_t frame[DBUS_FRAME_SIZE]);
