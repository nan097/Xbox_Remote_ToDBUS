#include "protocol/dbus_protocol.h"
static void write_u16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}
bool dbus_encode(const dbus_controls_t *c, uint8_t frame[DBUS_FRAME_SIZE])
{
    if (!c || !frame || c->s1 < 1 || c->s1 > 3 || c->s2 < 1 || c->s2 > 3 ||
        c->mouse_left > 1 || c->mouse_right > 1) { return false; }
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
    write_u16(frame + 6, (uint16_t)c->mouse_x);
    write_u16(frame + 8, (uint16_t)c->mouse_y);
    write_u16(frame + 10, (uint16_t)c->mouse_z);
    frame[12] = c->mouse_left;
    frame[13] = c->mouse_right;
    write_u16(frame + 14, c->keyboard);
    write_u16(frame + 16, c->wheel);
    return true;
}
