#include "control/gamepad_mapper.h"
#include <stddef.h>
uint16_t gamepad_map_axis(int16_t raw, uint16_t deadzone, bool invert)
{
    int32_t value = raw;
    if (deadzone > 32766) { deadzone = 32766; }
    if (value >= -(int32_t)deadzone && value <= deadzone) { return DBUS_CENTER; }
    const bool negative = value < 0;
    const int32_t magnitude = negative ? -value : value;
    const int32_t full_scale = negative ? 32768 : 32767;
    const int32_t range = full_scale - deadzone;
    int32_t offset = ((magnitude - deadzone) * (DBUS_MAX - DBUS_CENTER) + range / 2) / range;
    if (negative) { offset = -offset; }
    if (invert) { offset = -offset; }
    return (uint16_t)(DBUS_CENTER + offset);
}
void gamepad_map(const xbox_state_t *input, const gamepad_mapping_t *config,
                 dbus_controls_t *output)
{
    *output = (dbus_controls_t){0};
    const int16_t axes[4] = {input->rx, input->ry, input->lx, input->ly};
    for (size_t i = 0; i < 4; ++i) {
        output->channel[i] = gamepad_map_axis(axes[i], config->deadzone, config->invert[i]);
    }
    output->s1 = (input->buttons & XBOX_LB) ? config->switch_pressed : config->switch_idle;
    output->s2 = (input->buttons & XBOX_RB) ? config->switch_pressed : config->switch_idle;
    output->wheel = config->wheel_value;
    /* 未提供 MC02 对应映射前，鼠标和键盘字段始终保持为零。 */
}
