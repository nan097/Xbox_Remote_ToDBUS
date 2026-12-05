#include <stdio.h>
#include "test_case.h"
#include <string.h>
#include <limits.h>
#include "protocol/xbox_parser.h"
#include "control/gamepad_mapper.h"
#include "protocol/dbus_protocol.h"
#include "control/rc_failsafe.h"
#include "xusb/xusb_descriptors.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __func__, __LINE__, #x); return false; } } while (0)

static bool test_parser(void)
{
    uint8_t packet[64] = {0x00, 0x14, 0x10, 0xa3, 255, 127,
                          0x00, 0x80, 0xff, 0x7f, 0xff, 0xff, 0, 0};
    xbox_state_t s = {0};
    CHECK(xbox_parse_report(packet, 20, &s));
    CHECK(s.buttons == 0xa310 && s.lt == 255 && s.rt == 127);
    CHECK(s.lx == INT16_MIN && s.ly == INT16_MAX && s.rx == -1 && s.ry == 0);
    for (size_t size = 0; size <= 64; ++size) {
        if (size != 20 && size != 32) { CHECK(!xbox_parse_report(packet, size, &s)); }
    }
    /* 实测 32 字节扩展包保留同一标准前缀，扩展区不参与控制映射。 */
    memset(packet + 20, 0x80, 12);
    CHECK(xbox_parse_report(packet, 32, &s));
    CHECK(s.buttons == 0xa310 && s.lt == 255 && s.rt == 127);
    CHECK(s.lx == INT16_MIN && s.ly == INT16_MAX && s.rx == -1 && s.ry == 0);
    packet[0] = 1;
    CHECK(!xbox_parse_report(packet, 20, &s));
    CHECK(!xbox_parse_report(packet, 32, &s));
    packet[0] = 0; packet[1] = 19;
    CHECK(!xbox_parse_report(packet, 20, &s));
    CHECK(!xbox_parse_report(packet, 32, &s));
    CHECK(!xbox_parse_report(NULL, 20, &s));
    CHECK(!xbox_parse_report(packet, 20, NULL));
    CHECK(s.lx == INT16_MIN); /* 拒绝错误报告时不得覆盖原有解析结果。 */
    return true;
}
static bool test_axis_exhaustive(void)
{
    const uint16_t zones[] = {0, 3000, 16000, 32766, 65535};
    for (size_t z = 0; z < sizeof(zones) / sizeof(zones[0]); ++z) {
        uint16_t previous = 0;
        for (int32_t raw = INT16_MIN; raw <= INT16_MAX; ++raw) {
            const uint16_t ch = gamepad_map_axis((int16_t)raw, zones[z], false);
            CHECK(ch >= DBUS_MIN && ch <= DBUS_MAX && ch >= previous);
            CHECK(ch + gamepad_map_axis((int16_t)raw, zones[z], true) == 2 * DBUS_CENTER);
            previous = ch;
        }
        CHECK(gamepad_map_axis(INT16_MIN, zones[z], false) == DBUS_MIN);
        CHECK(gamepad_map_axis(INT16_MAX, zones[z], false) == DBUS_MAX);
        CHECK(gamepad_map_axis(0, zones[z], false) == DBUS_CENTER);
    }
    CHECK(gamepad_map_axis(3000, 3000, false) == DBUS_CENTER);
    CHECK(gamepad_map_axis(-3000, 3000, false) == DBUS_CENTER);
    return true;
}
static uint16_t bits(const uint8_t *data, unsigned start, unsigned count)
{
    uint16_t result = 0;
    for (unsigned i = 0; i < count; ++i) {
        result |= ((data[(start + i) / 8] >> ((start + i) % 8)) & 1u) << i;
    }
    return result;
}
static bool test_dbus(void)
{
    dbus_controls_t c = {.channel = {1024, 1024, 1024, 1024},
        .s1 = DBUS_SWITCH_DOWN, .s2 = DBUS_SWITCH_DOWN, .wheel = 1024};
    const uint8_t golden[18] = {0x00, 0x04, 0x20, 0x00, 0x01, 0xa8,
                               0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4};
    uint8_t frame[18];
    CHECK(dbus_encode(&c, frame));
    CHECK(memcmp(frame, golden, sizeof(frame)) == 0);
    uint32_t random = 0x12345678;
    for (unsigned i = 0; i < 10000; ++i) {
        for (size_t j = 0; j < 4; ++j) {
            random = random * 1664525u + 1013904223u;
            c.channel[j] = DBUS_MIN + random % (DBUS_MAX - DBUS_MIN + 1);
        }
        c.s1 = (dbus_switch_t)(i % 3 + 1);
        c.s2 = (dbus_switch_t)((i / 3) % 3 + 1);
        c.lt = 255; c.rt = 127;
        c.buttons = 0xa55a; c.wheel = 0x1234;
        CHECK(dbus_encode(&c, frame));
        for (size_t j = 0; j < 4; ++j) { CHECK(bits(frame, j * 11, 11) == c.channel[j]); }
        CHECK(bits(frame, 44, 2) == c.s2 && bits(frame, 46, 2) == c.s1);
        CHECK(frame[6] == 255 && frame[7] == 0 && frame[8] == 127 && frame[9] == 0);
        CHECK(frame[10] == 0 && frame[11] == 0 && frame[12] == 0 && frame[13] == 0);
        CHECK(frame[14] == 0x5a && frame[15] == 0xa5 && frame[16] == 0x34 && frame[17] == 0x12);
    }
    c.channel[0] = 0; CHECK(!dbus_encode(&c, frame));
    c.channel[0] = 1685; CHECK(!dbus_encode(&c, frame));
    c.channel[0] = 1024; c.s1 = 0; CHECK(!dbus_encode(&c, frame));
    c.s1 = 1; c.s2 = 4; CHECK(!dbus_encode(&c, frame));
    c.s2 = 1; c.lt = 256; CHECK(!dbus_encode(&c, frame));
    CHECK(!dbus_encode(NULL, frame)); CHECK(!dbus_encode(&c, NULL));
    return true;
}
static bool test_mapping(void)
{
    const gamepad_mapping_t config = {.deadzone = 3000, .invert = {false, true, false, false},
        .switch_idle = DBUS_SWITCH_DOWN, .switch_pressed = DBUS_SWITCH_UP, .wheel_value = 1024};
    const xbox_state_t input = {.rx = INT16_MAX, .ry = INT16_MAX,
        .lx = INT16_MIN, .ly = 0, .buttons = XBOX_LB | XBOX_A, .lt = 255};
    dbus_controls_t output;
    gamepad_map(&input, &config, &output);
    CHECK(output.channel[0] == DBUS_MAX && output.channel[1] == DBUS_MIN);
    CHECK(output.channel[2] == DBUS_MIN && output.channel[3] == DBUS_CENTER);
    CHECK(output.s1 == DBUS_SWITCH_UP && output.s2 == DBUS_SWITCH_DOWN);
    CHECK(output.wheel == 1024 && output.buttons == (XBOX_LB | XBOX_A));
    CHECK(output.lt == 255 && output.rt == 0);
    return true;
}
static rc_failsafe_t new_rc(void)
{
    const rc_failsafe_config_t config = {100000, 0};
    rc_failsafe_t rc;
    rc_failsafe_init(&rc, &config);
    return rc;
}
static bool test_auto_output(void)
{
    rc_failsafe_t rc = new_rc();
    CHECK(rc.armed && rc.startup_pending && rc.status == RC_STARTUP);
    rc_failsafe_poll(&rc, 5000000); CHECK(rc.armed);
    rc_failsafe_link(&rc, true); CHECK(rc.armed);
    xbox_state_t input = {.rx = 16000, .buttons = XBOX_START | XBOX_BACK, .lt = 255};
    rc_failsafe_update(&rc, &input, 5001000);
    CHECK(rc.armed && !rc.startup_pending && rc.status == RC_ACTIVE);
    CHECK(rc.input.rx == 16000 && rc.input.buttons == (XBOX_START | XBOX_BACK));
    return true;
}
static bool test_report_timeout(void)
{
    rc_failsafe_t rc = new_rc();
    rc_failsafe_link(&rc, true);
    xbox_state_t input = {.lx = 20000};
    rc_failsafe_update(&rc, &input, 1000);
    rc_failsafe_poll(&rc, 100999); CHECK(rc.armed);
    rc_failsafe_poll(&rc, 101000); CHECK(!rc.armed && rc.status == RC_REPORT_TIMEOUT);
    rc_failsafe_update(&rc, &input, 102000); CHECK(rc.armed);
    rc_failsafe_link(&rc, false); CHECK(!rc.armed && !rc.have_report);
    rc_failsafe_poll(&rc, 103000); CHECK(!rc.armed);
    rc_failsafe_link(&rc, true); CHECK(!rc.armed);
    rc_failsafe_update(&rc, &input, 104000); CHECK(rc.armed);
    return true;
}
static bool test_unchanged_reports(void)
{
    rc_failsafe_t rc = new_rc();
    rc_failsafe_link(&rc, true);
    xbox_state_t input = {.rx = 20000};
    for (int64_t t = 0; t < 5000000; t += 10000) {
        rc_failsafe_update(&rc, &input, t); CHECK(rc.armed);
    }
    rc.config.activity_timeout_us = 2000000;
    rc_failsafe_update(&rc, &input, 5000000);
    CHECK(!rc.armed && rc.activity_latched);
    rc_failsafe_update(&rc, &input, 5010000); CHECK(!rc.armed);
    input.rx = 21000;
    rc_failsafe_update(&rc, &input, 5020000); CHECK(rc.armed);
    return true;
}
static bool test_activity_change_and_output_error(void)
{
    rc_failsafe_t rc = new_rc();
    rc_failsafe_link(&rc, true);
    xbox_state_t input = {0};
    rc_failsafe_update(&rc, &input, 1);
    const uint32_t generation = rc.arm_generation;
    rc_failsafe_disarm(&rc, RC_OUTPUT_ERROR);
    CHECK(!rc.armed && rc.arm_generation == generation + 1);
    rc_failsafe_update(&rc, &input, 2); CHECK(!rc.armed);
    rc_failsafe_link(&rc, false);
    rc_failsafe_link(&rc, true);
    rc_failsafe_update(&rc, &input, 3);
    CHECK(!rc.armed && rc.status == RC_OUTPUT_ERROR);
    return true;
}
static bool test_all_buttons_and_triggers(void)
{
    const gamepad_mapping_t config = {.deadzone = 3000,
        .switch_idle = DBUS_SWITCH_DOWN, .switch_pressed = DBUS_SWITCH_UP, .wheel_value = 1024};
    /* 与 MC02 协议文档中的组合按键示例逐字节核对。 */
    const xbox_state_t sample = {.buttons = XBOX_A | XBOX_B | XBOX_X | XBOX_Y | XBOX_START,
        .lt = 255, .rt = 128};
    const uint8_t golden[18] = {0, 4, 0x20, 0, 1, 0xa8, 255, 0, 128, 0,
        0, 0, 0, 0, 0x10, 0xf0, 0, 4};
    dbus_controls_t sample_controls;
    uint8_t sample_frame[18];
    gamepad_map(&sample, &config, &sample_controls);
    CHECK(dbus_encode(&sample_controls, sample_frame));
    CHECK(memcmp(sample_frame, golden, sizeof(golden)) == 0);
    for (unsigned mask = 0; mask <= 65535; ++mask) {
        xbox_state_t input = {.buttons = (uint16_t)mask, .lt = mask & 255, .rt = mask >> 8};
        dbus_controls_t controls;
        uint8_t frame[18];
        gamepad_map(&input, &config, &controls);
        CHECK(dbus_encode(&controls, frame));
        CHECK(((unsigned)frame[14] | ((unsigned)frame[15] << 8)) == mask);
        CHECK(frame[6] == input.lt && frame[7] == 0 && frame[8] == input.rt && frame[9] == 0);
        CHECK(controls.s1 == ((mask & XBOX_LB) ? DBUS_SWITCH_UP : DBUS_SWITCH_DOWN));
        CHECK(controls.s2 == ((mask & XBOX_RB) ? DBUS_SWITCH_UP : DBUS_SWITCH_DOWN));
    }
    return true;
}
static bool test_descriptors(void)
{
    uint8_t config[] = {
        9, 2, 32, 0, 1, 1, 0, 0x80, 250,
        9, 4, 0, 0, 2, 0xff, 0x5d, 1, 0,
        7, 5, 0x81, 3, 64, 0, 2,
        7, 5, 0x02, 3, 64, 0, 8,
    };
    xusb_endpoint_info_t endpoints;
    CHECK(xusb_find_endpoints(config, sizeof(config), &endpoints));
    CHECK(endpoints.packet_size == 64 && endpoints.interval_ms == 2 && endpoints.has_out_endpoint);
    for (size_t n = 0; n < sizeof(config); ++n) { CHECK(!xusb_find_endpoints(config, n, &endpoints)); }
    config[9] = 0; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[9] = 9;
    config[14] = 3; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[14] = 0xff;
    config[20] = 0x82; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[20] = 0x81;
    config[21] = 2; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[21] = 3;
    config[22] = 32; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[22] = 64;
    config[24] = 0; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[24] = 2;
    config[25] = 10; CHECK(!xusb_find_endpoints(config, sizeof(config), &endpoints)); config[25] = 7;
    CHECK(!xusb_find_endpoints(NULL, sizeof(config), &endpoints));
    CHECK(!xusb_find_endpoints(config, sizeof(config), NULL));
    return true;
}
int main(void)
{
    const test_case_t tests[] = {
        {"XUSB parser", test_parser}, {"all int16 axis values", test_axis_exhaustive},
        {"DBUS golden and 10000 independent decodes", test_dbus}, {"channel mapping", test_mapping},
        {"startup output and ordinary START/BACK", test_auto_output}, {"timeout and late reports", test_report_timeout},
        {"repeated stale input and reconnect", test_unchanged_reports},
        {"activity refresh and output errors", test_activity_change_and_output_error},
        {"all button masks and trigger values", test_all_buttons_and_triggers},
        {"USB descriptor boundaries", test_descriptors},
    };
    unsigned failed = 0;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        const bool ok = tests[i].run();
        printf("%s: %s\n", ok ? "PASS" : "FAIL", tests[i].name);
        if (!ok) { ++failed; }
    }
    return failed ? 1 : 0;
}
