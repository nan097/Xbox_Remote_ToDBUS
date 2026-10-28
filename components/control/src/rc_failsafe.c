#include "control/rc_failsafe.h"
#include "protocol/xbox_parser.h"
void rc_failsafe_init(rc_failsafe_t *rc, const rc_failsafe_config_t *config)
{
    *rc = (rc_failsafe_t){.config = *config, .status = RC_DISCONNECTED};
}
void rc_failsafe_disarm(rc_failsafe_t *rc, rc_status_t reason)
{
    if (rc->armed) { ++rc->arm_generation; }
    rc->armed = false;
    rc->status = reason;
}
void rc_failsafe_link(rc_failsafe_t *rc, bool connected)
{
    rc->receiver_connected = connected;
    rc->have_report = false;
    /* 新会话必须先观察到 START 松开，之后的按下边沿才允许解锁。 */
    rc->input = (xbox_state_t){.buttons = XBOX_START};
    rc_failsafe_disarm(rc, connected ? RC_WAIT_ARM : RC_DISCONNECTED);
}
void rc_failsafe_poll(rc_failsafe_t *rc, int64_t now_us)
{
    if (!rc->receiver_connected) { rc_failsafe_disarm(rc, RC_DISCONNECTED); }
    else if (rc->have_report && now_us - rc->last_report_us >= rc->config.report_timeout_us) {
        rc_failsafe_disarm(rc, RC_REPORT_TIMEOUT);
    } else if (rc->armed && now_us - rc->last_change_us >= rc->config.activity_timeout_us) {
        rc_failsafe_disarm(rc, RC_ACTIVITY_TIMEOUT);
    }
}
void rc_failsafe_update(rc_failsafe_t *rc, const xbox_state_t *input, int64_t now_us)
{
    if (!rc->receiver_connected) { return; }
    /* 先检查旧时间戳，避免晚到的报告跨过超时继续保持解锁状态。 */
    rc_failsafe_poll(rc, now_us);
    const bool start_edge = (input->buttons & XBOX_START) && !(rc->input.buttons & XBOX_START);
    if (!rc->have_report || !xbox_state_equal(input, &rc->input)) { rc->last_change_us = now_us; }
    rc->input = *input;
    rc->last_report_us = now_us;
    rc->have_report = true;
    ++rc->valid_reports;
    if (input->buttons & XBOX_BACK) { rc_failsafe_disarm(rc, RC_MANUAL_STOP); }
    else if (!rc->armed && start_edge && xbox_state_neutral(input, rc->config.neutral_deadzone)) {
        rc->armed = true;
        ++rc->arm_generation;
        rc->status = RC_ACTIVE;
        rc->last_change_us = now_us;
    }
}
const char *rc_status_name(rc_status_t status)
{
    switch (status) {
    case RC_DISCONNECTED: return "receiver disconnected";
    case RC_WAIT_ARM: return "waiting for neutral + START";
    case RC_ACTIVE: return "armed";
    case RC_REPORT_TIMEOUT: return "input report timeout";
    case RC_ACTIVITY_TIMEOUT: return "unchanged input lease expired";
    case RC_MANUAL_STOP: return "BACK disarmed";
    case RC_OUTPUT_ERROR: return "DBUS output error";
    default: return "unknown";
    }
}
