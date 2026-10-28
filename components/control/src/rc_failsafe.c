#include "control/rc_failsafe.h"
#include "protocol/xbox_parser.h"
void rc_failsafe_init(rc_failsafe_t *rc, const rc_failsafe_config_t *config)
{
    /* 上电立即允许输出；没有有效手柄数据时由全零输入生成中立帧。 */
    *rc = (rc_failsafe_t){.config = *config, .status = RC_STARTUP,
        .armed = true, .startup_pending = true, .arm_generation = 1};
}
void rc_failsafe_disarm(rc_failsafe_t *rc, rc_status_t reason)
{
    if (rc->armed) { ++rc->arm_generation; }
    rc->armed = false;
    rc->startup_pending = false;
    rc->status = reason;
}
void rc_failsafe_link(rc_failsafe_t *rc, bool connected)
{
    rc->receiver_connected = connected;
    rc->have_report = false;
    rc->input = (xbox_state_t){0};
    rc->activity_latched = false;
    /* 输出故障保持锁定，避免拔插接收器掩盖 UART 错误。 */
    if (rc->status == RC_OUTPUT_ERROR) { return; }
    if (connected && rc->startup_pending) { return; }
    rc_failsafe_disarm(rc, connected ? RC_WAIT_INPUT : RC_DISCONNECTED);
}
void rc_failsafe_poll(rc_failsafe_t *rc, int64_t now_us)
{
    if (rc->status == RC_OUTPUT_ERROR || rc->startup_pending) { return; }
    if (!rc->receiver_connected) { rc_failsafe_disarm(rc, RC_DISCONNECTED); }
    else if (rc->have_report && now_us - rc->last_report_us >= rc->config.report_timeout_us) {
        rc_failsafe_disarm(rc, RC_REPORT_TIMEOUT);
    } else if (rc->armed && rc->config.activity_timeout_us > 0 &&
               now_us - rc->last_change_us >= rc->config.activity_timeout_us) {
        rc->activity_latched = true;
        rc_failsafe_disarm(rc, RC_ACTIVITY_TIMEOUT);
    }
}
void rc_failsafe_update(rc_failsafe_t *rc, const xbox_state_t *input, int64_t now_us)
{
    if (!rc->receiver_connected || rc->status == RC_OUTPUT_ERROR) { return; }
    /* 自动恢复仅使用当前合法报告，不要求 START 或摇杆回中。 */
    rc_failsafe_poll(rc, now_us);
    const bool changed = !rc->have_report || !xbox_state_equal(input, &rc->input);
    if (changed) { rc->last_change_us = now_us; rc->activity_latched = false; }
    rc->input = *input;
    rc->last_report_us = now_us;
    rc->have_report = true;
    ++rc->valid_reports;
    rc->startup_pending = false;
    if (rc->activity_latched) { return; }
    if (!rc->armed) { ++rc->arm_generation; }
    rc->armed = true;
    rc->status = RC_ACTIVE;
}
const char *rc_status_name(rc_status_t status)
{
    switch (status) {
    case RC_DISCONNECTED: return "receiver disconnected";
    case RC_WAIT_INPUT: return "waiting for valid report (auto resume)";
    case RC_ACTIVE: return "armed";
    case RC_REPORT_TIMEOUT: return "input report timeout";
    case RC_ACTIVITY_TIMEOUT: return "unchanged input lease expired";
    case RC_OUTPUT_ERROR: return "DBUS output error";
    case RC_STARTUP: return "startup neutral output";
    default: return "unknown";
    }
}
