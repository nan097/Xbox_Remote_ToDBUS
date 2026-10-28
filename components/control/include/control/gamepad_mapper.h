#pragma once
#include <stdbool.h>
#include "protocol/xbox_types.h"
#include "protocol/dbus_types.h"
typedef struct {
    uint16_t deadzone;
    bool invert[4]; /* 各通道是否反向，依次对应右 X、右 Y、左 X、左 Y。 */
    dbus_switch_t switch_idle, switch_pressed;
    uint16_t wheel_value;
} gamepad_mapping_t;
uint16_t gamepad_map_axis(int16_t raw, uint16_t deadzone, bool invert);
void gamepad_map(const xbox_state_t *input, const gamepad_mapping_t *config,
                 dbus_controls_t *output);
