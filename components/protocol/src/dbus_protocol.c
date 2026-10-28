#include "protocol/dbus_protocol.h"
static void write_u16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}
bool dbus_encode(const dbus_controls_t *c, uint8_t frame[DBUS_FRAME_SIZE])
{
    if (!c || !frame || c->s1 < 1 || c->s1 > 3 || c->s2 < 1 || c->s2 > 3 ||
        c->lt > 255 || c->rt > 255) { return false; }
    for (size_t i = 0; i < 4; ++i) {
        if (c->channel[i] < DBUS_MIN || c->channel[i] > DBUS_MAX) { return false; }
    }
    const uint16_t *ch = c->channel;
    frame[0] = (uint8_t)ch[0];
    frame[1] = (uint8_t)((ch[0] >> 8) | (ch[1] << 3));
    frame[2] = (uint8_t)((ch[1] >> 5) | (ch[2] << 6));
    frame[3] = (uint8_t)(ch[2] >> 2);
    frame[4] = (uint8_t)((ch[2] >> 10) | (ch[3] << 1));
    frame[5] = (uint8_t)((ch[3] >> 7) | ((unsigned)c->s2 << 4) | ((unsigned)c->s1 << 6));
    write_u16(frame + 6, c->lt);
    write_u16(frame + 8, c->rt);
    /* 原鼠标 Z 和鼠标按键区域保留，始终发送零。 */
    frame[10] = 0;
    frame[11] = 0;
    frame[12] = 0;
    frame[13] = 0;
    write_u16(frame + 14, c->buttons);
    write_u16(frame + 16, c->wheel);
    return true;
}
