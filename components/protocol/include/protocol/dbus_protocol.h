#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "protocol/dbus_types.h"

/* DR16 拨杆位置：第 5 字节的位 7～6 为 S1，位 5～4 为 S2。 */
bool dbus_encode(const dbus_controls_t *controls, uint8_t frame[DBUS_FRAME_SIZE]);
