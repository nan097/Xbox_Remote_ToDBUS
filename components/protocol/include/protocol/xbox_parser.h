#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "protocol/xbox_types.h"

/* 仅接受以 00 14 开头的标准 20 字节报告，其他包不能刷新失联计时。 */
bool xbox_parse_report(const uint8_t *data, size_t size, xbox_state_t *out);
bool xbox_state_equal(const xbox_state_t *a, const xbox_state_t *b);
bool xbox_state_neutral(const xbox_state_t *state, uint16_t deadzone);
