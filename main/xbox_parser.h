#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
enum {
    XBOX_DPAD_UP = 0x0001, XBOX_DPAD_DOWN = 0x0002,
    XBOX_DPAD_LEFT = 0x0004, XBOX_DPAD_RIGHT = 0x0008,
    XBOX_START = 0x0010, XBOX_BACK = 0x0020,
    XBOX_L3 = 0x0040, XBOX_R3 = 0x0080,
    XBOX_LB = 0x0100, XBOX_RB = 0x0200,
    XBOX_HOME = 0x0400, XBOX_BINDING = 0x0800,
    XBOX_A = 0x1000, XBOX_B = 0x2000,
    XBOX_X = 0x4000, XBOX_Y = 0x8000,
    XBOX_INPUT_REPORT_SIZE = 20,
};
typedef struct {
    uint16_t buttons;
    uint8_t lt, rt;
    int16_t lx, ly, rx, ry;
} xbox_state_t;
/* 仅接受以 00 14 开头的标准 20 字节报告，其他包不能刷新失联计时。 */
bool xbox_parse_report(const uint8_t *data, size_t size, xbox_state_t *out);
bool xbox_state_equal(const xbox_state_t *a, const xbox_state_t *b);
bool xbox_state_neutral(const xbox_state_t *state, uint16_t deadzone);
