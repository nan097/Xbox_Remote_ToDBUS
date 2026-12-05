#pragma once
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
    XBOX_FLYDIGI_REPORT_SIZE = 32,
};
typedef struct {
    uint16_t buttons;
    uint8_t lt, rt;
    int16_t lx, ly, rx, ry;
} xbox_state_t;
