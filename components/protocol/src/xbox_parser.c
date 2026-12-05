#include "protocol/xbox_parser.h"
static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}
static int16_t read_i16(const uint8_t *p)
{
    const uint16_t raw = read_u16(p);
    return (int16_t)(raw >= 0x8000u ? (int32_t)raw - 65536 : raw);
}
bool xbox_parse_report(const uint8_t *data, size_t size, xbox_state_t *out)
{
    /* 沙漠狐实测在标准 20 字节 XInput 数据后附加 12 字节扩展数据。
       只接受已确认的两种完整长度，按相同前缀解析标准按键和摇杆。 */
    if (!data || !out || (size != XBOX_INPUT_REPORT_SIZE && size != XBOX_FLYDIGI_REPORT_SIZE) ||
        data[0] != 0x00 || data[1] != XBOX_INPUT_REPORT_SIZE) { return false; }
    *out = (xbox_state_t) {
        .buttons = read_u16(data + 2), .lt = data[4], .rt = data[5],
        .lx = read_i16(data + 6), .ly = read_i16(data + 8),
        .rx = read_i16(data + 10), .ry = read_i16(data + 12),
    };
    return true;
}
bool xbox_state_equal(const xbox_state_t *a, const xbox_state_t *b)
{
    return a->buttons == b->buttons && a->lt == b->lt && a->rt == b->rt &&
           a->lx == b->lx && a->ly == b->ly && a->rx == b->rx && a->ry == b->ry;
}
static bool axis_neutral(int16_t axis, uint16_t deadzone)
{
    return (int32_t)axis >= -(int32_t)deadzone && (int32_t)axis <= deadzone;
}
bool xbox_state_neutral(const xbox_state_t *s, uint16_t deadzone)
{
    return axis_neutral(s->lx, deadzone) && axis_neutral(s->ly, deadzone) &&
           axis_neutral(s->rx, deadzone) && axis_neutral(s->ry, deadzone) &&
           s->lt == 0 && s->rt == 0 && !(s->buttons & (XBOX_LB | XBOX_RB | XBOX_BACK));
}
